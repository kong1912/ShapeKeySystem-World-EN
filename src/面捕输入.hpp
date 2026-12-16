#pragma once
#include "组合预设.hpp"

namespace sks::combo {
// Local bridge file only. No network listener. Accept the ordered 52 coefficients,
// never a pose, address or executable expression. A stale file cannot arm a session.
struct Capture {
    using Weights=std::array<float,52>;
    T next{},until{},target{},sequence{};
    bool seeded{};
    Weights weights{};
    static const std::vector<S>& names(){
        static const auto list=[](){
            std::vector<S> out;
            for(auto& r:catalog::rules)if(S(r.profile)=="arkit"&&r.name[0]>='a'&&r.name[0]<='z')
                out.emplace_back(S("in.")+r.name);
            std::sort(out.begin(),out.end());return out;
        }();
        return list;
    }
    static bool parseFrame(const S& text,T& seq,Weights& data){
        if(text.size()>8192||!text.size())return false;
        std::istringstream f(text);f.imbue(std::locale::classic());
        auto expect=[&](char c){char x{};return (f>>x)&&x==c;};
        auto name=[&](const char* s){S x;return (f>>std::quoted(x))&&x==s&&expect(':');};
        if(!expect('{')||!name("seq")||!(f>>seq)||!expect(',')||!name("w")||!expect('['))return false;
        for(size_t i=0;i<data.size();++i){
            if(i&&!expect(','))return false;
            float x;if(!(f>>x)||!std::isfinite(x)||x<0||x>1)return false;
            data[i]=x;
        }
        if(!expect(']'))return false;
        // The bridge can optionally include head and eye arrays or nulls.
        for(auto field:{"head","le","re"}){
            f>>std::ws;if(f.peek()=='}')break;
            if(!expect(',')||!name(field))return false;
            f>>std::ws;
            if(f.peek()=='n'){
                for(char c:S("null"))if(f.get()!=c)return false;
            }else{
                if(!expect('['))return false;
                for(int i=0;i<(S(field)=="head"?6:3);i++){float x;if((i&&!expect(','))||!(f>>x)||!std::isfinite(x))return false;}
                if(!expect(']'))return false;
            }
        }
        if(!expect('}'))return false;
        f>>std::ws;return f.eof();
    }
    void poll(T session,T now,const fs::path& file){
        if(target!=session){*this={};target=session;}
        if(now<next)return;next=now+30;
        try{
            std::error_code ec;
            if(fs::file_size(file,ec)>8192||ec)return;
            Weights data{};T seq{};
            if(!parseFrame(loadText(file),seq,data))return;
            if(!seeded){seeded=true;sequence=seq;return;}
            if(sequence!=seq){sequence=seq;until=now+250;weights=data;}
        }catch(...){}
    }
};
}
