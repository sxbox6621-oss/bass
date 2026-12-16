#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "Plugin.h"
#include <string>
#include <vector>
#include <cmath>
namespace bass {
namespace {
constexpr int W=1080,H=660;
constexpr COLORREF bg=RGB(18,24,28), panel=RGB(28,35,40), edge=RGB(53,67,72), txt=RGB(231,236,232), dim=RGB(151,170,169), accent=RGB(118,205,184), warm=RGB(218,172,112), black=RGB(10,14,16);
struct Editor {
 Plugin& plugin; HWND hwnd{}; int page=0,drag=-1,oldX=0,oldY=0,preview=-1;float dragStart=0;bool geometryDrag=false;
 HFONT title{},font{},small{};HDC dc{};
 explicit Editor(Plugin& p):plugin(p){
  title=CreateFontA(-24,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");
  font=CreateFontA(-16,0,0,0,FW_MEDIUM,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");
  small=CreateFontA(-13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");
 }
 ~Editor(){DeleteObject(title);DeleteObject(font);DeleteObject(small);}
 struct Hit {RECT rect;int id;};std::vector<Hit> hits;
 void hit(int x,int y,int w,int h,int id){hits.push_back({{x,y,x+w,y+h},id});}
 void rect(int x,int y,int w,int h,COLORREF c) {
  RECT r{x,y,x+w,y+h};HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);
 }
 void box(int x,int y,int w,int h,COLORREF c,COLORREF border,int rad=8) {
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
 void ellipse(int x,int y,int w,int h,COLORREF c,COLORREF border){
  HBRUSH b=CreateSolidBrush(c);HPEN p=CreatePen(PS_SOLID,1,border);auto ob=SelectObject(dc,b),op=SelectObject(dc,p);
  Ellipse(dc,x,y,x+w,y+h);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);
 }
 float get(int p){return plugin.engine.params.get(p);}
 void set(int p,float x){plugin.uiSet(p,x);InvalidateRect(hwnd,nullptr,FALSE);}
 void ctl(int p,int x,int y,int w) {
  auto& s=specs[p];char v[64]{};display(p,get(p),v,sizeof(v));
  std::string label=s.name;std::string val=v;if(*s.unit){val+=" ";val+=s.unit;}
  if(s.steps>1){
   text(x,y,w,19,label.c_str(),dim,small);box(x,y+21,w,28,black,edge,6);
   text(x+9,y+21,w-27,28,val.c_str(),txt,small);text(x+w-23,y+21,18,28,">",accent,font,DT_CENTER);
   hit(x,y+21,w,28,p);
  }else{
   text(x,y,w*6/10,19,label.c_str(),dim,small);text(x+w*6/10,y,w*4/10,19,val.c_str(),accent,small,DT_RIGHT);
   rect(x,y+33,w,4,edge);rect(x,y+33,int(w*get(p)),4,accent);
   ellipse(x+int(w*get(p))-5,y+29,11,12,txt,accent);hit(x-5,y+21,w+10,28,p);
  }
 }
 void body(int x,int y){
  const int model=choice(Model,get(Model));int strings=4+choice(Strings,get(Strings));
  COLORREF colors[]={RGB(128,80,48),RGB(68,104,115),RGB(176,133,76),RGB(119,64,61),RGB(61,81,81),RGB(81,55,99)};
  COLORREF wood=colors[model%6];
  // Original technical illustration: horizontal bass, with modeled controls placed on the string path.
  POINT contour[]={{x+10,y+65},{x+30,y+30},{x+66,y+20},{x+106,y+28},{x+140,y+56},{x+162,y+58},{x+188,y+24},{x+205,y+30},{x+199,y+70},{x+173,y+89},{x+177,y+125},{x+206,y+143},{x+207,y+174},{x+177,y+182},{x+149,y+152},{x+124,y+171},{x+75,y+190},{x+30,y+180},{x+10,y+150},{x,y+115}};
  HBRUSH b=CreateSolidBrush(wood);HPEN p=CreatePen(PS_SOLID,3,RGB(204,163,111));auto ob=SelectObject(dc,b),op=SelectObject(dc,p);
  Polygon(dc,contour,int(sizeof(contour)/sizeof(contour[0])));SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);
  // Neck, fretboard, headstock and strings.
  box(x+168,y+79,368,53,RGB(71,56,45),RGB(138,113,82),4);
  box(x+532,y+70,66,69,wood,warm,12);
  for(int fret=1;fret<=20;++fret){int fx=x+530-int(355*(1-std::pow(2.f,-fret/12.f)));if(fx>x+171)line(fx,y+80,fx,y+131,RGB(174,161,134),1);}
  for(int j=0;j<strings;++j){int yy=y+88+j*34/(strings-1);ellipse(x+565+(j%2)*8,yy-4,9,9,dim,black);line(x+43,yy,x+575,yy,RGB(217-j*8,213-j*7,192-j*6),j<2?2:1);}
  box(x+30,y+78,22,55,RGB(145,144,131),black,4);
  int nx=x+58+int(get(NeckPos)*130),bx=x+58+int(get(BridgePos)*130);
  if(choice(NeckType,get(NeckType)))box(nx,y+75,15,62,black,accent,3);
  if(choice(BridgeType,get(BridgeType)))box(bx,y+75,15,62,black,warm,3);
  for(int j=0;j<strings;++j){int yy=y+88+j*34/(strings-1);line(x+43,yy,x+575,yy,RGB(200,199,186),1);}
  int pl=x+51+int(get(Position)*150);line(pl,y+54,pl,y+149,accent,2);ellipse(pl-4,y+51,9,9,accent,accent);
  ellipse(x+64,y+150,16,16,black,dim);ellipse(x+86,y+150,16,16,black,dim);ellipse(x+108,y+143,16,16,black,dim);
  text(x,y+204,600,20,"Pluck marker and pickups are draggable",dim,small);
  hit(pl-8,y+48,16,25,Position+200);hit(nx-3,y+75,21,62,NeckPos+200);hit(bx-3,y+75,21,62,BridgePos+200);
  int note=plugin.engine.lastNote.load();if(note>=0){int fx=x+530-int(355*(1-std::pow(2.f,-std::clamp(note-28,0,20)/12.f)));ellipse(fx-5,y+99,11,11,warm,black);}
 }
 void keyboard() {
  text(21,533,130,22,"AUDITION",dim,small);
  text(158,533,500,22,"Click keys to play  |  MIDI input follows the host",dim,small);
  const int base=29,ww=31;int white=0;
  static constexpr bool isBlack[12]={false,true,false,true,false,false,true,false,true,false,true,false};
  for(int n=24;n<=72;++n)if(!isBlack[n%12]){
   int x=base+white++*ww;if(x+ww>1046)break;bool on=plugin.engine.lastNote.load()==n;
   box(x,562,ww-2,78,on?accent:RGB(215,220,211),RGB(105,121,119),3);
   if(n%12==0){char label[8];std::snprintf(label,sizeof(label),"C%d",n/12-1);text(x,611,ww-2,22,label,black,small,DT_CENTER);}
   hit(x,562,ww-2,78,300+n);
  }
  white=0;for(int n=24;n<=72;++n){if(!isBlack[n%12]){++white;continue;}int x=base+white*ww-10;if(x+20>1046)break;
   box(x,562,20,47,plugin.engine.lastNote.load()==n?warm:black,edge,3);hit(x,562,20,47,300+n);}
 }
 void paint(HDC target){
  HDC memory=CreateCompatibleDC(target);HBITMAP bmp=CreateCompatibleBitmap(target,W,H);auto old=SelectObject(memory,bmp);dc=memory;hits.clear();
  rect(0,0,W,H,bg);rect(0,0,W,60,black);
  text(20,9,150,44,"BASS",txt,title);text(96,9,140,44,"INSTRUMENT",dim,small);
  char model[64];display(Model,get(Model),model,sizeof(model));box(265,13,320,34,panel,edge);text(278,13,273,34,model,txt,font);text(551,13,23,34,">",accent,font,DT_CENTER);hit(265,13,320,34,Model);
  box(605,13,145,34,panel,edge);text(617,13,121,34,plugin.preset,txt,small,DT_CENTER);hit(605,13,145,34,100);
  text(771,9,110,44,"OUTPUT",dim,small);rect(844,22,103,10,edge);rect(844,22,int(103*std::min(1.f,plugin.engine.peak.load()*2)),10,accent);
  char vol[64];display(Volume,get(Volume),vol,sizeof(vol));box(964,13,94,34,panel,edge);text(964,13,94,34,vol,txt,font,DT_CENTER);hit(964,13,94,34,Volume);
  static const char* tabs[]={"Models","Performance","Strings","Pickups","Effects","MIDI","Grooves"};
  for(int i=0;i<7;++i){int y=80+i*51;box(18,y,151,40,page==i?RGB(46,72,70):panel,page==i?accent:edge,7);text(32,y,130,40,tabs[i],page==i?accent:txt,font);hit(18,y,151,40,400+i);}
  box(186,77,620,438,panel,edge);text(204,88,570,32,model,txt,title);char meta[96];std::snprintf(meta,sizeof(meta),"%d strings  /  %s  /  %s",4+choice(Strings,get(Strings)),technique[choice(Style,get(Style))],winding[choice(Winding,get(Winding))]);text(205,122,570,24,meta,dim,small);
  body(197,178);
  if(page==0){
   text(204,420,560,22,"BASS FAMILY",dim,small);
   for(int i=0;i<12;++i){int x=205+(i%4)*146,y=443+(i/4)*21;bool active=i==choice(Model,get(Model));text(x,y,141,20,models[i].name,active?accent:txt,small);hit(x,y,141,20,500+i);}
  }else {
   text(205,432,570,24,"SIGNAL PATH",dim,small);const char* chain[]={"Strings","Pickups","Tone","Effects","Cabinet"};for(int i=0;i<5;++i){int x=205+i*115;box(x,464,104,28,black,edge);text(x,464,104,28,chain[i],accent,small,DT_CENTER);if(i<4)text(x+104,464,11,28,">",dim,small,DT_CENTER);}
  }
  box(818,77,244,438,panel,edge);text(833,86,217,30,tabs[page],txt,title);
  static constexpr int controls[7][12]={{Model,Strings,Fretless,Volume,-1},{Style,Position,Force,Muting,Noise,Humanize,Mono,Glide,-1},{Strings,Tuning,Gauge,Age,Winding,Fretless,Action,Detune,-1},{NeckType,BridgeType,NeckPos,BridgePos,Blend,Active,Tone,-1},{Compressor,Drive,Octave,Chorus,Amp,Cab,BassEQ,MidEQ,TrebleEQ,-1},{BendRange,Vibrato,Mono,Glide,Humanize,-1},{Pattern,Tempo,PatternPlay,-1}};
  // Compact two-column panel on the largest effects page.
  int n=0;while(n<12&&controls[page][n]>=0)++n;
  for(int i=0;i<n;++i){
   if(page==4)ctl(controls[page][i],833+(i%2)*111,126+(i/2)*70,103);
   else ctl(controls[page][i],833,123+i*48,214);
  }
  if(page==6){text(833,289,212,22,"Internal groove audition",accent,small);text(833,315,212,22,"Uses the selected tempo.",dim,small);}
  if(page==5){text(833,380,214,20,"CC1 vibrato / CC64 sustain",dim,small);text(833,401,214,20,"CC7 / CC11 expression",dim,small);}
  keyboard();BitBlt(target,0,0,W,H,memory,0,0,SRCCOPY);SelectObject(memory,old);DeleteObject(bmp);DeleteDC(memory);dc=nullptr;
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
  if(cmd==4){set(Model,4.f/11);set(Style,1);set(Force,.85f);set(Compressor,.55f);}
  if(cmd==5){set(Model,8.f/11);set(Fretless,1);set(Tone,.54f);set(Glide,.45f);}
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
 void move(int x,int y){if(drag>=0)set(drag,dragStart+(geometryDrag?(x-oldX)/145.f:((x-oldX)+(oldY-y))/170.f));}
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
 }
 return DefWindowProcW(w,msg,wp,lp);
}
}
bool openEditor(Plugin& p,void* parent){
 if(!parent)return false;closeEditor(p);
 HINSTANCE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&wndProc),&module);
 WNDCLASSW wc{};wc.hInstance=module;wc.lpfnWndProc=wndProc;wc.lpszClassName=L"IndependentBassEditorV1";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
 auto* ed=new Editor(p);HWND w=CreateWindowExW(0,wc.lpszClassName,L"Bass",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,0,0,W,H,static_cast<HWND>(parent),nullptr,module,ed);
 if(!w){delete ed;return false;}p.editor=ed;SetTimer(w,1,40,nullptr);return true;
}
void closeEditor(Plugin& p){auto* ed=static_cast<Editor*>(p.editor);if(!ed)return;if(ed->hwnd)DestroyWindow(ed->hwnd);delete ed;p.editor=nullptr;}
void idleEditor(Plugin& p){auto* ed=static_cast<Editor*>(p.editor);if(ed&&ed->hwnd)InvalidateRect(ed->hwnd,nullptr,FALSE);}
}
#endif
