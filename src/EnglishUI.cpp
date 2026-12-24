// English panel layer for the ShapeKeySystem-World English fork (kong1912).
//
// The original panel code builds its text in Chinese. Instead of editing every
// string in the original sources (which change almost daily upstream), this file
// rewrites Chinese UI text to English at the Win32 boundary. It patches only this
// DLL's own import table, so the game and other plugins are never affected.
//
// - Table: EnglishUI_table.inc, generated from en/ui/ui_en.tsv.
// - Override or add lines without rebuilding: nativePC/plugins/WorldShapeKeys/ui_en.tsv
//   (same format: Chinese<TAB>English, \n for line breaks, # for comments).
// - Back to the Chinese panel: create an empty file nativePC/plugins/WorldShapeKeys/chinese_ui
// - Text typed into edit boxes (search, draft documents, names) is never changed,
//   except an edit box's starting text when it matches a table line exactly.
// - Not covered: tooltip text supplied through TTN_GETDISPINFO, the file dialog filter.
//
// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace sks_english {
namespace {

struct Pair { const wchar_t* zh; const wchar_t* en; };
const Pair builtinTable[] = {
#include "EnglishUI_table.inc"
};

struct Table {
    bool enabled = true;
    std::unordered_map<std::wstring, std::wstring> exact;
    std::vector<std::pair<std::wstring, std::wstring>> parts;  // most Chinese characters first
};

bool isCjk(wchar_t c) {
    return (c >= 0x3000 && c <= 0x9fff) || (c >= 0xf900 && c <= 0xfaff) || (c >= 0xff00 && c <= 0xffef);
}
bool hasCjk(std::wstring_view s) { return std::any_of(s.begin(), s.end(), isCjk); }
size_t cjkCount(std::wstring_view s) { return size_t(std::count_if(s.begin(), s.end(), isCjk)); }

std::wstring folder() {
    wchar_t path[MAX_PATH * 2]{};
    DWORD n = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path, DWORD(std::size(path)));
    std::wstring p(path, n);
    auto slash = p.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? std::wstring() : p.substr(0, slash + 1)) + L"WorldShapeKeys\\";
}

std::wstring unescape(std::wstring_view s) {
    std::wstring out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\\' && i + 1 < s.size()) {
            wchar_t c = s[++i];
            out += c == L'n' ? L'\n' : c == L't' ? L'\t' : c;
        } else {
            out += s[i];
        }
    }
    return out;
}

void readOverrides(const std::wstring& file, std::unordered_map<std::wstring, std::wstring>& into) {
    std::ifstream in(file.c_str(), std::ios::binary);
    if (!in) return;
    std::string bytes((std::istreambuf_iterator<char>(in)), {});
    if (bytes.size() > 4 * 1024 * 1024) return;
    if (bytes.rfind("\xEF\xBB\xBF", 0) == 0) bytes.erase(0, 3);
    int n = MultiByteToWideChar(CP_UTF8, 0, bytes.data(), int(bytes.size()), nullptr, 0);
    if (n <= 0) return;
    std::wstring text(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes.data(), int(bytes.size()), text.data(), n);
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L'\n', start);
        std::wstring_view line(text.data() + start, (end == std::wstring::npos ? text.size() : end) - start);
        if (!line.empty() && line.back() == L'\r') line.remove_suffix(1);
        auto tab = line.find(L'\t');
        if (!line.empty() && line.front() != L'#' && tab != std::wstring_view::npos && tab > 0)
            into[unescape(line.substr(0, tab))] = unescape(line.substr(tab + 1));
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
}

Table& table() {
    static Table t;
    static std::once_flag once;
    std::call_once(once, [] {
        auto dir = folder();
        if (GetFileAttributesW((dir + L"chinese_ui").c_str()) != INVALID_FILE_ATTRIBUTES) {
            t.enabled = false;
            return;
        }
        for (const auto& p : builtinTable) t.exact[unescape(p.zh)] = unescape(p.en);
        readOverrides(dir + L"ui_en.tsv", t.exact);
        for (const auto& [zh, en] : t.exact)
            // A lone character such as "前" only matches whole strings; fragments like " 帧" can match inside.
            if (cjkCount(zh) >= 2 || (cjkCount(zh) == 1 && zh.size() >= 2)) t.parts.emplace_back(zh, en);
        std::sort(t.parts.begin(), t.parts.end(),
                  [](const auto& a, const auto& b) {  // most Chinese characters first, then longest
                      auto ca = cjkCount(a.first), cb = cjkCount(b.first);
                      return ca != cb ? ca > cb : a.first.size() > b.first.size();
                  });
    });
    return t;
}

