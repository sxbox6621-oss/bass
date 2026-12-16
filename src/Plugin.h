#pragma once
#include "Engine.h"
#include "LegacyABI.h"
#include <array>
namespace bass {
struct Plugin {
 legacy::Effect effect{};
 legacy::Dispatch host=nullptr;
 Engine engine;
 std::array<Midi,1024> pending{};
 int pendingCount=0;
 struct State { std::uint32_t magic=0x42535331,version=1;float values[Count]{};char name[24]{}; } state;
 legacy::Rect rect{0,0,800,1240};
 char preset[24]="Studio Bass";
 void* editor=nullptr;
 explicit Plugin(legacy::Dispatch callback);
 ~Plugin();
 void uiSet(int p,float x){
  engine.params.set(p,x);
  if(host){host(&effect,43,p,0,nullptr,0);host(&effect,0,p,0,nullptr,engine.params.get(p));host(&effect,44,p,0,nullptr,0);}
 }
};
#if defined(_WIN32)
bool openEditor(Plugin&,void*);
void closeEditor(Plugin&);
void idleEditor(Plugin&);
#endif
}
