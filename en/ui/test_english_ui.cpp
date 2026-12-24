// Windows test for src/EnglishUI.cpp. Build together with it into one exe; the
// layer then patches this exe's own imports, the same way it does in the DLL.
//   cl /nologo /std:c++20 /utf-8 /EHsc /DUNICODE /D_UNICODE /I src en\ui\test_english_ui.cpp src\EnglishUI.cpp user32.lib gdi32.lib comctl32.lib
// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <cstdio>
#include <string>

namespace sks_english { std::wstring translate(std::wstring_view source, bool exactOnly); }

static int failures = 0;
static std::string utf8(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string out(size_t(n > 0 ? n - 1 : 0), '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, out.data(), n, nullptr, nullptr);
    return out;
}
static void expect(const char* what, const std::wstring& got, const std::wstring& want) {
    bool ok = got == want;
    if (!ok) ++failures;
    std::printf("%s  %-28s [%s]%s%s\n", ok ? "PASS" : "FAIL", what, utf8(got).c_str(),
                ok ? "" : "  expected ", ok ? "" : ("[" + utf8(want) + "]").c_str());
}
static std::wstring textOf(HWND window) {
    wchar_t buffer[1024]{};
    GetWindowTextW(window, buffer, 1024);
    return buffer;
}

int main() {
    using sks_english::translate;
    expect("exact", translate(L"恢复跟随", false), L"Resume follow");
    expect("composed", translate(L"已读到 12 路原生信号", false), L"Read 12 native signals");
    expect("format string", translate(L"左眼 0.500    右眼 0.250    张嘴 0.000", false), L"L eye 0.500    R eye 0.250    Mouth open 0.000");
    expect("frame", translate(L" · 第 42 帧", false), L" · frame 42");
    expect("japanese key kept", translate(L"まばたき", false), L"まばたき");
    expect("no cjk kept", translate(L"eye_close_L", false), L"eye_close_L");
    expect("exact only", translate(L"group 神情\noption 微笑", true), L"group 神情\noption 微笑");

    HWND label = CreateWindowExW(0, L"STATIC", L"打开表情镜", WS_OVERLAPPED, 0, 0, 100, 20, nullptr, nullptr, nullptr, nullptr);
    expect("CreateWindowExW", textOf(label), L"Open expression mirror");
    SetWindowTextW(label, L"保存方案");
    expect("SetWindowTextW", textOf(label), L"Save profile");
    SendMessageW(label, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(L"捏脸"));
    expect("WM_SETTEXT", textOf(label), L"Face edit");

    HWND doc = CreateWindowExW(0, L"EDIT", L"group 神情 平时 1\r\noption 微笑", WS_OVERLAPPED | ES_MULTILINE, 0, 0, 100, 20, nullptr, nullptr, nullptr, nullptr);
    expect("edit text untouched", textOf(doc), L"group 神情 平时 1\r\noption 微笑");
    SetWindowTextW(doc, L"我的组合");
    expect("edit exact line", textOf(doc), L"My combination");

    HWND combo = CreateWindowExW(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, 0, 100, 200, nullptr, nullptr, nullptr, nullptr);
    SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"眨眼幅度"));
    wchar_t item[256]{};
    SendMessageW(combo, CB_GETLBTEXT, 0, reinterpret_cast<LPARAM>(item));
    expect("CB_ADDSTRING", item, L"Blink strength");
    expect("CB_FINDSTRINGEXACT", std::to_wstring(SendMessageW(combo, CB_FINDSTRINGEXACT, WPARAM(-1), reinterpret_cast<LPARAM>(L"眨眼幅度"))), L"0");

    HWND list = CreateWindowExW(0, L"LISTBOX", L"", LBS_OWNERDRAWFIXED, 0, 0, 100, 200, nullptr, nullptr, nullptr, nullptr);
    static const wchar_t data[] = L"不绑定";
    SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(data));
    expect("owner-draw data kept", std::to_wstring(SendMessageW(list, LB_GETITEMDATA, 0, 0) == reinterpret_cast<LRESULT>(data)), L"1");

    HDC dc = CreateCompatibleDC(nullptr);
    RECT zh{0, 0, 0, 0}, en{0, 0, 0, 0};
    DrawTextW(dc, L"展开高级设置", -1, &zh, DT_CALCRECT | DT_SINGLELINE);
    DrawTextW(dc, L"Show advanced settings", -1, &en, DT_CALCRECT | DT_SINGLELINE);
    expect("DrawTextW measures English", std::to_wstring(zh.right == en.right), L"1");
    SIZE a{}, b{};
    GetTextExtentPoint32W(dc, L"展开高级设置", 6, &a);
    GetTextExtentPoint32W(dc, L"Show advanced settings", 22, &b);
    expect("GetTextExtentPoint32W", std::to_wstring(a.cx == b.cx), L"1");
    DeleteDC(dc);

    std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
