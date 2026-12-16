// SPDX-License-Identifier: MIT
// Synthetic inputs only. No game process, loader, game files or GPU required.
#include "版本.hpp"
#include "面板方案.hpp"
#include "平台接入.hpp"
#include "NPC身份.hpp"
#include "面捕转接.hpp"
#include "编辑角色.hpp"
#include <roapi.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include "键名资源.inc"
#include <iostream>
#include <map>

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

void cinematicTest() {
    constexpr char path[] = R"(npc\npc002\mod\npc002_130\npc002_130)";
    check(npc::sceneNumber(path)==2 && npc::sceneNumber(R"(npc\npc026\mod\npc026)")==26,
          "cinematic body number");
    for (auto p : {R"(npc\npcbs\npcbs002\npcbs002)", R"(npc\npc002\mod\npc022)",
                   R"(npc\npc002\mod\npc002_130\npc002_130_hair)", R"(npc\npc002\mod\npc002_130\npc002_01)"})
        check(!npc::sceneNumber(p), "invalid cinematic body");

    // Unmapped reads fail, including attempts to use ordinary NPC data on a scene actor.
    struct Scene {
        uintptr_t base{0x10000000};
        std::map<uintptr_t,uintptr_t> fields;
        uintptr_t ptr(uintptr_t at) const { return fields.at(at); }
        unsigned word(uintptr_t at) const { return unsigned(ptr(at)); }
        bool is(uintptr_t at,uintptr_t tag) const { return ptr(at)==base+tag; }
    } s;
    constexpr uintptr_t owner=0x10000, other=0x30000, face=0x50000;
    npc::Identity id{};
    id.units=1; id.data=2; id.bodyRig=3; id.faceModel=4; id.bodyCount=171;
    id.actorTag=npc::sceneActor; id.faceTag=npc::sceneFace; id.face=face; id.number=2;
    std::array<char,64> body{};
    std::memcpy(body.data()+12,path,sizeof path);
    std::memcpy(id.bodyName.data(),path,sizeof path);
    id.body=reinterpret_cast<uintptr_t>(body.data());
    auto& m=s.fields;
    m[s.base+npc::managerOffset]=id.units;
    m[owner]=s.base+id.actorTag; m[owner+12]=2; m[owner+0x2a0]=id.body;
    m[owner+0x4a8]=id.data; m[owner+0x4a0]=m[id.body+0xb0]=id.bodyCount;
    m[id.body+0xa8]=id.bodyRig;
    m[face]=s.base+id.faceTag; m[face+12]=2; m[face+0x2a0]=id.faceModel;
    m[face+0xb70]=owner; m[face+0x998]=other;
    check(npc::current(s,owner,id), "cinematic face owner");
    m[face+0x998]=owner; m[face+0xb70]=other;
    check(!npc::current(s,owner,id), "ordinary owner must not substitute");
    m[face+0xb70]=owner; ++m[owner+0x4a8];
    check(!npc::current(s,owner,id), "retired actor pose");
    m[owner+0x4a8]=id.data; body[12+9]='3';
    check(!npc::current(s,owner,id), "reused body resource");
    std::cout << "PASS cinematic NPC identity, owner and lifetime\n";
}

