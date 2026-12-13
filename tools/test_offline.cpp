// SPDX-License-Identifier: MIT
// Synthetic inputs only. No game process, loader, game files or GPU required.
#include "版本.hpp"
#include "面板方案.hpp"
#include "平台接入.hpp"
#include <iostream>

namespace {
using namespace sks;
namespace fs = std::filesystem;

template<class T> void put(Bytes& b, size_t at, T v) {
    if (at + sizeof v > b.size()) b.resize(at + sizeof v);
    std::memcpy(b.data() + at, &v, sizeof v);
}
template<class T> void add(Bytes& b, T v) { put(b, b.size(), v); }
void name(Bytes& b, const std::string& s) {
    add(b, uint16_t(s.size()));
    b.insert(b.end(), s.begin(), s.end());
}
template<class F> void rejects(F fn, const char* expected) {
    try { fn(); }
    catch (const std::runtime_error& e) {
        if (std::string_view(e.what()) == expected) return;
        throw;
    }
    throw std::runtime_error(std::string("Expected rejection: ") + expected);
}

// One triangle, one mask and two keys. No production asset is embedded.
Bytes triangle(bool relative = true, std::string target = "左眼", float frame = 26.f) {
    constexpr size_t table = 320, vb = 400, ib = 436, tail = 448;
    Bytes file(tail + 24);
    put(file, 0, uint32_t(0x444f4d));
    put(file, 4, uint16_t(237));
    put(file, 8, uint16_t(1));
    put(file, 72, uint64_t(table));
    put(file, 80, uint64_t(vb));
    put(file, 88, uint64_t(ib));
    put(file, 96, uint64_t(tail));
    put(file, table+2, uint16_t(3));
    put(file, table+14, uint8_t(12));
    put(file, table+32, uint32_t(3));
    put(file, vb+12, 1.f);
    put(file, vb+28, 1.f);
    put(file, ib+2, uint16_t(1));
    put(file, ib+4, uint16_t(2));
    Bytes b;
    for (uint32_t v : {1u, 0u, 3u, 2u, 1u, unsigned(relative)}) add(b, v);
    add(b, 13.f);
    name(b, "mask");
    for (float value : {0.5f, 0.f, 1.f}) add(b, value);
    for (uint32_t k : {0u, 1u}) {
        name(b, k ? target : "Basis");
        add(b, 0u); add(b, int32_t(k ? 0 : -1));
        for (float v : {k ? frame : 0.f, 0.f, 1.f, 0.f}) add(b, v);
        add(b, uint8_t(0)); add(b, uint8_t(k)); add(b, k);
        if (k) {
            add(b, 0u); add(b, 4.f); add(b, 0.f); add(b, 0.f);
        }
    }
    constexpr char magic[] = "MHWKEYS";
    file.insert(file.end(), std::begin(magic), std::end(magic));
    add(file, 1u); add(file, uint64_t(b.size())); add(file, crc32(b));
    file.insert(file.end(), b.begin(), b.end());
    return file;
}

void shortcutTest() {
    namespace ui=platform;
    MSG msg{};
    msg.message=WM_HOTKEY;
    msg.wParam=ui::popupKeyId;
    msg.lParam=MAKELPARAM(0,VK_NEXT);
    check(ui::popupKey==VK_NEXT && std::wstring_view(ui::popupKeyName)==L"PgDn"
          && ui::popupKeyMessage(msg), "standalone Page Down");
    for (const auto other : {VK_F8,VK_HOME,VK_F9,VK_PRIOR}) {
        msg.lParam=MAKELPARAM(0,other);
        check(!ui::popupKeyMessage(msg), "unexpected standalone shortcut");
    }
    msg.lParam=MAKELPARAM(0,VK_NEXT);
    ++msg.wParam;
    check(!ui::popupKeyMessage(msg), "different registration");
    --msg.wParam;
    msg.message=WM_KEYDOWN;
    check(!ui::popupKeyMessage(msg), "ordinary key event");
    ui::Registration r;
    r.poll(0,nullptr,nullptr,nullptr);
    check(r.allowShortcut(), "standalone when Hub absent");
    WphApiV1 api{sizeof(WphApiV1),WPH_ABI_V1,
        [](const WphPluginV1*, WphHandle* h)->WphResult { *h=7; return WPH_OK; },
        [](WphHandle)->WphResult { return WPH_OK; }};
    r.poll(900,&api,[](HWND,void*)->HWND {return nullptr;},nullptr);
    check(!r.allowShortcut() && r.handle==7, "exclusive Hub entry");
    r.recover();
    check(!r.allowShortcut(), "Hub still retiring");
    r.poll(1800,&api,nullptr,nullptr);
    check(!r.handle && r.allowShortcut(), "restore PgDn after retirement");
    r.stop();
    check(!r.allowShortcut(), "no shortcut after shutdown");
    std::cout << "PASS standalone PgDn only, Hub takeover, fallback and shutdown\n";
}

void modelTest() {
    const Bytes bytes = triangle();
    const auto model = decodeModel(bytes);
    check(model.meshes.size()==1, "shape mesh");
    const auto& m = model.meshes.front();
    const Weights w{{"左眼", 0.5f}};
    const std::set<std::string> enabled{"左眼"};
    check(evaluate(m,w,0)==m.neutral, "mute");
    check(at<float>(evaluate(m,w,0,&enabled),0)==1.f, "mask");
    check(at<float>(evaluate(m,{{"左眼",2.f}},0,&enabled),0)==2.f, "upper bound");
    auto ordinary = bytes; ordinary.resize(448+24);
    check(decodeModel(ordinary).meshes.empty(), "ordinary MOD3");
    auto invalid = bytes; invalid.back() ^= 1;
    rejects([&]{ decodeModel(invalid); }, "invalid MHWKEYS length or checksum");
    invalid = bytes; put(invalid, 436, uint16_t(3));
    rejects([&]{ decodeModel(invalid); }, "invalid model index");
    rejects([]{ decodeModel(triangle(true, "Basis")); }, "duplicate key");
    rejects([]{ decodeModel(triangle(true, std::string("a\0b",3))); }, "invalid UTF-8 name");
    rejects([]{ decodeModel(triangle(true, "\xff")); }, "invalid UTF-8 name");
    rejects([]{ decodeModel(triangle(false, "eye", 0)); }, "unordered absolute frames");
    std::cout << "PASS MOD3 / MHWKEYS v1, mask, mute, range, invalid inputs\n";
}

void timeTest() {
    const auto m = decodeModel(triangle(false)).meshes.at(0);
    InputPose p; p.mode="manual";
    RowSettings edits;
    auto time = [&]{ return resolvePose(p,&edits,Control{},0,&m).time; };
    check(time()==13 && at<float>(evaluate(m,{},time()),0)==2.f, "model time");
    p.hasTime=true; p.absolute=0;
    check(time()==0 && evaluate(m,{},time())==m.neutral, "explicit zero");
    p.absolute=26; edits.time=0.f;
    check(time()==0, "manual zero");
    edits.time.reset();
    check(at<float>(evaluate(m,{},time()),0)==4.f, "last frame");
    std::istringstream script("mode play\nduration 3\nframe 0 0 eye_close_L\nframe 1 1 eye_close_L\nframe 1.2 0 eye_close_L\nframe 3 0 eye_close_L\n");
    const auto ctl=parseControl(script);
    Weights w;
    sample(ctl.tracks,0.5f,w);
    check(w.at("eye_close_L")==0.5f, "interpolation");
    std::istringstream dup("mode play\nframe 0 1 key\nframe 0 0 key\n");
    rejects([&]{ parseControl(dup); }, "invalid timeline");
    std::cout << "PASS absolute time 13 / explicit 0, track interpolation and validation\n";
}

void profileTest(const fs::path& out) {
    namespace c = catalog;
    check(std::size(c::templates)==17, "unexpected profile count");
    const int shinano=c::templateIndex("shinano");
    check(shinano>=0, "missing Shinano");
    std::vector<std::string_view> names;
    const auto& t=c::templates[shinano];
    for (int k=t.first; k<t.first+t.count; ++k) names.push_back(c::rules[k].name);
    auto matches=c::matchNames(names);
    check(c::suggested(matches)==shinano && matches[shinano].score()==42, "Shinano matching");
    const auto alias=c::matchNames({"Face.EYE_CLOSE_L_LOD1", "ｅｙｅ-close-R"});
    check(alias[shinano].score()==2, "normalization");
    const RowId id{"demo",0};
    Profile original;
    auto& edits=original.rows[id];
    check(applyCharacter(edits,matches,shinano,Control{})==42, "automatic bindings");
    edits.bindings["eye_close_R"]=-1;
    edits.manual["eye_close_L"]=0.25f;
    edits.time=0.f;
    const fs::path file=out / L"synthetic-profile.txt";
    saveProfile(original,file);
    const auto restored=readProfile(file);
    const auto& row=restored.rows.at(id);
    check(row.bindings==edits.bindings && row.time==edits.time && row.manual==edits.manual, "profile roundtrip");
    InputPose input; input.mode="auto"; input.face=true;
    input.available.set(); input.signals.fill(1.f);
    auto resolved=resolvePose(input,&edits,Control{});
    check(resolved.weights.at("eye_close_L")==0.25f && !resolved.weights.contains("eye_close_R"), "manual / unbound");
    edits.manual.clear();
    check(resolvePose(input,&edits,Control{}).weights.at("eye_close_L")!=0.25f, "resume");
    PanelData panel; panel.resolve();
    const auto snapshot=captureSave(panel);
    ++panel.revision;
    check(!commitSave(panel,snapshot) && panel.dirty, "stale save");
    check(commitSave(panel,captureSave(panel)) && !panel.dirty, "fresh save");
    std::cout << "PASS 17 profiles, Shinano 42, alias, binding, resume and save conflict\n";
}
}

int wmain(int argc, wchar_t** argv) {
    try {
        if (argc!=2 || !fs::path(argv[1]).is_absolute()) throw std::runtime_error("expected an absolute build output directory");
        shortcutTest(); modelTest(); timeTest(); profileTest(argv[1]);
        std::cout << "PASS World ShapeKeySystem " SKS_VERSION " offline tests\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
