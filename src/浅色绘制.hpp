#pragma once
// Native drawing for the cobalt selection pennant, the navigation dial and
// the miniature compass. All coordinates are local to the two UI surfaces.
namespace sks::skin {
inline void pennant(HDC dc,RECT r,int slant,COLORREF bg,bool pressed=false){
    fill(dc,r,bg);
    using namespace Gdiplus;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    int x=r.left,y=r.top,u=r.right,v=r.bottom;
    int d=std::max(2,slant),m=std::max(1,d/3);
    Point b[]={{x,y+m},{u,y+m},{u-d,v},{x,v}};
    Point a[]={{x,y},{u-m,y},{u-m-d,v-m},{x,v-m}};
    SolidBrush below(Color(189,204,243)),above(pressed?Color(8,37,148):rgb(day.brass));
    g.FillPolygon(&below,b,4);g.FillPolygon(&above,a,4);
}
inline void compass(Gdiplus::Graphics& g,float x,float y,float r){
    using namespace Gdiplus;
    auto state=g.Save();
    g.TranslateTransform(x,y);g.ScaleTransform(r/19.f,r/19.f);
    Pen rim(Color(121,152,218),.62f),blue(rgb(day.brass),.72f);
    g.DrawEllipse(&rim,-18,-18,36,36);g.DrawEllipse(&blue,-15,-15,30,30);
    for(int i=0;i<32;i++){
        g.DrawLine(&rim,0,-18,0,i%4?-17:-14);g.RotateTransform(11.25f);
    }
    SolidBrush needle(rgb(day.brass)),sky(Color(116,156,240)),paper(rgb(day.field));
    for(int i=0;i<4;i++){
        Point a[]={{0,-22},{0,0},{-4,-4}},b[]={{0,-22},{4,-4},{0,0}};
        g.FillPolygon(&needle,a,3);g.FillPolygon(&sky,b,3);g.RotateTransform(90.f);
    }
    g.FillEllipse(&needle,-5,-5,10,10);g.FillEllipse(&paper,-3,-3,6,6);
    g.FillEllipse(&needle,-1,-1,2,2);g.Restore(state);
}
inline void paperDial(Gdiplus::Graphics& g){
    using namespace Gdiplus;
    auto state=g.Save();
    g.TranslateTransform(109.f,267.f);
    LinearGradientBrush disc(Point(0,-73),Point(0,74),Color(220,231,252),Color(248,251,255));
    g.FillEllipse(&disc,-73,-73,146,146);
    Pen rim(Color(144,171,221),.55f),fine(Color(185,206,240),.52f),strong(Color(72,114,207),.78f);
    g.DrawEllipse(&fine,-75,-75,150,150);g.DrawEllipse(&rim,-72,-72,144,144);
    g.DrawEllipse(&fine,-65,-65,130,130);
    SolidBrush point(rgb(day.brass)),softPoint(Color(122,154,228));
    for(int i=0;i<120;i++){
        if(i%30==0){
            PointF star[]={{0,-79},{1.8f,-73},{5,-72},{1.8f,-71},{0,-65},{-1.8f,-71},{-5,-72},{-1.8f,-73}};
            g.FillPolygon(&point,star,8);
        }else if(i%15==0)g.FillEllipse(&softPoint,-1.7f,-73.7f,3.4f,3.4f);
        else g.DrawLine(i%5?&rim:&strong,0,-71,0,i%5?-69:-66);
        g.RotateTransform(3.f);
    }
    g.Restore(state);
}
}