void pickerTest() {
    using namespace sks::picker;
    std::string_view previous;
    for(auto& item:names){
        check(item.id>previous&&item.id.starts_with("npc")&&!item.title.empty(),"ordered npc ids");
        check(npcName(unsigned(std::stoi(std::string(item.id.substr(3)))))==item.title,"name index");
        previous=item.id;
    }
    check(std::size(names)>=122&&npcName(708)==L"酒场的活动接待员"&&npcName(714)==L"酒场的船员","gathering hub");
    std::vector<Choice> rows;
    auto add=[&](uint32_t kind,uint32_t npc,uint32_t slot=UINT_MAX){
        auto& c=rows.emplace_back();
        c.actor.kind=kind;c.actor.npc=npc;c.actor.slot=slot;c.actor.target.id=rows.size();
        c.actor.keyCount=501;c.separators=12;
        c.models={"pl/f_equip/pl106_0000/arm/mod/f_arm106_0000"};
    };
    add(WSK_NPC,713);add(WSK_NPC,713);add(WSK_NPC,2);add(WSK_CINEMATIC,2);
    add(WSK_PEER,0,5);add(WSK_PREVIEW,0);add(WSK_LOCAL,0);
    arrange(rows);
    check(rows[0].name==L"我的猎人"&&rows[1].name==L"选档猎人"&&rows[2].name==L"队友 6","actor order");
    check(rows[3].name==L"接待员"&&rows[6].name==L"过场 · 接待员","separate CG");
    check(rows[4].name!=rows[5].name&&rows[4].actor.target.id==1,"distinguish instances");
    check(rows[4].outfit==L"浴场"&&rows[4].count==L"489 个键","keys and costume");
    rows[0].models.push_back("pl/f_equip/pl105_0000/body/mod/f_body105_0000");
    rows[1].models={"plugins/worldmakeover/cache/unknown"};
    rows[2].actor.keyCount=rows[2].times=1;rows[2].separators=0;
    arrange(rows);
    check(rows[0].outfit==L"混搭"&&rows[1].outfit==L"未知装备"&&rows[2].count==L"1 条时间轴","mixed and unknown");
    check(npcName(999)==L"未命名角色 999","unknown NPC");
    std::cout<<"PASS Chinese picker, NPC names, duplicate instances, scene role, peer slot, outfit and key counts\n";
}
void namesTest(const fs::path& output) {
    winrt::init_apartment();
    labels::moduleHandle=GetModuleHandleW(nullptr);
    auto folder=output/(L"names-"+std::to_wstring(GetTickCount64()));
    check(labels::loadTables(folder),"embedded names");
    auto bank=labels::shared.load();
    check(bank->builtin.size()>=4853,"dictionary entries");
    auto blink=bank->describe("node.Eye_Left_Blink_LOD1");
    check(blink.zh==L"左眼：闭眼"&&blink.raw==L"node.Eye_Left_Blink_LOD1","alias");
    check(bank->describe("ｳｨﾝｸ２右").zh==L"右眼：wink2","width");
    check(bank->describe("=====EYE=====").display(0)==L"眼部","divider");
    check(bank->describe("unlisted_3").display(0)==L"unlisted_3","unknown");
    check(blink.display(1)==blink.raw&&blink.display(2).find(blink.raw)!=std::wstring::npos,"raw mode");
    check(blink.display(0,L"自定义")==L"自定义"&&labels::searchText(blink.search()).find(L"左眼闭眼")!=std::wstring::npos,"search");
    fs::create_directories(folder/"mods/names");fs::create_directories(folder/"user/names");
    std::ofstream(folder/"mods/names/a.json")<<R"({"labels":{"eye_close_L":"作者"}})";
    auto user=folder/"user/names/user.json";
    std::ofstream(user)<<R"({"schema":"sks.names/1","labels":{"eye_close_L":"玩家"}})";
    check(labels::loadTables(folder)&&labels::shared.load()->describe("eye_close_L").zh==L"玩家","override");
    std::ofstream(user)<<"{";
    check(!labels::loadTables(folder)&&labels::shared.load()->describe("eye_close_L").zh==L"玩家","partial file");
    combo::Capture::Weights coeff{};
    const auto& names=combo::Capture::names();
    auto channel=std::find(names.begin(),names.end(),"in.eyeBlinkLeft");
    check(names.size()==52&&channel!=names.end(),"52 inputs");
    coeff[channel-names.begin()]=.83f;
    auto preset=combo::parse("WSK1 t local * 0\ncapture\ngroup g a 1 0 0 0\noption a\nmap -1 * * eye_close_L rig.shinano 1 0 0\n");
    combo::CameraPose camera(coeff);
    check(camera.resolve(preset.groups[0].options[0].keys[0].cameraSlot)==.83f,"phone left");
    check(camera.resolve(catalog::lookup("shinano","eye_close_R"))==0.f,"phone right");
    check(!camera.resolve(catalog::lookup("shinano","eye_halfclose_R")),"missing phone signal");
    std::cout<<"PASS embedded translations, alias, name overrides, partial file and capture rig\n";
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

void upwardGazeTest() {
    namespace c = catalog;
    auto equal = [](float x, float y) { return std::abs(x-y) < 0.000002f; };
    for (int channel = 0; channel < SignalCount; ++channel) {
        const auto& spec = signalSpecs[channel];
        const bool up = channel==GazeUp || channel==EyePitchPosL || channel==EyePitchPosR;
        float last = 0.f;
        for (int i = -6000; i <= 6000; ++i) {
            const float angle = i * .01f;
            const float value = defaultSignalWeight(channel,angle);
            if (!up || i<=356)
                check(equal(value,faceWeight(angle,spec.zero,spec.full)), "unrelated signal or small glance");
            else
                check(value>last && value<.42f, "upward gaze lost range");
            last = value;
        }
        if (up) check(equal(defaultSignalWeight(channel,13.f),.37254902f) &&
                      equal(defaultSignalWeight(channel,22.7f),.3937247f), "upward gaze response");
    }

    // Distinguish a shared direction from averaging eye weights and driving each eye.
    InputPose input; input.mode="auto"; input.face=true; input.available.set();
    InputPose original=input;
    for (int channel : {GazeUp,EyePitchPosL,EyePitchPosR}) {
        const float angle = channel==GazeUp ? 13.f : (channel==EyePitchPosL ? 20.f : 6.f);
        input.signals[channel]=defaultSignalWeight(channel,angle);
        original.signals[channel]=faceWeight(angle,1.2f,13.f);
    }
    const float left=input.signals[EyePitchPosL], right=input.signals[EyePitchPosR];
    int profiles=0, shared=0, averaged=0, single=0;
    for (const auto& t : c::templates) {
        std::vector<std::string_view> names;
        for (int k=t.first; k<t.first+t.count; ++k) names.push_back(c::rules[k].name);
        RowSettings row;
        applyCharacter(row,c::matchNames(names),c::templateIndex(t.id),Control{});
        const auto automatic=resolvePose(input,&row,Control{});
        bool changed=false;
        for (int k=t.first; k<t.first+t.count; ++k) {
            const auto source=c::source(k);
            const auto v=signalValue(source,input,0.f);
            if (v==signalValue(source,original,0.f)) continue;
            const auto key=c::rules[k].name;
            check(v && std::string_view(c::rules[k].group)=="gaze" &&
                  automatic.weights.at(key)==*v, "unexpected change outside gaze");
            if (equal(*v,input.signals[GazeUp])) ++shared;
            else if (equal(*v,(left+right)/2)) ++averaged;
            else if (equal(*v,left) || equal(*v,right)) ++single;
            else throw std::runtime_error("invalid upward gaze mix");
            if (std::string_view(t.id)=="kaguya") {
                const bool isLeft=std::string_view(key)=="Iris_up_L";
                check(equal(*v,isLeft ? left : right), "left and right gaze swapped");
            }
            row.manual[key]=1.f;
            check(resolvePose(input,&row,Control{}).weights.at(key)==1.f, "manual gaze clipped");
            row.manual.erase(key);
            changed=true;
        }
        profiles+=changed;
    }
    check(profiles==16 && shared==1 && averaged==12 && single==8, "upward gaze mappings");
    std::cout << "PASS automatic upward gaze, 16 profiles, 21 mappings and manual range\n";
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
        pickerTest(); namesTest(argv[1]); shortcutTest(); cinematicTest(); modelTest(); timeTest(); upwardGazeTest(); profileTest(argv[1]);
        std::cout << "PASS World ShapeKeySystem " SKS_VERSION " offline tests\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