void replaceAll(std::wstring& s, std::wstring_view from, std::wstring_view to) {
    for (size_t at = s.find(from); at != std::wstring::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
}

std::wstring compose(std::wstring_view source) {
    auto& t = table();
    std::wstring s(source);
    if (auto hit = t.exact.find(s); hit != t.exact.end()) return hit->second;
    for (const auto& [zh, en] : t.parts)
        if (s.find(zh) != std::wstring::npos) replaceAll(s, zh, en);
    static const std::pair<const wchar_t*, const wchar_t*> punctuation[] = {
        {L"（", L"("}, {L"）", L")"}, {L"【", L"["}, {L"】", L"]"}, {L"、", L", "}, {L"：", L": "},
        {L"，", L", "}, {L"。", L". "}, {L"；", L"; "}, {L"！", L"!"}, {L"？", L"?"}, {L"　", L" "}};
    for (const auto& [zh, en] : punctuation) replaceAll(s, zh, en);
    while (!s.empty() && s.back() == L' ' && source.size() && source.back() != L' ' && source.back() != L'　') s.pop_back();
    return s;
}

}  // namespace

// Returns the English text, or the input unchanged when there is nothing to translate.
std::wstring translate(std::wstring_view source, bool exactOnly = false) {
    if (!hasCjk(source) || !table().enabled) return std::wstring(source);
    if (exactOnly) {
        auto hit = table().exact.find(std::wstring(source));
        return hit == table().exact.end() ? std::wstring(source) : hit->second;
    }
    static std::mutex lock;
    static std::unordered_map<std::wstring, std::wstring> cache;
    std::wstring key(source);
    {
        std::lock_guard guard(lock);
        if (auto hit = cache.find(key); hit != cache.end()) return hit->second;
    }
    auto result = compose(source);
    std::lock_guard guard(lock);
    if (cache.size() > 8192) cache.clear();
    cache.emplace(std::move(key), result);
    return result;
}

namespace {

decltype(&SetWindowTextW) realSetWindowText = nullptr;
decltype(&CreateWindowExW) realCreateWindowEx = nullptr;
decltype(&SendMessageW) realSendMessage = nullptr;
decltype(&DrawTextW) realDrawText = nullptr;
decltype(&DrawTextExW) realDrawTextEx = nullptr;
decltype(&MessageBoxW) realMessageBox = nullptr;
decltype(&GetTextExtentPoint32W) realTextExtent = nullptr;

bool isClass(HWND window, const wchar_t* name) {
    wchar_t buffer[32]{};
    return window && GetClassNameW(window, buffer, int(std::size(buffer))) && _wcsicmp(buffer, name) == 0;
}
bool isEditClass(LPCWSTR name) { return name && !IS_INTRESOURCE(name) && _wcsicmp(name, L"EDIT") == 0; }

bool storesStrings(HWND window, bool combo) {
    auto style = GetWindowLongW(window, GWL_STYLE);
    bool ownerDraw = combo ? (style & (CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE)) != 0
                           : (style & (LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE)) != 0;
    bool hasStrings = combo ? (style & CBS_HASSTRINGS) != 0 : (style & LBS_HASSTRINGS) != 0;
    return !ownerDraw || hasStrings;
}

BOOL WINAPI hookSetWindowText(HWND window, LPCWSTR text) {
    if (!text) return realSetWindowText(window, text);
    auto english = translate(text, isClass(window, L"Edit"));
    if (english == text) return realSetWindowText(window, text);
    // The panel compares the current caption with its Chinese text before setting it;
    // skip identical English captions so controls don't repaint on every update.
    int length = GetWindowTextLengthW(window);
    if (length == int(english.size())) {
        std::wstring now(size_t(length) + 1, L'\0');
        now.resize(size_t(GetWindowTextW(window, now.data(), length + 1)));
        if (now == english) return TRUE;
    }
    return realSetWindowText(window, english.c_str());
}

HWND WINAPI hookCreateWindowEx(DWORD exStyle, LPCWSTR className, LPCWSTR windowName, DWORD style, int x, int y,
                               int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param) {
    if (!windowName || IS_INTRESOURCE(windowName))
        return realCreateWindowEx(exStyle, className, windowName, style, x, y, width, height, parent, menu, instance, param);
    auto english = translate(windowName, isEditClass(className));
    return realCreateWindowEx(exStyle, className, english.c_str(), style, x, y, width, height, parent, menu, instance, param);
}

LRESULT WINAPI hookSendMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    auto withText = [&](bool exactOnly) -> LRESULT {
        auto text = reinterpret_cast<LPCWSTR>(lParam);
        if (!text || IS_INTRESOURCE(text)) return realSendMessage(window, message, wParam, lParam);
        auto english = translate(text, exactOnly);
        return realSendMessage(window, message, wParam, reinterpret_cast<LPARAM>(english.c_str()));
    };
    auto withToolInfo = [&]() -> LRESULT {
        auto info = reinterpret_cast<const TTTOOLINFOW*>(lParam);
        if (!info || !info->lpszText || info->lpszText == LPSTR_TEXTCALLBACKW || IS_INTRESOURCE(info->lpszText))
            return realSendMessage(window, message, wParam, lParam);
        auto english = translate(info->lpszText);
        TTTOOLINFOW copy = *info;
        copy.lpszText = english.data();
        return realSendMessage(window, message, wParam, reinterpret_cast<LPARAM>(&copy));
    };
    switch (message) {
    case WM_SETTEXT:
        return withText(isClass(window, L"Edit"));
    case CB_ADDSTRING: case CB_INSERTSTRING: case CB_FINDSTRING: case CB_FINDSTRINGEXACT: case CB_SELECTSTRING:
        return storesStrings(window, true) ? withText(false) : realSendMessage(window, message, wParam, lParam);
    case LB_ADDSTRING: case LB_INSERTSTRING: case LB_FINDSTRING: case LB_FINDSTRINGEXACT: case LB_SELECTSTRING:
        return storesStrings(window, false) ? withText(false) : realSendMessage(window, message, wParam, lParam);
    case EM_SETCUEBANNER:
        return withText(false);
    case TTM_ADDTOOLW: case TTM_SETTOOLINFOW: case TTM_UPDATETIPTEXTW:
        return withToolInfo();
    default:
        return realSendMessage(window, message, wParam, lParam);
    }
}

