// Capture the real Win32 plug-in editor using its own WM_PRINTCLIENT paint path.
// Run: EditorCapture.exe Bass.dll docs/screenshots
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include "../src/LegacyABI.h"
#include "../src/Engine.h"

using namespace legacy;
using Entry=Effect*(BASS_CALL*)(Dispatch);
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){return op==1?2400:0;}
static void require(bool ok,const char* why){
 if(!ok){std::fprintf(stderr,"Screenshot failure: %s (Win32 %lu)\n",why,GetLastError());std::exit(1);}
}
int main(int argc,char** argv){
 require(argc==3,"usage: EditorCapture <plugin DLL> <output directory>");
 std::filesystem::path destination(argv[2]);
 std::filesystem::create_directories(destination);
 Gdiplus::GdiplusStartupInput input;
 ULONG_PTR token=0;
 require(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"GDI+ startup");
 HMODULE module=LoadLibraryW(std::filesystem::absolute(argv[1]).c_str());
 require(module!=nullptr,"load plug-in");
 auto entry=reinterpret_cast<Entry>(GetProcAddress(module,"VSTPluginMain"));
 require(entry!=nullptr,"find plug-in entry point");
 Effect* effect=entry(host);
 require(effect&&effect->magic==Magic&&(effect->flags&HasEditor),"plug-in has native editor");
 effect->dispatcher(effect,Open,0,0,nullptr,0);
 effect->dispatcher(effect,SetSampleRate,0,0,nullptr,48000.f);
 effect->dispatcher(effect,MainsChanged,0,1,nullptr,0);
 Rect* bounds=nullptr;
 require(effect->dispatcher(effect,EditGetRect,0,0,&bounds,0)==1&&bounds,"editor bounds");
 const int width=bounds->right-bounds->left,height=bounds->bottom-bounds->top;
 require(width==1240&&height==800,"expected native editor dimensions");
 HWND parent=CreateWindowExW(0,L"STATIC",L"Bass screenshot host",WS_OVERLAPPEDWINDOW,
   0,0,width+30,height+50,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 require(parent!=nullptr,"create host window");
 require(effect->dispatcher(effect,EditOpen,0,0,parent,0)==1,"embed editor");
 HWND editor=GetWindow(parent,GW_CHILD);
 require(editor!=nullptr,"find embedded editor");

 // Exercise the actual native rendering path with a color bitmap.
 HDC screen=GetDC(editor);
 require(screen!=nullptr,"get editor DC");
 HDC target=CreateCompatibleDC(screen);
 HBITMAP bitmap=CreateCompatibleBitmap(screen,width,height);
 require(target&&bitmap,"allocate screenshot DC and bitmap");
 HGDIOBJ original=SelectObject(target,bitmap);
 require(original&&original!=HGDI_ERROR,"select screenshot bitmap");
 const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 const wchar_t* files[]={L"01-models.png",L"02-performance.png",L"03-strings.png",
  L"04-pickups.png",L"05-effects.png",L"06-midi.png",L"07-grooves.png"};

 // The initial paint populates hit targets; subsequent tabs are activated through
 // the same mouse messages a host sends. No reconstruction or mock-up is used.
 SendMessageW(editor,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(target),PRF_CLIENT);
 for(int page=0;page<7;++page){
  const int x=18+page*173+82,y=81;
  SendMessageW(editor,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
  SendMessageW(editor,WM_LBUTTONUP,0,MAKELPARAM(x,y));
  SendMessageW(editor,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(target),PRF_CLIENT);
  require(GetPixel(target,1,100)==RGB(16,19,22),"rendered background");
  require(GetPixel(target,18+page*173+9,y)==RGB(53,44,32),"selected navigation tab");
  COLORREF body=GetPixel(target,230,315);require(GetRValue(body)>GetBValue(body)+30,"original bass raster rendered");
  SelectObject(target,original); // GDI bitmaps must not be selected while converting.
  {
   Gdiplus::Bitmap image(bitmap,nullptr);
   const auto file=destination/files[page];
   require(image.GetLastStatus()==Gdiplus::Ok,"convert editor bitmap");
   require(image.Save(file.c_str(),&png,nullptr)==Gdiplus::Ok,"encode PNG");
   std::printf("Captured editor tab %d (%dx%d)\n",page+1,width,height);
  }
  SelectObject(target,bitmap);
 }
 // Confirm rendered asset changes with actual model selection and save extra instrument previews.
 const int modelIndices[]={4,5,8,10};
 const wchar_t* modelFiles[]={L"08-modern-five.png",L"09-deep-six.png",L"10-fretless.png",L"11-upright.png"};
 SendMessageW(editor,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(100,81));
 SendMessageW(editor,WM_LBUTTONUP,0,MAKELPARAM(100,81));
 SendMessageW(editor,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(target),PRF_CLIENT);
 for(int i=0;i<4;++i){
  int index=modelIndices[i],cx=29+(index%6)*198+88,cy=519+(index/6)*77+30;
  SendMessageW(editor,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(cx,cy));
  SendMessageW(editor,WM_LBUTTONUP,0,MAKELPARAM(cx,cy));
  SendMessageW(editor,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(target),PRF_CLIENT);
  require(std::abs(effect->getParameter(effect,bass::Model)-float(index)/11.f)<.001f,"model selection updated real parameter");
  SelectObject(target,original);
  {Gdiplus::Bitmap image(bitmap,nullptr);auto file=destination/modelFiles[i];
   require(image.Save(file.c_str(),&png,nullptr)==Gdiplus::Ok,"save instrument preview");}
  SelectObject(target,bitmap);
 }
 SelectObject(target,original);DeleteObject(bitmap);DeleteDC(target);ReleaseDC(editor,screen);
 effect->dispatcher(effect,EditClose,0,0,nullptr,0);DestroyWindow(parent);
 effect->dispatcher(effect,Close,0,0,nullptr,0);FreeLibrary(module);
 Gdiplus::GdiplusShutdown(token);
 return 0;
}
