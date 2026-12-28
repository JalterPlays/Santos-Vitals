#pragma once
// Rendering helpers. Decode each embedded 2x PNG once per DPI change.
// Native HDC blits keep the animated surfaces independent of the countdowns.
namespace hud {
enum Asset { City, Brand, FoodPanel, DrinkPanel, Controls, Run, Burger, Soda, Track,
             Fuel, Water, Tail, Lamp, Pulse, Dot, Rewind, Refresh, Glint, Wave, Badge, Danger, Gear, Screen, SleepIcon, TickIcon, Server, Down, Back, Speaker, Keys, DangerGlow, Total };
enum Face { Text, Strong, Display, Clock };
constexpr double pi=3.141592653589793;
inline double clamp01(double v){return std::clamp(v,0.,1.);}
inline double ease(double n){double x=1-clamp01(n);return 1-x*x*x;}
inline double sine(double t){return .5+.5*std::sin(t);}
inline int mix(int a,int b,double t){
    int r=0;
    for(int i:{0,8,16}){
        int start=(a>>i)&255, end=(b>>i)&255;
        r|=int(start+(end-start)*clamp01(t)+.5)<<i;
    }
    return r;
}
struct Sprite {
    HDC dc=nullptr;
    HGDIOBJ old=nullptr;
    HBITMAP image=nullptr;
    int w=0,h=0;
    Sprite()=default;
    Sprite(const Sprite&)=delete;
    ~Sprite(){clear();}
    void clear(){
        if(dc){SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);dc=nullptr;}
    }
    bool load(HINSTANCE app,int id,double z){
        clear();
        auto r=FindResourceW(app,MAKEINTRESOURCEW(id),RT_RCDATA);
        auto bytes=static_cast<BYTE*>(LockResource(LoadResource(app,r)));
        auto stream=SHCreateMemStream(bytes,SizeofResource(app,r));
        if(!stream)return false;
        bool ok=false;
        {
            Gdiplus::Bitmap original(stream);
            if(original.GetLastStatus()==Gdiplus::Ok){
                w=std::max(1,px(original.GetWidth()*.5,z));
                h=std::max(1,px(original.GetHeight()*.5,z));
                void* pixels=nullptr;
                BITMAPINFO bi{};
                bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
                bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
                bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
                bi.bmiHeader.biCompression=BI_RGB;
                image=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
                if(image){
                    dc=CreateCompatibleDC(nullptr);
                    old=SelectObject(dc,image);
                    Gdiplus::Bitmap target(w,h,4*w,PixelFormat32bppPARGB,static_cast<BYTE*>(pixels));
                    Gdiplus::Graphics g(&target);
                    g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
                    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
                    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                    ok=g.DrawImage(&original,0,0,w,h)==Gdiplus::Ok;
                }
            }
        }
        stream->Release();return ok;
    }
};
inline Sprite images[Total];
inline bool prepare(HINSTANCE app,double z){
    for(int i=0;i<Total;i++)if(!images[i].load(app,200+i,z))return false;
    return true;
}
struct Surface {
    HDC target,dc;
    HBITMAP bmp;
    HGDIOBJ old;
    int w,h,outW,outH;
    double z;
    Surface(HDC dest,int width,int height,double factor=zoom,bool aa=false):target(dest),
        w(aa?width*2:width),h(aa?height*2:height),outW(width),outH(height),z(factor*(aa?2:1)){
        dc=CreateCompatibleDC(target);bmp=CreateCompatibleBitmap(target,w,h);
        old=SelectObject(dc,bmp);SetBkMode(dc,TRANSPARENT);
    }
    ~Surface(){
        if(target&&outW==w)BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);
        else if(target){
            SetStretchBltMode(target,HALFTONE);SetBrushOrgEx(target,0,0,nullptr);
            StretchBlt(target,0,0,outW,outH,dc,0,0,w,h,SRCCOPY);
        }
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    }
    void fill(int col){
        RECT r{0,0,w,h};SetDCBrushColor(dc,rgb(col));
        FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void art(int a,double x,double y,double width,double height,double opacity=1){
        auto& p=images[a];if(opacity<=0||!p.dc)return;
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(255*clamp01(opacity)+.5),AC_SRC_ALPHA};
        AlphaBlend(dc,px(x,z),px(y,z),px(width,z),px(height,z),p.dc,0,0,p.w,p.h,blend);
    }
    void glow(int a,double x,double y,double size,double opacity=1){
        art(a,x-size/2,y-size/2,size,size,opacity);
    }
    void box(float x,float y,float width,float height,float radius,int color,int line=0){
        if(width<=0||height<=0)return;
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.ScaleTransform((float)z,(float)z);
        GraphicsPath p;float d=std::min({2*radius,width,height});
        if(d<1)p.AddRectangle(RectF(x,y,width,height));
        else{
            p.AddArc(x,y,d,d,180,90);p.AddArc(x+width-d,y,d,d,270,90);
            p.AddArc(x+width-d,y+height-d,d,d,0,90);p.AddArc(x,y+height-d,d,d,90,90);p.CloseFigure();
        }
        SolidBrush brush(Color(0xff000000u|color));g.FillPath(&brush,&p);
        if(line){Pen pen(Color(0xff000000u|line),1.f);g.DrawPath(&pen,&p);}
    }
    void text(const wchar_t* str,Box b,int size,int color,Face style=Text,int align=DT_CENTER){
        const wchar_t* family=style==Display?L"Barlow Condensed Black":style==Clock?L"Barlow Condensed":
            style==Strong?L"Barlow SemiBold":L"Barlow Medium";
        int weight=style==Display?FW_BLACK:style==Clock?FW_BOLD:style==Strong?FW_SEMIBOLD:FW_MEDIUM;
        HFONT f=CreateFontW(-px(size,z),0,0,0,weight,style==Display,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,family);
        auto prev=SelectObject(dc,f);
        SetTextColor(dc,rgb(color));RECT r=rect(b,z);
        DrawTextW(dc,str,-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        SelectObject(dc,prev);DeleteObject(f);
    }
    void triangle(float x,float y,float size,int col){
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform((float)z,(float)z);
        SolidBrush b(Color(0xff000000u|col));
        PointF pts[]={{x,y},{x+size*.85f,y+size/2},{x,y+size}};
        g.FillPolygon(&b,pts,3);
    }
    void star(float x,float y,float r,int col,bool filled){
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform((float)z,(float)z);
        PointF points[10];
        for(int i=0;i<10;++i){
            double angle=pi*(i*.2-.5);
            double radius=i%2?r*.5:r;
            points[i]=PointF(float(x+std::cos(angle)*radius),float(y+std::sin(angle)*radius));
        }
        Color color(0xff000000u|col);
        if(filled){SolidBrush b(color);g.FillPolygon(&b,points,10);}
        Pen p(color,1.45f);p.SetLineJoin(LineJoinRound);g.DrawPolygon(&p,points,10);
    }
    void dial(int i,int x,int y,double fraction,double warning=0){
        art(Track,x-105,y-105,210,210);
        if(fraction<=0)return;
        // Reveal the colored segments with a radial clipping sector.
        int saved=SaveDC(dc);
        if(fraction<.99999){
            POINT p[32]={{px(x,z),px(y,z)}};
            for(int k=0;k<=30;k++){
                double a=(136+268*fraction*k/30.)*pi/180.;
                p[k+1]={px(x+158*std::cos(a),z),px(y+158*std::sin(a),z)};
            }
            auto sector=CreatePolygonRgn(p,32,WINDING);SelectClipRgn(dc,sector);DeleteObject(sector);
        }
        if(warning<1)art(i?Water:Fuel,x-105,y-105,210,210);
        if(warning>0)art(Danger,x-105,y-105,210,210,warning);
        RestoreDC(dc,saved);
    }
};
}
using namespace hud;
