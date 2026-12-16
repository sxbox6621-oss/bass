#include "../src/LegacyABI.h"
#include "../src/Engine.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstdlib>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
using namespace legacy;
using namespace bass;
using Entry=Effect*(BASS_CALL*)(Dispatch);
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){return op==1?2400:0;}
static void require(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"FAIL: %s\n",msg);std::exit(1);}}
static float rms(const std::vector<float>&v){double s=0;for(float x:v){require(std::isfinite(x),"finite audio");require(std::abs(x)<=1,"bounded audio");s+=x*x;}return float(std::sqrt(s/v.size()));}
static void send(Effect*e,int offset,int status,int a,int b){
 MidiEvent m{};m.type=1;m.byteSize=sizeof(m);m.deltaFrames=offset;m.data[0]=status;m.data[1]=a;m.data[2]=b;
 Events ev{};ev.numEvents=1;ev.events[0]=reinterpret_cast<Event*>(&m);require(e->dispatcher(e,ProcessEvents,0,0,&ev,0)==1,"MIDI accepted");
}
int main(int argc,char**argv){
 require(argc==2,"usage: HostSmoke path-to-plugin");
#if defined(_WIN32)
 HMODULE lib=LoadLibraryA(argv[1]);require(lib!=nullptr,"load DLL");
 auto entry=reinterpret_cast<Entry>(GetProcAddress(lib,"VSTPluginMain"));
#else
 void* lib=dlopen(argv[1],RTLD_NOW);if(!lib)std::fprintf(stderr,"%s\n",dlerror());require(lib!=nullptr,"load shared library");
 auto entry=reinterpret_cast<Entry>(dlsym(lib,"VSTPluginMain"));
#endif
 require(entry!=nullptr,"entry point");
 Effect* e=entry(host);require(e&&e->magic==Magic&&e->numParams==Count&&e->numOutputs==2&&e->numInputs==0,"instrument ABI");
 e->dispatcher(e,Open,0,0,nullptr,0);e->dispatcher(e,SetSampleRate,0,0,nullptr,48000);e->dispatcher(e,MainsChanged,0,1,nullptr,0);
 std::vector<float>L(1024),R(1024);float*out[]={L.data(),R.data()};
 auto block=[&](){e->processReplacing(e,nullptr,out,int(L.size()));return rms(L);};
 require(block()<1e-8f,"silence before note");
 send(e,257,0x90,40,110);float a=block();require(a>.002f,"audible MIDI note");for(int i=0;i<257;++i)require(std::abs(L[i])<1e-8f,"sample-offset MIDI");
 send(e,0,0x80,40,0);for(int i=0;i<100;++i)block();require(rms(L)<.0001f,"release decays");
 e->setParameter(e,Style,1);e->setParameter(e,BridgePos,.72f);
 void* ptr=nullptr;IP size=e->dispatcher(e,GetChunk,0,0,&ptr,0);require(size>0&&ptr,"save session");
 std::vector<unsigned char> chunk(size);std::memcpy(chunk.data(),ptr,size);
 e->setParameter(e,Style,0);e->setParameter(e,BridgePos,.1f);require(e->dispatcher(e,SetChunk,0,size,chunk.data(),0)==1,"restore session");
 require(e->getParameter(e,Style)==1&&std::abs(e->getParameter(e,BridgePos)-.72f)<.0001f,"restored parameter values");
 // Test all 12 modeled families, all performance modes, and multiple sample rates.
 for(int sr:{44100,48000,96000,192000}){
  e->dispatcher(e,SetSampleRate,0,0,nullptr,float(sr));
  for(int model=0;model<12;++model){
   e->dispatcher(e,MainsChanged,0,0,nullptr,0);e->setParameter(e,Model,model/11.f);e->setParameter(e,Style,(model%3)/2.f);
   send(e,0,0x90,40,110);float energy=0;for(int z=0;z<4;++z)energy+=block();require(energy>.001f,"model produces sound");
   send(e,0,0xe0,127,127);block();send(e,0,0xb0,120,0);block();
  }
 }
 e->dispatcher(e,SetSampleRate,0,0,nullptr,48000);
 e->setParameter(e,PatternPlay,1);require(block()>.001f,"groove preview");e->setParameter(e,PatternPlay,0);
 #if defined(_WIN32)
 require((e->flags&HasEditor)!=0,"editor flag");
 HWND parent=CreateWindowExA(0,"STATIC","Bass test host",WS_OVERLAPPEDWINDOW,
   0,0,1270,850,nullptr,nullptr,GetModuleHandleA(nullptr),nullptr);
 require(parent!=nullptr,"native test parent");
 Rect* rect=nullptr;require(e->dispatcher(e,EditGetRect,0,0,&rect,0)==1&&rect&&rect->right==1240&&rect->bottom==800,"editor bounds");
 require(e->dispatcher(e,EditOpen,0,0,parent,0)==1,"open editor");
 e->dispatcher(e,EditIdle,0,0,nullptr,0);RedrawWindow(parent,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);
 e->dispatcher(e,EditClose,0,0,nullptr,0);DestroyWindow(parent);
#endif
 e->dispatcher(e,Close,0,0,nullptr,0);
#if defined(_WIN32)
 FreeLibrary(lib);
#else
 dlclose(lib);
#endif
 std::puts("PASS: ABI, MIDI note offsets, sound/release, state restoration, 12 models at 4 sample rates, pitch bend dispatch, groove playback");
}
