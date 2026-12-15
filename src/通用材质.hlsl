// A material-independent path for skinned MOD3 surfaces. Like the original
// subscene passes it uses the mirror camera, reversed Z and linear HDR.
cbuffer Camera : register(b0) {
    row_major float4x4 vp;
    row_major float4x4 view;
    row_major float4x4 projection;
    row_major float4x4 inverseView;
};
StructuredBuffer<float4> joints : register(t0);
struct Vertex {
    float3 p : POSITION;
    float3 n : NORMAL;
    float2 uv : TEXCOORD;
    uint4 id[2] : BLENDINDICES;
    uint4 weight[2] : BLENDWEIGHT;
};
struct Surface {
    float4 p : SV_Position;
    float3 world : WorldPosition;
    float3 n : WorldNormal;
    float2 uv : TEXCOORD;
};
Surface SurfaceVS(Vertex v){
    float4 x=0,y=0,z=0;
    [unroll] for(uint k=0;k<2;++k)[unroll] for(uint i=0;i<4;++i){
        uint j=3*v.id[k][i];
        float w=v.weight[k][i];
        if(w>0){x+=w*joints[j];y+=w*joints[j+1];z+=w*joints[j+2];}
    }
    float inv=1/max(1.,dot(float4(v.weight[0]+v.weight[1]),float4(1,1,1,1)));
    float4 a=float4(v.p,1);
    Surface o;
    o.world=float3(dot(x,a),dot(y,a),dot(z,a))*inv;
    o.p=mul(float4(o.world,1),vp);
    o.n=float3(dot(x.xyz,v.n),dot(y.xyz,v.n),dot(z.xyz,v.n))*inv;
    o.uv=v.uv;
    return o;
}
cbuffer Scene : register(b5){uint4 meta;float4 controls;float4 sh[7];};
cbuffer Lamps : register(b6){float4 lamps[256*14];};
Texture2D diffuse : register(t9);
Texture2D normals : register(t10);
Texture2D emission : register(t11);
Texture2D rmt : register(t12);
SamplerState linearSampler : register(s0);
float4 SurfacePS(Surface v,bool front:SV_IsFrontFace):SV_Target {
    float4 base=diffuse.Sample(linearSampler,v.uv);
    float2 nm=normals.Sample(linearSampler,v.uv).rg*2-1;
    float2 roughMetal=rmt.Sample(linearSampler,v.uv).rg;
    float3 glow=emission.Sample(linearSampler,v.uv).rgb;
    float3 n=v.n*(front?1.:-1.);
    n*=rsqrt(max(1e-10,dot(n,n)));
    float3 dx=ddx(v.world),dy=ddy(v.world);
    float2 du=ddx(v.uv),dv=ddy(v.uv);
    float3 x=cross(dy,n),y=cross(n,dx);
    float3 t=x*du.x+y*dv.x,b=x*du.y+y*dv.y;
    n+=rsqrt(max(1e-12,max(dot(t,t),dot(b,b))))*(nm.x*t-nm.y*b);
    n*=rsqrt(max(1e-10,dot(n,n)));
    clip(base.a-.02);
    float3 eye=normalize(inverseView[3].xyz-v.world);
    float4 N=float4(n,1);
    float3 ambient=max(.08,float3(dot(sh[0],N),dot(sh[1],N),dot(sh[2],N)));
    // The display pass expects scene-linear radiance, even when all we
    // have is an authored base map. Preserve readability in unlit rooms.
    float3 diffuseColor=pow(saturate(base.rgb),.72);
    float3 color=(2.35+min(2.0,ambient))*diffuseColor;
    [loop] for(uint i=0;i<min(meta.y,24u);++i){
        uint start=14*i;
        uint kind=asuint(lamps[start+2].x)&255;
        float3 dir=lamps[start+1].xyz;
        float falloff=1;
        if(kind!=1){
            float4 pos=lamps[start];
            float3 delta=pos.xyz-v.world;
            float d=max(length(delta),1e-4);
            dir=delta/d;
            falloff=saturate(1-d/max(.001,pos.w));falloff*=falloff;
            if(kind==3)falloff*=saturate(dot(dir,lamps[start+1].xyz));
        }
        float spec=pow(saturate(dot(n,normalize(dir+eye))),lerp(90.,6.,saturate(roughMetal.x)));
        float3 response=diffuseColor+spec*lerp(.06,diffuseColor,saturate(roughMetal.y));
        color+=min(16.,max(0.,lamps[start+3].rgb))*response*(falloff*saturate(dot(dir,n))*.31831);
    }
    return float4(max(color+3*glow,0),saturate(base.a));
}

