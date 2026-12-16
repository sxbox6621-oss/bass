#include "Plugin.h"
#include <cstring>
using namespace legacy;
namespace bass {
static Plugin* self(Effect* e){return static_cast<Plugin*>(e->object);}
static void copyText(void* dest,const char* s,size_t n){if(dest&&n){std::strncpy(static_cast<char*>(dest),s,n-1);static_cast<char*>(dest)[n-1]=0;}}
static void BASS_CALL setParam(Effect* e,I32 p,float v){self(e)->engine.params.set(p,v);}
static float BASS_CALL getParam(Effect* e,I32 p){return self(e)->engine.params.get(p);}
static void BASS_CALL process(Effect* e,float**,float** out,I32 frames){
 auto& p=*self(e);if(!out||!out[0]||!out[1]||frames<=0)return;
 // Sort bounded incoming events without heap allocation; retain events beyond this block.
 for(int i=1;i<p.pendingCount;++i){Midi v=p.pending[i];int j=i;while(j>0&&p.pending[j-1].offset>v.offset){p.pending[j]=p.pending[j-1];--j;}p.pending[j]=v;}
 int ne=0;while(ne<p.pendingCount&&p.pending[ne].offset<frames)++ne;
 p.engine.render(out[0],out[1],frames,p.pending.data(),ne);
 int remain=p.pendingCount-ne;for(int i=0;i<remain;++i){auto v=p.pending[i+ne];v.offset-=frames;p.pending[i]=v;}p.pendingCount=remain;
}
static IP BASS_CALL dispatch(Effect* e,I32 op,I32 index,IP value,void* ptr,float opt){
 auto* p=self(e);
 switch(op){
 case Open:return 1;
 case Close:delete p;return 1;
 case SetProgram:return 1;
 case GetProgram:return 0;
 case SetProgramName:if(ptr)copyText(p->preset,static_cast<const char*>(ptr),sizeof(p->preset));return 1;
 case GetProgramName:case GetProgramNameIndexed:copyText(ptr,p->preset,24);return 1;
 case GetParamName:case GetParamLabel:case GetParamDisplay:
  if(index<0||index>=Count||!ptr)return 0;
  if(op==GetParamName)copyText(ptr,specs[index].name,8);
  else if(op==GetParamLabel)copyText(ptr,specs[index].unit,8);
  else {char buf[64];display(index,p->engine.params.get(index),buf,sizeof(buf));copyText(ptr,buf,8);}
  return 1;
 case SetSampleRate:p->engine.prepare(opt);p->pendingCount=0;return 1;
 case SetBlockSize:return 1;
 case MainsChanged:if(!value){p->engine.reset();p->pendingCount=0;}return 1;
 case EditGetRect:
#if defined(_WIN32)
  if(ptr){*static_cast<Rect**>(ptr)=&p->rect;return 1;}
#endif
  return 0;
 case EditOpen:
#if defined(_WIN32)
  return openEditor(*p,ptr)?1:0;
#else
  return 0;
#endif
 case EditClose:
#if defined(_WIN32)
  closeEditor(*p);
#endif
  return 1;
 case EditIdle:
#if defined(_WIN32)
  idleEditor(*p);
#endif
  return 1;
 case GetChunk:
  if(!ptr)return 0;
  for(int i=0;i<Count;++i)p->state.values[i]=p->engine.params.get(i);
  p->state.values[PatternPlay]=0;std::memcpy(p->state.name,p->preset,sizeof(p->preset));
  *static_cast<void**>(ptr)=&p->state;return sizeof(p->state);
 case SetChunk:
  if(!ptr||value!=sizeof(Plugin::State))return 0;
  {Plugin::State st{};std::memcpy(&st,ptr,sizeof(st));if(st.magic!=0x42535331||st.version!=1)return 0;
   for(int i=0;i<Count;++i)p->engine.params.set(i,st.values[i]);
   p->engine.params.set(PatternPlay,0);
   std::memcpy(p->preset,st.name,sizeof(p->preset));p->preset[sizeof(p->preset)-1]=0;}
  return 1;
 case ProcessEvents:
  if(ptr){auto* ev=static_cast<const Events*>(ptr);int n=std::clamp(ev->numEvents,0,1024);
   for(int k=0;k<n&&p->pendingCount<int(p->pending.size());++k){
    Event* item=nullptr;std::memcpy(&item,static_cast<const char*>(ptr)+offsetof(Events,events)+k*sizeof(item),sizeof(item));
    if(item&&item->type==1&&item->byteSize>=24){auto* m=reinterpret_cast<MidiEvent*>(item);
     p->pending[p->pendingCount++]={std::max(0,int(m->deltaFrames)),m->data[0],uint8_t(m->data[1]&127),uint8_t(m->data[2]&127)};
    }
   }
  }return 1;
 case CanBeAutomated:return index>=0&&index<Count&&index!=PatternPlay;
 case GetPlugCategory:return 2;
 case GetEffectName:copyText(ptr,"Bass",32);return 1;
 case GetVendorString:copyText(ptr,"Independent",64);return 1;
 case GetProductString:copyText(ptr,"Bass",64);return 1;
 case GetVendorVersion:return 1000;
 case CanDo:
  if(ptr){auto s=static_cast<const char*>(ptr);if(!std::strcmp(s,"receiveVstEvents")||!std::strcmp(s,"receiveVstMidiEvent"))return 1;
   if(!std::strcmp(s,"sendVstEvents")||!std::strcmp(s,"sendVstMidiEvent"))return -1;}
  return 0;
 case GetTailSize:return int(p->engine.rate*5);
 case GetVersion:return 2400;
 default:return 0;
 }
}
Plugin::Plugin(Dispatch callback):host(callback){
 effect.magic=Magic;effect.dispatcher=dispatch;effect.process=process;effect.setParameter=setParam;effect.getParameter=getParam;
 effect.numPrograms=1;effect.numParams=Count;effect.numInputs=0;effect.numOutputs=2;
 effect.flags=CanReplacing|ProgramChunks|IsSynth;
#if defined(_WIN32)
 effect.flags|=HasEditor;
#endif
 effect.object=this;effect.uniqueID=Id;effect.version=1000;effect.processReplacing=process;effect.ioRatio=1;
}
Plugin::~Plugin(){
#if defined(_WIN32)
 closeEditor(*this);
#endif
}
}
BASS_EXPORT Effect* BASS_CALL VSTPluginMain(Dispatch host){
 if(!host||host(nullptr,1,0,0,nullptr,0)==0)return nullptr;
 try{return &((new bass::Plugin(host))->effect);}catch(...){return nullptr;}
}
