// Core Graphics-style procedural art on Windows GDI+. Coordinates remain y-up.
#pragma once
#include <gdiplus.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
struct CGPoint{double x,y;};struct CGSize{double width,height;};struct CGRect{CGPoint origin;CGSize size;};
static CGRect CGRectMake(double x,double y,double w,double h){return {{x,y},{w,h}};}
enum {kCGImageAlphaNone,kCGImageAlphaPremultipliedLast,kCGLineCapRound,kCGLineJoinRound,kCGTextFill,kCGTextFillStroke,kCGBlendModeClear,kCTFontOrientationHorizontal,kCFStringEncodingUTF8};
static constexpr int CGAffineTransformIdentity=0;
using CGColorSpaceRef=int; inline int CGColorSpaceCreateDeviceRGB(){return 4;} inline int CGColorSpaceCreateDeviceGray(){return 1;} inline void CGColorSpaceRelease(int){}
struct WinDraw {
 using C=Gdiplus::Color;
 struct State{C fill{255,0,0,0},stroke{255,0,0,0};float lw=1,tx=0,ty=0;bool clear=false,textStroke=false;} s;
 std::vector<std::pair<State,Gdiplus::GraphicsState>> stack;
 int w,h,n; unsigned char *dst; std::vector<unsigned char> work;
 Gdiplus::Bitmap bm;Gdiplus::Graphics g;Gdiplus::GraphicsPath path;Gdiplus::PointF last{};bool fresh=true;
 WinDraw(void* d,int W,int H,int N):w(W),h(H),n(N),dst((unsigned char*)d),work(N==1?size_t(W)*H*4:0),bm(W,H,W*4,PixelFormat32bppPARGB,N==1?work.data():dst),g(&bm){
 g.SetPageUnit(Gdiplus::UnitPixel);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);g.TranslateTransform(0,(float)h);g.ScaleTransform(1,-1);}
 ~WinDraw(){g.Flush(Gdiplus::FlushIntentionSync);if(n==1)for(size_t i=0;i<work.size()/4;i++)dst[i]=work[i*4];}
};
using CGContextRef=WinDraw*;
inline CGContextRef CGBitmapContextCreate(void*d,int w,int h,int,int,int n,int){return new WinDraw(d,w,h,n);}
inline void CGContextRelease(CGContextRef g){delete g;}
inline void CGContextSaveGState(CGContextRef g){g->stack.emplace_back(g->s,g->g.Save());}
inline void CGContextRestoreGState(CGContextRef g){auto v=g->stack.back();g->stack.pop_back();g->g.Restore(v.second);g->s=v.first;}
inline void CGContextTranslateCTM(CGContextRef g,float x,float y){g->g.TranslateTransform(x,y);}
inline void CGContextRotateCTM(CGContextRef g,float a){g->g.RotateTransform(a*57.29578f);}
inline void CGContextScaleCTM(CGContextRef g,float x,float y){g->g.ScaleTransform(x,y);}
static BYTE wcol(float n){return BYTE(std::clamp(n,0.f,1.f)*255+.5f);}
static Gdiplus::Color color32(float r,float g,float b,float a){return Gdiplus::Color(wcol(a),wcol(b),wcol(g),wcol(r));}
inline void CGContextSetRGBFillColor(CGContextRef g,float r,float v,float b,float a){g->s.fill=color32(r,v,b,a);}
inline void CGContextSetRGBStrokeColor(CGContextRef g,float r,float v,float b,float a){g->s.stroke=color32(r,v,b,a);}
inline void CGContextSetGrayFillColor(CGContextRef g,float r,float a){CGContextSetRGBFillColor(g,r,r,r,a);}
inline void CGContextSetLineWidth(CGContextRef g,float w){g->s.lw=w;}
inline void CGContextSetLineJoin(CGContextRef,int){}inline void CGContextSetLineCap(CGContextRef,int){}
inline void CGContextSetBlendMode(CGContextRef g,int){g->s.clear=true;g->g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);}
inline Gdiplus::RectF wr(CGRect r){return {(float)r.origin.x,(float)r.origin.y,(float)r.size.width,(float)r.size.height};}
inline void CGContextClipToRect(CGContextRef g,CGRect r){g->g.SetClip(wr(r),Gdiplus::CombineModeIntersect);}
inline void CGContextFillRect(CGContextRef g,CGRect r){Gdiplus::SolidBrush b(g->s.clear?Gdiplus::Color(0,0,0,0):g->s.fill);g->g.FillRectangle(&b,wr(r));}
inline void CGContextClearRect(CGContextRef g,CGRect r){CGContextSaveGState(g);CGContextSetBlendMode(g,0);CGContextFillRect(g,r);CGContextRestoreGState(g);}
inline void CGContextFillEllipseInRect(CGContextRef g,CGRect r){Gdiplus::SolidBrush b(g->s.fill);g->g.FillEllipse(&b,wr(r));}
inline void CGContextStrokeRect(CGContextRef g,CGRect r){Gdiplus::Pen p(g->s.stroke,g->s.lw);g->g.DrawRectangle(&p,wr(r));}
inline void CGContextStrokeEllipseInRect(CGContextRef g,CGRect r){Gdiplus::Pen p(g->s.stroke,g->s.lw);g->g.DrawEllipse(&p,wr(r));}
inline void CGContextMoveToPoint(CGContextRef g,float x,float y){g->path.StartFigure();g->last={x,y};}
inline void CGContextAddLineToPoint(CGContextRef g,float x,float y){Gdiplus::PointF z{x,y};g->path.AddLine(g->last,z);g->last=z;}
inline void CGContextAddQuadCurveToPoint(CGContextRef g,float x,float y,float a,float b){auto v=g->last;g->path.AddBezier(v.X,v.Y,(v.X+2*x)/3,(v.Y+2*y)/3,(a+2*x)/3,(b+2*y)/3,a,b);g->last={a,b};}
inline void CGContextClosePath(CGContextRef g){g->path.CloseFigure();}
inline void CGContextStrokePath(CGContextRef g){Gdiplus::Pen p(g->s.stroke,g->s.lw);p.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);g->g.DrawPath(&p,&g->path);g->path.Reset();}
inline void CGContextFillPath(CGContextRef g){Gdiplus::SolidBrush b(g->s.fill);g->g.FillPath(&b,&g->path);g->path.Reset();}
inline void CGContextSetTextMatrix(CGContextRef,int){} inline void CGContextSetTextDrawingMode(CGContextRef g,int m){g->s.textStroke=m==kCGTextFillStroke;}
inline void CGContextSetTextPosition(CGContextRef g,float x,float y){g->s.tx=x;g->s.ty=y;}
using UniChar=wchar_t;using CGGlyph=wchar_t;
struct CFBase{virtual ~CFBase()=default;};struct CString:CFBase{std::wstring s;};using CFStringRef=CString*;
inline CFStringRef CFStringCreateWithCString(void*,const char*s,int){int n=MultiByteToWideChar(CP_UTF8,0,s,-1,nullptr,0);auto o=new CString;o->s.resize(n);MultiByteToWideChar(CP_UTF8,0,s,-1,o->s.data(),n);if(n)o->s.pop_back();return o;}
inline void CFRelease(CFBase*p){delete p;}
struct WFont:CFBase{std::wstring name;float sz,ascent,cap;int style;HFONT hf=nullptr;HDC dc=nullptr;HGDIOBJ old=nullptr;~WFont(){if(dc){SelectObject(dc,old);DeleteDC(dc);}DeleteObject(hf);}};
using CTFontRef=WFont*;
inline CTFontRef CTFontCreateWithName(CFStringRef n,float z,void*){auto f=new WFont;auto has=[&](const wchar_t*t){return n->s.find(t)!=std::wstring::npos;};
f->name=has(L"Impact")?L"Impact":has(L"Menlo")||has(L"Courier")||has(L"Mono")?L"Consolas":has(L"Times")||has(L"Georgia")?L"Georgia":has(L"Marker")?L"Comic Sans MS":L"Arial";
f->style=(has(L"Bold")||has(L"Heavy")||has(L"Black")||has(L"Marker"))?1:0;f->sz=z;
Gdiplus::FontFamily ff(f->name.c_str());int em=ff.GetEmHeight(f->style);f->ascent=em?z*ff.GetCellAscent(f->style)/em:.9f*z;f->cap=.72f*z;
f->dc=CreateCompatibleDC(0);f->hf=CreateFontW(-(int)std::round(z),0,0,0,f->style?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,f->name.c_str());f->old=SelectObject(f->dc,f->hf);return f;}
inline double CTFontGetCapHeight(CTFontRef f){return f->cap;}
inline void CTFontGetGlyphsForCharacters(CTFontRef,const UniChar*u,CGGlyph*g,int n){std::copy(u,u+n,g);}
inline void wpath(Gdiplus::GraphicsPath&p,CTFontRef f,const wchar_t*s,int n){Gdiplus::FontFamily ff(f->name.c_str());Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());fmt.SetFormatFlags(fmt.GetFormatFlags()|Gdiplus::StringFormatFlagsNoClip|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);p.AddString(s,n,&ff,f->style,f->sz,Gdiplus::PointF(0,-f->ascent),&fmt);Gdiplus::Matrix m(1,0,0,-1,0,0);p.Transform(&m);}
inline void CTFontGetBoundingRectsForGlyphs(CTFontRef f,int,const CGGlyph*c,CGRect*r,int){Gdiplus::GraphicsPath p;wpath(p,f,c,1);Gdiplus::RectF b{};p.GetBounds(&b);*r=CGRectMake(b.X,b.Y,b.Width,b.Height);}
inline double wadv(CTFontRef f,const wchar_t*c,int n){SIZE s{};GetTextExtentPoint32W(f->dc,c,n,&s);return s.cx;}
inline void CTFontGetAdvancesForGlyphs(CTFontRef f,int,const CGGlyph*c,CGSize*s,int){*s={wadv(f,c,1),0};}
inline void wprint(CGContextRef g,CTFontRef f,const wchar_t*s,int n,float x,float y){Gdiplus::GraphicsPath p;wpath(p,f,s,n);Gdiplus::Matrix m(1,0,0,1,x,y);p.Transform(&m);if(g->s.textStroke){Gdiplus::Pen pen(g->s.stroke,g->s.lw);pen.SetLineJoin(Gdiplus::LineJoinRound);g->g.DrawPath(&pen,&p);}Gdiplus::SolidBrush b(g->s.fill);g->g.FillPath(&b,&p);}
inline void CTFontDrawGlyphs(CTFontRef f,const CGGlyph*c,const CGPoint*p,int n,CGContextRef g){for(int i=0;i<n;++i)wprint(g,f,c+i,1,p[i].x,p[i].y);}
struct WDict:CFBase{CTFontRef f;};using CFDictionaryRef=WDict*;struct WLine:CFBase{CTFontRef f;std::wstring s;};using CTLineRef=WLine*;using CFAttributedStringRef=WLine*;
static const void* kCTFontAttributeName=nullptr,*kCTForegroundColorFromContextAttributeName=nullptr,*kCFBooleanTrue=nullptr;static int kCFTypeDictionaryKeyCallBacks,kCFTypeDictionaryValueCallBacks;
inline CFDictionaryRef CFDictionaryCreate(void*,const void**,const void**v,int,int*,int*){auto d=new WDict;d->f=(CTFontRef)v[0];return d;}
inline CFAttributedStringRef CFAttributedStringCreate(void*,CFStringRef s,CFDictionaryRef d){auto a=new WLine;a->s=s->s;a->f=d->f;return a;}
inline CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a){return new WLine(*a);}
inline double CTLineGetTypographicBounds(CTLineRef l,void*,void*,void*){return wadv(l->f,l->s.data(),(int)l->s.size());}
inline void CTLineDraw(CTLineRef l,CGContextRef g){wprint(g,l->f,l->s.data(),(int)l->s.size(),g->s.tx,g->s.ty);}