// Wearable geometry has no terrain tessellation or foliage instances.
// Keep the original non-instanced pixel stage and synthesize its exact inputs.
struct GearVertex {
    float3 p:POSITION;
    float4 normal:NORMAL;
    float4 tangent:TANGENT;
    float2 uv:TEXCOORD0;
    float2 uv2:TEXCOORD1;
    float4 color:COLOR;
    uint4 id[2]:BLENDINDICES;
    uint4 weight[2]:BLENDWEIGHT;
};
struct GearSurface {
    float4 pos:SV_Position;
    float3 world:WorldPosition;
    float4 normal:WorldNormal;
    float4 tangent:WorldTangent;
    float4 binormal:WorldBiNormal;
    float4 uv:UV_Pack;
    float4 color:VertexColor;
    nointerpolation uint4 flags:GenericParam;
};
struct TranslucentGear {
    float4 pos:SV_Position;
    float3 world:WorldPosition;
    float4 normal:WorldNormal;
    float4 tangent:WorldTangent;
    float4 binormal:WorldBiNormal;
    float4 uv:UV_Pack;
    float4 gi:VertexGI;
    float4 color:VertexColor;
    nointerpolation uint4 flags:GenericParam;
};
GearSurface OutfitVS(GearVertex a) {
    float3x4 m=0;
    float sum=0;
    [unroll] for(uint k=0;k<2;k++) [unroll] for(uint i=0;i<4;i++) {
        uint j=3*a.id[k][i];
        float w=a.weight[k][i];sum+=w;
        if(w>0) m+=float3x4(joints[j],joints[j+1],joints[j+2])*w;
    }
    m/=max(1.,sum);
    GearSurface s;
    s.world=mul(m,float4(a.p,1));
    s.pos=mul(float4(s.world,1),vp);
    float3 n=mul((float3x3)m,a.normal.xyz);
    float3 t=mul((float3x3)m,a.tangent.xyz);
    n*=rsqrt(max(dot(n,n),1.e-9));
    t-=n*dot(t,n);t*=rsqrt(max(dot(t,t),1.e-9));
    s.normal=float4(n,a.normal.w);
    s.tangent=float4(t,a.tangent.w);
    s.binormal=float4(cross(n,t)*(a.tangent.w<0?-1.:1.),1);
    s.uv=float4(a.uv,a.uv2);s.color=a.color;s.flags=0;
    return s;
}
TranslucentGear OutfitGIVS(GearVertex v) {
    GearSurface s=OutfitVS(v);
    TranslucentGear o;
    o.pos=s.pos;o.world=s.world;o.normal=s.normal;o.tangent=s.tangent;o.binormal=s.binormal;
    o.uv=s.uv;o.color=s.color;o.flags=s.flags;
    float4 n=float4(s.normal.xyz,1);
    o.gi=float4(max(.05,float3(dot(sh[0],n),dot(sh[1],n),dot(sh[2],n))),1);
    return o;
}

struct WearableWave {
    float4 pos:SV_Position;
    float3 wave:WavePosition;
    float3 origin:OriginPosition;
    float3 world:WorldPosition;
    float4 normal:WorldNormal;
    float4 tangent:WorldTangent;
    float4 binormal:WorldBiNormal;
    float4 uv:UV_Pack;
    float4 color:VertexColor;
    float4 tint:Color;
};
WearableWave OutfitWaveVS(GearVertex v){
    GearSurface s=OutfitVS(v);
    WearableWave o;
    o.pos=s.pos;o.origin=o.wave=v.p;o.world=s.world;
    o.normal=s.normal;o.tangent=s.tangent;o.binormal=s.binormal;
    o.uv=s.uv;o.color=s.color;o.tint=1;
    return o;
}
