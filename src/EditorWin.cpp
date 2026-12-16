#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include "Plugin.h"
#include <memory>
#include <string>
#include <vector>
#include <cmath>
namespace bass {
namespace {
constexpr int W=1240,H=800;
constexpr COLORREF bg=RGB(16,19,22), panel=RGB(28,32,36), edge=RGB(58,64,68), txt=RGB(244,241,232), dim=RGB(169,176,177), accent=RGB(224,176,104), black=RGB(12,14,17), selected=RGB(53,44,32);
const char* tabs[]={"Models","Performance","Strings","Pickups","Effects","MIDI","Grooves"};
const char* familyHint[]={"Rounded classic","Bright & defined","Focused attack","Warm studio tone","Extended range","Wide six-string","Compact decay","Resonant warmth","Smooth sustain","Bright fretless","Dark acoustic tone","Open acoustic tone"};
Gdiplus::Color color(COLORREF c,int alpha=255){return Gdiplus::Color(BYTE(alpha),GetRValue(c),GetGValue(c),GetBValue(c));}
struct Raster {
 IStream* stream=nullptr;
 std::unique_ptr<Gdiplus::Bitmap> image;
 bool load(HMODULE module,int id){
  HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
  if(!resource)return false;
  DWORD size=SizeofResource(module,resource);HGLOBAL res=LoadResource(module,resource);
  const void* bytes=LockResource(res);if(!bytes||!size)return false;
  HGLOBAL copy=GlobalAlloc(GMEM_MOVEABLE,size);if(!copy)return false;
  void* dest=GlobalLock(copy);if(!dest){GlobalFree(copy);return false;}
  std::memcpy(dest,bytes,size);GlobalUnlock(copy);
  if(FAILED(CreateStreamOnHGlobal(copy,TRUE,&stream))){GlobalFree(copy);return false;}
  image.reset(Gdiplus::Bitmap::FromStream(stream));return image&&image->GetLastStatus()==Gdiplus::Ok;
 }
 void reset(){image.reset();if(stream){stream->Release();stream=nullptr;}}
 ~Raster(){reset();}
};
struct Editor {
 Plugin& plugin; HWND hwnd{}; int page=0,drag=-1,oldX=0,oldY=0,preview=-1;float dragStart=0,dragScale=1;bool geometryDrag=false;
 HFONT title{},font{},fontSmall{},fontMicro{},fontLarge{};HDC dc{};ULONG_PTR gdiToken=0;Raster images[5];bool assetsOK=false;
 explicit Editor(Plugin& p,HMODULE module):plugin(p){
  title=makeFont(24,FW_SEMIBOLD);font=makeFont(17,FW_MEDIUM);fontSmall=makeFont(14,FW_NORMAL);fontMicro=makeFont(12,FW_MEDIUM);fontLarge=makeFont(29,FW_SEMIBOLD);
  Gdiplus::GdiplusStartupInput input;
  if(Gdiplus::GdiplusStartup(&gdiToken,&input,nullptr)==Gdiplus::Ok){
   assetsOK=true;for(int i=0;i<5;++i)assetsOK=images[i].load(module,101+i)&&assetsOK;
  }
 }
 static HFONT makeFont(int size,int weight){return CreateFontA(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");}
 ~Editor(){for(auto& im:images)im.reset();if(gdiToken)Gdiplus::GdiplusShutdown(gdiToken);DeleteObject(title);DeleteObject(font);DeleteObject(fontSmall);DeleteObject(fontMicro);DeleteObject(fontLarge);}
 struct Hit {RECT rect;int id;};std::vector<Hit> hits;
 void hit(int x,int y,int w,int h,int id){hits.push_back({{x,y,x+w,y+h},id});}
 void rect(int x,int y,int w,int h,COLORREF c){RECT r{x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
 void box(int x,int y,int w,int h,COLORREF c,COLORREF border,int rad=8){
  HBRUSH b=CreateSolidBrush(c);HPEN p=CreatePen(PS_SOLID,1,border);auto ob=SelectObject(dc,b),op=SelectObject(dc,p);
  RoundRect(dc,x,y,x+w,y+h,rad,rad);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);
 }
 void line(int x,int y,int x2,int y2,COLORREF c,int width=1){
  HPEN p=CreatePen(PS_SOLID,width,c);auto old=SelectObject(dc,p);MoveToEx(dc,x,y,nullptr);LineTo(dc,x2,y2);SelectObject(dc,old);DeleteObject(p);
 }
 void text(int x,int y,int w,int h,const char* value,COLORREF c=txt,HFONT f=nullptr,UINT flags=DT_LEFT){
  RECT r{x,y,x+w,y+h};auto old=SelectObject(dc,f?f:font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
  DrawTextA(dc,value,-1,&r,flags|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,old);
 }
 void gradient(int x,int y,int w,int h,COLORREF a,COLORREF b){
  Gdiplus::Graphics g(dc);Gdiplus::LinearGradientBrush brush(Gdiplus::Point(x,y),Gdiplus::Point(x,y+h),color(a),color(b));g.FillRectangle(&brush,x,y,w,h);
 }
 float get(int p){return plugin.engine.params.get(p);}
 void set(int p,float x){plugin.uiSet(p,x);InvalidateRect(hwnd,nullptr,FALSE);}
 int floorNote(){int n=choice(Strings,get(Strings))>=1?23:28;return n+(choice(Tuning,get(Tuning))-1)*2;}
 int assetIndex(){
  int m=choice(Model,get(Model)),strings=choice(Strings,get(Strings));
  if(strings==2)return 2;if(strings==1)return 1;
  if(m>=10)return 4;if(get(Fretless)>=.5f||m>=8)return 3;
  return 0;
 }
 void knob(int x,int y,int d,float v,bool smallKnob=false){
  Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  float f=float(d),cx=x+f/2,cy=y+f/2;
  Gdiplus::SolidBrush shadow(color(RGB(8,10,12)));g.FillEllipse(&shadow,float(x+1),float(y+3),f,f);
  Gdiplus::Pen track(color(RGB(83,88,92)),3.f);g.DrawArc(&track,float(x),float(y),f,f,135.f,270.f);
  Gdiplus::Pen ring(color(accent),3.5f);if(v>.001f)g.DrawArc(&ring,float(x),float(y),f,f,135.f,270.f*v);
  const float pad=smallKnob?6.f:8.f;
  Gdiplus::RectF face(float(x)+pad,float(y)+pad,f-pad*2,f-pad*2);
  Gdiplus::LinearGradientBrush metal(Gdiplus::PointF(cx,face.Y),Gdiplus::PointF(cx,face.Y+face.Height),color(RGB(121,126,127)),color(RGB(34,38,40)));
  g.FillEllipse(&metal,face);Gdiplus::Pen rim(color(RGB(157,160,156)),1.f);g.DrawEllipse(&rim,face);
  Gdiplus::RectF inner(face.X+3,face.Y+3,face.Width-6,face.Height-6);
  Gdiplus::LinearGradientBrush center(Gdiplus::PointF(cx,inner.Y),Gdiplus::PointF(cx,inner.Y+inner.Height),color(RGB(64,69,71)),color(RGB(20,24,26)));
  g.FillEllipse(&center,inner);Gdiplus::Pen innerRim(color(RGB(11,13,15)),1.f);g.DrawEllipse(&innerRim,inner);
  float a=(135.f+270.f*v)*pi/180.f;Gdiplus::Pen mark(color(txt),2.f);mark.SetStartCap(Gdiplus::LineCapRound);mark.SetEndCap(Gdiplus::LineCapRound);
  float r1=f*.12f,r2=f*.29f;g.DrawLine(&mark,cx+std::cos(a)*r1,cy+std::sin(a)*r1,cx+std::cos(a)*r2,cy+std::sin(a)*r2);
 }
 void ctl(int p,int x,int y,int w,int h){
  const auto& s=specs[p];char b[64]{};display(p,get(p),b,sizeof(b));std::string value=b;if(*s.unit){value+=" ";value+=s.unit;}
  box(x,y,w,h,RGB(29,34,38),RGB(51,58,62),9);
  if(s.steps>1){
   text(x+15,y+7,w-30,23,s.name,dim,fontSmall);box(x+14,y+32,w-28,h-40,black,edge,5);
   text(x+24,y+33,w-64,h-42,value.c_str(),get(p)>.5f&&s.steps==2?accent:txt,font);
   text(x+w-39,y+33,18,h-42,s.steps==2?(get(p)>.5f?"I":"O"):"v",accent,fontSmall,DT_CENTER);hit(x,y,w,h,p);
  }else{
   int d=58;knob(x+12,y+(h-d)/2,d,get(p));text(x+82,y+8,w-90,24,s.name,dim,fontSmall);
   text(x+82,y+32,w-90,30,value.c_str(),txt,title);hit(x,y,w,h,p);
  }
 }
 void callout(int x,int y,const char* label,int p,float scale,COLORREF c){
  line(x,y+15,x,y+69,c,2);box(x-44,y-5,88,23,black,c,5);text(x-44,y-5,88,23,label,c,fontMicro,DT_CENTER);
  hit(x-44,y-6,88,30,200+p);hit(x-9,y+17,18,52,200+p);dragScale=scale;
 }
 void hero(){
  box(18,106,1204,371,RGB(26,29,32),edge,12);
  gradient(20,108,1200,367,RGB(47,49,49),RGB(17,19,21));
  text(42,117,550,33,models[choice(Model,get(Model))].name,txt,fontLarge);
  char meta[128];std::snprintf(meta,sizeof(meta),"%d strings  /  %s  /  %s",4+choice(Strings,get(Strings)),technique[choice(Style,get(Style))],winding[choice(Winding,get(Winding))]);
  text(650,119,547,27,meta,dim,fontSmall,DT_RIGHT);
  int idx=assetIndex();
  auto* im=images[idx].image.get();
  float aw=float(im->GetWidth()),ah=float(im->GetHeight()),scale=std::min(1135.f/aw,320.f/ah);
  float w=aw*scale,h=ah*scale,x=(W-w)/2.f,y=147.f+(320.f-h)/2.f;
  {Gdiplus::Graphics g(dc);g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
   g.DrawImage(im,Gdiplus::RectF(x,y,w,h),0.f,0.f,aw,ah,Gdiplus::UnitPixel);}
  // Draggable virtual positions are overlays only on their corresponding editing pages.
  // The photographed physical hardware stays intact; markers indicate DSP positions.
  float start=x+w*.095f,end=x+w*.47f,span=end-start;
  int stringY=int(y+h*.5f);
  if(page==1){int pl=int(start+span*get(Position));callout(pl,stringY-91,"PLUCK",Position,span,accent);}
  if(page==3){
   int nx=int(start+span*get(NeckPos)),bx=int(start+span*get(BridgePos));
   callout(nx,stringY-91,"NECK",NeckPos,span,accent);
   callout(bx,stringY+23,"BRIDGE",BridgePos,span,RGB(152,197,202));
  }
  int note=plugin.engine.lastNote.load();if(note>=floorNote()){
   int fret=std::clamp(note-floorNote(),0,24);
   int fx=int(x+w*.81f-(w*.55f)*(1-std::pow(2.f,-fret/12.f)));
   Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);Gdiplus::SolidBrush glow(color(accent,185));g.FillEllipse(&glow,fx-5,stringY-5,10,10);
  }
 }
 void modelDeck(){
  const int chosen=choice(Model,get(Model));
  for(int i=0;i<12;++i){
   int x=29+(i%6)*198,y=519+(i/6)*77;bool on=i==chosen;
   box(x,y,190,69,on?selected:panel,on?accent:edge,7);
   if(on)rect(x+3,y+7,3,55,accent);
   text(x+15,y+7,165,26,models[i].name,on?accent:txt,font);
   text(x+15,y+35,165,22,familyHint[i],dim,fontSmall);hit(x,y,190,69,500+i);
  }
 }
 void controls(){
  static constexpr int params[7][12]={{-1},{Style,Position,Force,Muting,Noise,Humanize,Mono,Glide,-1},{Strings,Tuning,Gauge,Age,Winding,Fretless,Action,Detune,-1},
   {NeckType,BridgeType,NeckPos,BridgePos,Blend,Active,Tone,-1},{Compressor,Drive,Octave,Chorus,Amp,Cab,BassEQ,MidEQ,TrebleEQ,-1},
   {BendRange,Vibrato,Mono,Glide,Humanize,-1},{Pattern,Tempo,PatternPlay,-1}};
  if(page==0){modelDeck();return;}
  int count=0;while(count<12&&params[page][count]>=0)++count;
  int columns=count>5?5:count;int w=(1184-(columns-1)*10)/columns;
  for(int i=0;i<count;++i)ctl(params[page][i],29+(i%columns)*(w+10),518+(i/columns)*77,w,69);
  if(page==5)text(34,607,1169,36,"CC1  Vibrato     |     CC64  Sustain     |     CC7 / CC11  Expression     |     Pitch bend",dim,fontSmall);
  if(page==6)text(34,607,1169,36,"Internal groove audition - plays at the selected tempo while the DAW processes audio.",dim,fontSmall);
 }
 void keyboard(){
  const int min=floorNote(),note=plugin.engine.lastNote.load();
  box(18,683,1204,108,RGB(24,27,29),edge,9);
  text(30,688,130,22,"MIDI KEYBOARD",dim,fontMicro);
  char noteLabel[80];std::snprintf(noteLabel,sizeof(noteLabel),"Range MIDI %d-96  /  Click keys to audition",min);text(720,688,481,22,noteLabel,dim,fontMicro,DT_RIGHT);
  const int base=29,ww=40,y=714;int white=0;
  static constexpr bool isBlack[12]={false,true,false,true,false,false,true,false,true,false,true,false};
  for(int n=24;n<=72;++n)if(!isBlack[n%12]){
   int x=base+white++*ww;bool on=note==n;COLORREF c=on?accent:(n<min?RGB(118,121,119):RGB(232,230,213));
   box(x,y,ww-2,65,c,RGB(90,91,86),4);
   if(n>=min){line(x+3,y+2,x+ww-5,y+2,RGB(252,248,233));hit(x,y,ww-2,65,300+n);}
   if(n%12==0){char lbl[8];std::snprintf(lbl,sizeof(lbl),"C%d",n/12-1);text(x,y+43,ww-2,20,lbl,black,fontMicro,DT_CENTER);}
  }
  white=0;for(int n=24;n<=72;++n){if(!isBlack[n%12]){++white;continue;}int x=base+white*ww-13;box(x,y,26,43,note==n?accent:RGB(17,21,24),RGB(8,9,10),4);line(x+3,y+2,x+22,y+2,RGB(74,77,76));if(n>=min)hit(x,y,26,43,300+n);}
 }
 void paint(HDC target){
  HDC memory=CreateCompatibleDC(target);HBITMAP bmp=CreateCompatibleBitmap(target,W,H);auto old=SelectObject(memory,bmp);dc=memory;hits.clear();
  rect(0,0,W,H,bg);gradient(0,0,W,57,RGB(37,40,43),black);line(0,56,W,56,edge);
  text(20,7,140,42,"BASS",txt,fontLarge);text(102,11,145,34,"INSTRUMENT",dim,fontMicro);
  char model[64]{};display(Model,get(Model),model,sizeof(model));
  text(250,4,88,18,"MODEL",dim,fontMicro);box(250,22,236,29,black,edge,5);text(262,23,198,27,model,txt,font);text(461,23,18,27,"v",accent,fontSmall,DT_CENTER);hit(250,22,236,29,Model);
  text(507,4,88,18,"PRESET",dim,fontMicro);box(507,22,245,29,black,edge,5);text(519,23,204,27,plugin.preset,txt,font);text(727,23,18,27,"v",accent,fontSmall,DT_CENTER);hit(507,22,245,29,100);
  text(778,4,170,19,"OUTPUT LEVEL",dim,fontMicro);
  float peak=std::clamp(plugin.engine.peak.load()*2,0.f,1.f);
  for(int i=0;i<24;++i)rect(779+i*8,29,6,12,i<peak*24?(i<19?accent:RGB(226,99,69)):RGB(58,62,64));
  text(999,6,91,34,"MASTER",dim,fontSmall);knob(1082,7,43,get(Volume),true);char volume[24];display(Volume,get(Volume),volume,sizeof(volume));std::string vol=std::string(volume)+" dB";text(1132,7,98,42,vol.c_str(),txt,font,DT_CENTER);hit(1080,4,150,48,Volume);
  for(int i=0;i<7;++i){int x=18+i*173;bool on=page==i;box(x,65,166,32,on?selected:panel,on?accent:edge,5);
   text(x,65,166,32,tabs[i],on?accent:txt,font,DT_CENTER);if(on)rect(x+4,94,158,2,accent);hit(x,65,166,32,400+i);}
  hero();
  box(18,486,1204,188,RGB(22,26,29),edge,9);
  text(31,489,600,25,page==0?"INSTRUMENT FAMILY":tabs[page],txt,font);
  if(page==0){text(827,490,380,24,"Choose your modeled bass",dim,fontSmall,DT_RIGHT);}
  else{text(775,490,432,24,"Drag rotary controls to adjust  /  Click to select",dim,fontSmall,DT_RIGHT);}
  controls();keyboard();
  BitBlt(target,0,0,W,H,memory,0,0,SRCCOPY);SelectObject(memory,old);DeleteObject(bmp);DeleteDC(memory);dc=nullptr;
 }
 void chooseMenu(int id,int x,int y){
  HMENU menu=CreatePopupMenu();if(!menu)return;int steps=specs[id].steps;
  for(int i=0;i<steps;++i){char name[64];display(id,float(i)/(steps-1),name,sizeof(name));AppendMenuA(menu,MF_STRING|(choice(Param(id),get(id))==i?MF_CHECKED:0),UINT_PTR(i+1),name);}
  POINT pt{x,y};ClientToScreen(hwnd,&pt);int cmd=int(TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr));DestroyMenu(menu);if(cmd){if(id==Model)selectModel(cmd-1);else set(id,float(cmd-1)/(steps-1));}
 }
 void presetMenu(int x,int y){
  static const char* names[]={"Studio Bass","Warm Vintage","Bright Pick","Funk Slap","Deep Fretless","Clean DI"};
  HMENU m=CreatePopupMenu();for(int i=0;i<6;++i)AppendMenuA(m,MF_STRING,i+1,names[i]);POINT pt{x,y};ClientToScreen(hwnd,&pt);
  int cmd=int(TrackPopupMenu(m,TPM_RETURNCMD,pt.x,pt.y,0,hwnd,nullptr));DestroyMenu(m);if(!cmd)return;
  for(int i=0;i<Count;++i)set(i,specs[i].initial);
  if(cmd==2){set(Model,0);set(Tone,.38f);set(Amp,1);set(BridgeType,0);}
  if(cmd==3){set(Model,1.f/11);set(Style,.5f);set(Force,.78f);set(Tone,1);}
  if(cmd==4){selectModel(4);set(Style,1);set(Force,.85f);set(Compressor,.55f);}
  if(cmd==5){selectModel(8);set(Tone,.54f);set(Glide,.45f);}
  if(cmd==6){set(Amp,0);set(Cab,0);set(Drive,0);set(Compressor,0);}
  std::snprintf(plugin.preset,sizeof(plugin.preset),"%s",names[cmd-1]);InvalidateRect(hwnd,nullptr,FALSE);
 }
 void selectModel(int i){set(Model,float(i)/11);set(Strings,i==4?.5f:i==5?1.f:0.f);set(Fretless,i>=8?1.f:0.f);}
 void down(int x,int y){
  SetFocus(hwnd);POINT pt{x,y};
  for(auto it=hits.rbegin();it!=hits.rend();++it){if(!PtInRect(&it->rect,pt))continue;int id=it->id;
   if(id>=500){selectModel(id-500);return;}
   if(id>=400){page=id-400;InvalidateRect(hwnd,nullptr,FALSE);return;}
   if(id>=300){preview=id-300;plugin.engine.audition.store(preview+1);SetCapture(hwnd);return;}
   if(id>=200){drag=id-200;geometryDrag=true;oldX=x;dragStart=get(drag);SetCapture(hwnd);return;}
   if(id==100){presetMenu(x,y);return;}
   if(id>=0&&id<Count){if(specs[id].steps>1){if(specs[id].steps==2)set(id,1-get(id));else chooseMenu(id,x,y);}
    else{drag=id;geometryDrag=false;oldX=x;oldY=y;dragStart=get(id);SetCapture(hwnd);}return;}
  }
 }
 void move(int x,int y){if(drag>=0)set(drag,dragStart+(geometryDrag?(x-oldX)/std::max(1.f,dragScale):((x-oldX)+(oldY-y))/170.f));}
 void up(){if(preview>=0){plugin.engine.audition.store(-1);preview=-1;}drag=-1;if(GetCapture()==hwnd)ReleaseCapture();}
};
LRESULT CALLBACK wndProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto* ed=reinterpret_cast<Editor*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 if(msg==WM_NCCREATE){ed=static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);ed->hwnd=w;SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(ed));}
 if(!ed)return DefWindowProcW(w,msg,wp,lp);
 switch(msg){
 case WM_PAINT:{PAINTSTRUCT ps;HDC h=BeginPaint(w,&ps);ed->paint(h);EndPaint(w,&ps);return 0;}
 case WM_PRINTCLIENT:if(wp)ed->paint(reinterpret_cast<HDC>(wp));return 0;
 case WM_ERASEBKGND:return 1;
 case WM_LBUTTONDOWN:ed->down(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;
 case WM_MOUSEMOVE:if(wp&MK_LBUTTON)ed->move(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;
 case WM_LBUTTONUP:ed->up();return 0;
 case WM_CAPTURECHANGED:ed->up();return 0;
 case WM_TIMER:InvalidateRect(w,nullptr,FALSE);return 0;
 case WM_DESTROY:KillTimer(w,1);ed->plugin.engine.audition.store(-1);ed->hwnd=nullptr;return 0;
 }return DefWindowProcW(w,msg,wp,lp);
}
}
bool openEditor(Plugin& p,void* parent){
 if(!parent)return false;closeEditor(p);HINSTANCE module=nullptr;
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&wndProc),&module);
 WNDCLASSW wc{};wc.hInstance=module;wc.lpfnWndProc=wndProc;wc.lpszClassName=L"IndependentBassEditorV2";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
 auto* ed=new Editor(p,module);if(!ed->assetsOK){delete ed;return false;}
 HWND w=CreateWindowExW(0,wc.lpszClassName,L"Bass",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,0,0,W,H,static_cast<HWND>(parent),nullptr,module,ed);
 if(!w){delete ed;return false;}p.editor=ed;SetTimer(w,1,40,nullptr);return true;
}
void closeEditor(Plugin& p){auto* ed=static_cast<Editor*>(p.editor);if(!ed)return;if(ed->hwnd)DestroyWindow(ed->hwnd);delete ed;p.editor=nullptr;}
void idleEditor(Plugin& p){auto* ed=static_cast<Editor*>(p.editor);if(ed&&ed->hwnd)InvalidateRect(ed->hwnd,nullptr,FALSE);}
}
#endif