int WINAPI hookDrawText(HDC dc, LPCWSTR text, int count, LPRECT rect, UINT format) {
    if (!text || (format & DT_MODIFYSTRING)) return realDrawText(dc, text, count, rect, format);
    auto english = translate(std::wstring_view(text, count < 0 ? wcslen(text) : size_t(count)));
    return realDrawText(dc, english.c_str(), int(english.size()), rect, format);
}

int WINAPI hookDrawTextEx(HDC dc, LPWSTR text, int count, LPRECT rect, UINT format, LPDRAWTEXTPARAMS params) {
    if (!text || (format & DT_MODIFYSTRING)) return realDrawTextEx(dc, text, count, rect, format, params);
    auto english = translate(std::wstring_view(text, count < 0 ? wcslen(text) : size_t(count)));
    return realDrawTextEx(dc, english.data(), int(english.size()), rect, format, params);
}

int WINAPI hookMessageBox(HWND owner, LPCWSTR text, LPCWSTR caption, UINT type) {
    auto body = text ? translate(text) : std::wstring();
    auto title = caption ? translate(caption) : std::wstring();
    return realMessageBox(owner, text ? body.c_str() : nullptr, caption ? title.c_str() : nullptr, type);
}

BOOL WINAPI hookTextExtent(HDC dc, LPCWSTR text, int count, LPSIZE size) {
    if (!text || count <= 0) return realTextExtent(dc, text, count, size);
    auto english = translate(std::wstring_view(text, size_t(count)));
    return realTextExtent(dc, english.c_str(), int(english.size()), size);
}

struct Hook { const char* module; const char* name; void* replacement; void** original; };
const Hook hooks[] = {
    {"user32.dll", "SetWindowTextW", reinterpret_cast<void*>(&hookSetWindowText), reinterpret_cast<void**>(&realSetWindowText)},
    {"user32.dll", "CreateWindowExW", reinterpret_cast<void*>(&hookCreateWindowEx), reinterpret_cast<void**>(&realCreateWindowEx)},
    {"user32.dll", "SendMessageW", reinterpret_cast<void*>(&hookSendMessage), reinterpret_cast<void**>(&realSendMessage)},
    {"user32.dll", "DrawTextW", reinterpret_cast<void*>(&hookDrawText), reinterpret_cast<void**>(&realDrawText)},
    {"user32.dll", "DrawTextExW", reinterpret_cast<void*>(&hookDrawTextEx), reinterpret_cast<void**>(&realDrawTextEx)},
    {"user32.dll", "MessageBoxW", reinterpret_cast<void*>(&hookMessageBox), reinterpret_cast<void**>(&realMessageBox)},
    {"gdi32.dll", "GetTextExtentPoint32W", reinterpret_cast<void*>(&hookTextExtent), reinterpret_cast<void**>(&realTextExtent)},
};

// Points this DLL's own import entries at the hooks above. Nothing outside this DLL changes.
void patchOwnImports() {
    auto base = reinterpret_cast<BYTE*>(&__ImageBase);
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!directory.VirtualAddress || !directory.Size) return;
    for (auto entry = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + directory.VirtualAddress); entry->Name; ++entry) {
        auto module = reinterpret_cast<const char*>(base + entry->Name);
        auto names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + (entry->OriginalFirstThunk ? entry->OriginalFirstThunk : entry->FirstThunk));
        auto slots = reinterpret_cast<IMAGE_THUNK_DATA*>(base + entry->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            auto byName = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
            for (const auto& hook : hooks) {
                if (_stricmp(module, hook.module) != 0 || std::strcmp(reinterpret_cast<const char*>(byName->Name), hook.name) != 0)
                    continue;
                DWORD old = 0;
                if (!VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), PAGE_READWRITE, &old)) break;
                *hook.original = reinterpret_cast<void*>(slots->u1.Function);
                slots->u1.Function = reinterpret_cast<decltype(slots->u1.Function)>(hook.replacement);
                VirtualProtect(&slots->u1.Function, sizeof(slots->u1.Function), old, &old);
                break;
            }
        }
    }
}

// Runs once while the DLL loads. Only patches memory; the table is built on first use.
struct Install { Install() { patchOwnImports(); } } install;

}  // namespace
}  // namespace sks_english
