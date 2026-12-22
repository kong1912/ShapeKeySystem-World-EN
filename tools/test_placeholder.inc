// SPDX-License-Identifier: GPL-3.0-only
void placeholderTest(){
    constexpr uint64_t table=320,vb=table+80,ib=vb+128,tail=ib+12;
    Bytes b(tail+24);
    put<uint32_t>(b,0,0x444f4d);put<uint16_t>(b,4,237);put<uint16_t>(b,8,1);
    put(b,72,table);put(b,80,vb);put(b,88,ib);put(b,96,tail);
    put<uint16_t>(b,table+2,4);b[table+14]=32;put<uint32_t>(b,table+32,6);
    b[vb+32+20]=1; // UV seams alone do not create visible geometry.
    for(unsigned i=0;i<6;i++)put<uint16_t>(b,ib+i*2,uint16_t(i%4));
    const auto hint=emptyQuadLayout(b);
    check(hint[2]==4,"missing zero-area placeholder");
    Bytes row(b.begin()+table,b.begin()+table+80);
    row[24]=123;
    check(matchesEmptyQuad(hint,row),"runtime layout id");
    for(int i:{2,6,14,28,32,36}){
        auto changed=row;changed[i]^=1;
        check(!matchesEmptyQuad(hint,changed),"changed runtime row");
    }
    check(!matchesEmptyQuad(hint,{})&&!matchesEmptyQuad({},row),"missing layout");
    for(size_t i:std::array<size_t,9>{8,table+16,table+20,table+36,vb,vb+32,vb+32+24,ib,96}){
        auto changed=b;changed[i]=9;
        check(emptyQuadLayout(changed)==EmptyQuad{},"unexpected mirror exclusion");
    }
    b.push_back(0);check(emptyQuadLayout(b)==EmptyQuad{},"unexpected trailing data");
}
