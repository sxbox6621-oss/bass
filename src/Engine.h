#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>

namespace bass {
constexpr float pi = 3.14159265358979323846f;
inline float clamp(float x,float a=0,float b=1) { return std::isfinite(x)?std::clamp(x,a,b):a; }
inline float mix(float a,float b,float t) {return a+(b-a)*t;}
enum Param { Model, Style, Position, Force, Muting, Noise, Humanize, Mono, Glide, Vibrato,
 Strings, Tuning, Gauge, Age, Winding, Fretless, Action, Detune, NeckType, BridgeType,
 NeckPos, BridgePos, Blend, Active, Tone, BassEQ, MidEQ, TrebleEQ, Compressor,
 Drive, Octave, Chorus, Amp, Cab, Volume, BendRange, Pattern, Tempo, PatternPlay,
 Count };
struct Spec { const char* name; const char* unit; float initial; int steps; };
inline constexpr Spec specs[Count] = {
 {"Model","",0,12},{"Technique","",0,3},{"Pluck position","%",.28f,0},{"Attack force","%",.56f,0},
 {"Palm mute","%",.05f,0},{"Finger noise","%",.12f,0},{"Variation","%",.35f,0},{"Monophonic","",0,2},
 {"Glide","ms",.12f,0},{"Vibrato","%",.08f,0},{"Strings","",0,3},{"Tuning","",.5f,3},
 {"Gauge","",.5f,3},{"String age","%",.18f,0},{"Winding","",0,2},{"Fretless","",0,2},
 {"String action","%",.38f,0},{"Detune","ct",.5f,0},{"Neck pickup","",.333333f,4},{"Bridge pickup","",.666667f,4},
 {"Neck position","%",.42f,0},{"Bridge position","%",.17f,0},{"Pickup balance","%",.38f,0},{"Active circuit","",0,2},
 {"Tone","%",.78f,0},{"Low EQ","dB",.5f,0},{"Mid EQ","dB",.5f,0},{"High EQ","dB",.5f,0},
 {"Compressor","%",.22f,0},{"Drive","%",.06f,0},{"Octave","%",0,0},{"Chorus","%",0,0},
 {"Amplifier","",.5f,3},{"Cabinet","",.5f,3},{"Output","dB",.72f,0},{"Bend range","st",.166667f,0},
 {"Groove","",0,6},{"Tempo","BPM",.375f,0},{"Groove preview","",0,2}
};
inline int choice(Param p,float x) {return int(std::lround(clamp(x)*(specs[p].steps-1)));}
inline float quantize(int p,float x) {x=clamp(x);return specs[p].steps>1?std::round(x*(specs[p].steps-1))/(specs[p].steps-1):x;}
struct ModelSpec { const char* name; float brightness, sustain, stiffness, resonance, pickup; };
inline constexpr ModelSpec models[] = {
 {"Vintage Split",.51f,1.1f,.12f,.40f,.55f},{"Offset Dual",.72f,1.2f,.09f,.25f,.75f},
 {"Classic Single",.57f,.91f,.13f,.53f,.60f},{"Studio Humbucker",.48f,1.4f,.12f,.32f,.9f},
 {"Modern Five",.85f,1.4f,.08f,.16f,.88f},{"Deep Six",.60f,1.5f,.08f,.25f,.75f},
 {"Short Scale",.40f,.79f,.21f,.65f,.6f},{"Hollow Body",.36f,.85f,.17f,.86f,.50f},
 {"Fretless Studio",.53f,1.4f,.07f,.55f,.65f},{"Fretless Modern",.75f,1.55f,.07f,.35f,.8f},
 {"Upright Pizz",.31f,.72f,.27f,.94f,.68f},{"Upright Jazz",.42f,.84f,.23f,.9f,.7f}
};
inline const char* technique[]={"Finger","Pick","Slap"};
inline const char* pickup[]={"Off","Split coil","Single coil","Humbucker"};
inline const char* tuning[]={"Drop","Standard","Raised"};
inline const char* gauges[]={"Light","Medium","Heavy"};
inline const char* winding[]={"Roundwound","Flatwound"};
inline const char* amps[]={"Direct","Clean solid state","Warm tube"};
inline const char* cabs[]={"Direct","4 x 10","1 x 15"};
inline const char* grooves[]={"Straight eighths","Pocket funk","Walking","Syncopated","Half time","Sixteenth drive"};
inline void display(int p,float x,char* out,size_t size) {
 const char* s=nullptr;
 switch(p) {
 case Model:s=models[choice(Model,x)].name;break;case Style:s=technique[choice(Style,x)];break;
 case Strings:std::snprintf(out,size,"%d",4+choice(Strings,x));return;
 case Tuning:s=tuning[choice(Tuning,x)];break;case Gauge:s=gauges[choice(Gauge,x)];break;
 case Winding:s=winding[choice(Winding,x)];break;
 case NeckType:case BridgeType:s=pickup[choice(Param(p),x)];break;
 case Amp:s=amps[choice(Amp,x)];break;case Cab:s=cabs[choice(Cab,x)];break;
 case Pattern:s=grooves[choice(Pattern,x)];break;
 case Mono:case Fretless:case Active:case PatternPlay:s=x>=.5f?"On":"Off";break;
 case Glide:std::snprintf(out,size,"%.0f",x*250);return;
 case Detune:std::snprintf(out,size,"%+.0f",(x-.5f)*40);return;
 case BassEQ:case MidEQ:case TrebleEQ:std::snprintf(out,size,"%+.1f",(x-.5f)*24);return;
 case Volume:std::snprintf(out,size,"%+.1f",x*48-36);return;
 case BendRange:std::snprintf(out,size,"%d",std::max(1,int(std::lround(x*12))));return;
 case Tempo:std::snprintf(out,size,"%.0f",60+x*160);return;
 default:std::snprintf(out,size,"%.0f",x*100);return;
 }
 std::snprintf(out,size,"%s",s?s:"");
}
struct Parameters {
 std::array<std::atomic<float>,Count> values{};
 Parameters(){reset();}
 void reset(){for(int i=0;i<Count;++i)values[i].store(specs[i].initial,std::memory_order_relaxed);}
 void set(int p,float x){if(p>=0&&p<Count)values[p].store(quantize(p,x),std::memory_order_relaxed);}
 float get(int p)const{return p>=0&&p<Count?values[p].load(std::memory_order_relaxed):0;}
 std::array<float,Count> snapshot()const {std::array<float,Count>a{};for(int i=0;i<Count;++i)a[i]=get(i);return a;}
};
constexpr int Modes=28, Voices=12;
struct Mode {float re=1,im=0,amp=0,decay=1,cr=1,ci=0,ratio=1;};
struct Voice {
 std::array<Mode,Modes> modes{};
 bool active=false,held=false,sustained=false;
 int note=-1,channel=0,age=0,update=0;
 float freq=40,target=40,env=0,vel=0,release=1,transient=0,octPhase=0,seed=0;
};
struct Midi {int offset;uint8_t status,a,b;};
class Engine {
public:
 Parameters params;
 std::atomic<int> lastNote{-1};
 std::atomic<float> peak{0};
 std::atomic<int> audition{0}; // 1+note-on MIDI note, -1=release
 std::atomic<int> auditionVelocity{100};
 float rate=44100;
 void prepare(float r) {
  rate=clamp(r,8000,192000); reset();
 }
 void reset(){
  for(auto& v:voices)v={};
  pitch.fill(0);sustain.fill(false);mod.fill(0);expression.fill(1);
  delay.fill(0);write=0;low=high=comp=cab=chorusPhase=0;patternCountdown=0;patternStep=0;
  patternNote=-1; previewNote=-1;lastNote.store(-1);peak.store(0);
 }
 void midi(uint8_t st,uint8_t a,uint8_t b){
  int ch=st&15;
  switch(st&240) {
  case 0x90: if(b)noteOn(a,b,ch);else noteOff(a,ch);break;
  case 0x80:noteOff(a,ch);break;
  case 0xe0:pitch[ch]=((int(b)*128+int(a))-8192)/8192.f;break;
  case 0xb0:
   if(a==64){sustain[ch]=b>=64;if(!sustain[ch])for(auto&v:voices)if(v.channel==ch&&!v.held)v.sustained=false;}
   else if(a==1)mod[ch]=b/127.f;
   else if(a==11||a==7)expression[ch]=b/127.f;
   else if(a==120||a==123){for(auto&v:voices)if(v.channel==ch){v.held=v.sustained=false;if(a==120)v.active=false;}lastNote.store(-1);}
   else if(a==121){sustain[ch]=false;pitch[ch]=mod[ch]=0;expression[ch]=1;for(auto&v:voices)if(v.channel==ch)v.sustained=false;}
   break;
  }
 }
 void render(float* left,float* right,int frames,const Midi* events=nullptr,int ne=0) {
  if(frames<=0||!left||!right)return;
  const auto p=params.snapshot();
  const float eqL=std::pow(10.f,(p[BassEQ]-.5f)*1.2f),eqM=std::pow(10.f,(p[MidEQ]-.5f)*1.2f),
   eqH=std::pow(10.f,(p[TrebleEQ]-.5f)*1.2f),gain=std::pow(10.f,(p[Volume]*48.f-36.f)/20.f);
  const float la=1-std::exp(-2*pi*150/rate),ha=1-std::exp(-2*pi*1800/rate);
  int ev=0;float maxPeak=0;
  int cmd=audition.exchange(0);if(cmd){if(previewNote>=0)noteOff(previewNote,15);previewNote=-1;if(cmd>0){previewNote=cmd-1;noteOn(previewNote,auditionVelocity.load(),15);}}
  if(p[PatternPlay]<.5f){if(patternNote>=0)noteOff(patternNote,14);patternNote=-1;patternCountdown=0;patternStep=0;}
  for(int s=0;s<frames;++s){
   while(ev<ne&&events[ev].offset<=s){midi(events[ev].status,events[ev].a,events[ev].b);++ev;}
   if(p[PatternPlay]>=.5f)tickPattern(p);
   float dry=0,oct=0;
   for(auto& v:voices)if(v.active){
    if(v.update--<=0){
     const float wanted=v.target*std::pow(2.f,pitch[v.channel]*std::max(1.f,std::round(p[BendRange]*12))/12);
     v.update=23;
     const float vibr=std::sin(v.age/rate*2*pi*5.1f)*(p[Vibrato]*.28f+mod[v.channel]*.65f);
     float glide=1-std::exp(-24.f/(rate*(.002f+p[Glide]*.25f)));
     v.freq=mix(v.freq,wanted,glide);
     const float f=v.freq*std::pow(2.f,vibr/12.f);
     for(auto& m:v.modes){const float w=2*pi*f*m.ratio/rate;m.cr=std::cos(w);m.ci=std::sin(w);}
    }
    float sum=0;
    for(auto& m:v.modes){if(std::abs(m.amp)<1e-8f)continue;
     const float re=m.re*m.cr-m.im*m.ci,im=m.re*m.ci+m.im*m.cr;
     m.re=re;m.im=im;sum+=m.im*m.amp;m.amp*=m.decay;
    }
    const bool on=v.held||v.sustained;
    v.env=on?std::min(1.f,v.env+1/(rate*.004f)):v.env*v.release;
    v.transient*=.994f;
    sum+=random()*v.transient;
    float vr=v.env*v.vel*expression[v.channel];dry+=sum*vr;
    v.octPhase+=v.freq*.5f/rate;if(v.octPhase>=1)v.octPhase-=1;
    oct+=std::sin(2*pi*v.octPhase)*vr*.14f;
    if(++v.age>rate*60||(v.env<.00008f&&!on)){v.active=false;}
   }
   dry=(dry+oct*p[Octave])*.45f;
   low+=la*(dry-low);high+=ha*(dry-high);
   dry=low*eqL+(high-low)*eqM+(dry-high)*eqH;
   comp+=(std::abs(dry)-comp)*(std::abs(dry)>comp?.035f:.0015f);
   dry/=1+p[Compressor]*4*std::max(0.f,comp-.06f);
   const float d=1+p[Drive]*8;dry=mix(dry,std::tanh(dry*d)/std::sqrt(d),p[Drive]);
   if(choice(Active,p[Active]))dry=std::tanh(dry*1.35f);
   switch(choice(Amp,p[Amp])){case 1:dry=std::tanh(dry*1.12f);break;case 2:dry=std::tanh(dry*1.65f)*.82f;break;}
   const int cb=choice(Cab,p[Cab]);float cutoff=cb==2?2300.f:4900.f;
   cab+=(1-std::exp(-2*pi*cutoff/rate))*(dry-cab);if(cb)dry=mix(dry,cab,.86f);
   delay[write]=dry;chorusPhase+=.45f/rate;if(chorusPhase>=1)chorusPhase-=1;
   auto tap=[&](float ph){float dd=(.014f+.003f*std::sin(2*pi*ph))*rate;int n=int(dd);float fr=dd-n;
    return mix(delay[(write+DelaySize-n)%DelaySize],delay[(write+DelaySize-n-1)%DelaySize],fr);};
   float wet=p[Chorus]*.48f;
   float l=clamp((dry*(1-wet)+tap(chorusPhase)*wet)*gain,-1,1);
   float r=clamp((dry*(1-wet)+tap(chorusPhase+.5f)*wet)*gain,-1,1);
   write=(write+1)%DelaySize;left[s]=l;right[s]=r;maxPeak=std::max(maxPeak,std::max(std::abs(l),std::abs(r)));
  }
  peak.store(std::max(maxPeak,peak.load()*.86f),std::memory_order_relaxed);
 }
private:
 static constexpr int DelaySize=4096;
 std::array<Voice,Voices> voices{};
 std::array<float,16> pitch{},mod{},expression{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
 std::array<bool,16>sustain{};
 std::array<float,DelaySize>delay{};
 int write=0,patternStep=0,patternNote=-1,previewNote=-1,patternCountdown=0;
 float low=0,high=0,comp=0,cab=0,chorusPhase=0;
 uint32_t rng=0x8913caf1;
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/8388608.f-1;}
 void noteOff(int note,int ch){for(auto&v:voices)if(v.note==note&&v.channel==ch&&v.active){v.held=false;v.sustained=sustain[ch];}if(lastNote.load()==note)lastNote.store(-1);}
 void noteOn(int note,int velocity,int ch){
  auto p=params.snapshot();const auto& model=models[choice(Model,p[Model])];
  int count=4+choice(Strings,p[Strings]);int lowest=count>=5?23:28;
  if(choice(Tuning,p[Tuning])==0)lowest-=2;else if(choice(Tuning,p[Tuning])==2)lowest+=2;
  if(note<lowest||note>96)return;
  Voice* v=nullptr;float prior=0;
  if(p[Mono]>=.5f)for(auto& n:voices)if(n.active&&n.channel==ch){if(n.held)prior=n.freq;n.held=n.sustained=false;}
  for(auto& n:voices)if(!n.active){v=&n;break;}
  if(!v){v=&voices[0];for(auto& n:voices)if((!n.held&&v->held)||(n.held==v->held&&n.age>v->age))v=&n;}
  *v={};v->active=v->held=true;v->note=note;v->channel=ch;v->vel=std::pow(velocity/127.f,1.35f);
  const float det=(p[Detune]-.5f)*.4f+random()*.045f*p[Humanize];
  v->target=440*std::pow(2.f,(note-69+det)/12.f);v->freq=prior>0?prior:v->target;v->release=std::exp(-1/(rate*(.025f+.16f*(1-p[Muting]))));
  const bool fretless=p[Fretless]>=.5f||choice(Model,p[Model])>=8;
  const int style=choice(Style,p[Style]);
  float pos=clamp(.075f+p[Position]*.78f+random()*.035f*p[Humanize],.045f,.9f);
  float bright=clamp(model.brightness+p[Force]*.27f+(style==1?.18f:style==2?.34f:0)-p[Age]*.34f-(p[Winding]>.5f?.24f:0)+(p[Gauge]-.5f)*.12f);
  float sustainTime=model.sustain*(1-p[Muting]*.91f)*(1-p[Age]*.35f);
  v->transient=p[Noise]*(.008f+style*.009f)*(.5f+p[Action])*v->vel;
  auto response=[&](int type,float x,float n){
   if(!type)return 0.f;
   float aperture=type==3?.82f:type==1?.94f:1.f;
   return std::sin(pi*n*(.04f+x*.68f))*std::pow(aperture,n*.25f)*(type==3?1.25f:1.f);
  };
  for(int j=0;j<Modes;++j){
   float n=float(j+1);auto& m=v->modes[j];
   m.ratio=n*std::sqrt(1+model.stiffness*.00012f*n*n);
   float pickupMix=mix(response(choice(NeckType,p[NeckType]),p[NeckPos],n),response(choice(BridgeType,p[BridgeType]),p[BridgePos],n),p[Blend]);
   float harmonic=std::sin(pi*n*pos)/(std::pow(n,1.05f+(1-bright)*1.6f));
   float tone=std::exp(-(1-p[Tone])*n*.115f)*(fretless?std::exp(-n*.009f):1.f);
   if(v->target*m.ratio>rate*.46f) harmonic=0;
   m.amp=harmonic*pickupMix*tone*(.6f+model.pickup*.4f)*(1+model.resonance*.3f*(j==0||j==1))*(.65f+p[Force]*.7f);
   if(style==2&&j>1)m.amp*=1.55f;
   m.decay=std::exp(-1/(rate*std::max(.016f,sustainTime*2.5f/(1+n*.22f))));
   const float phase=random()*.2f*p[Humanize];m.re=std::cos(phase);m.im=std::sin(phase);
  }
  lastNote.store(note);
 }
 void tickPattern(const std::array<float,Count>&p){
  if(patternCountdown-->0)return;
  if(patternNote>=0)noteOff(patternNote,14);
  patternNote=-1;
  static constexpr int notes[6][8]={{0,0,7,0,12,0,7,0},{0,-1,0,7,-1,12,0,7},{0,4,7,9,10,9,7,4},{0,-1,7,0,-1,12,7,-1},{0,-1,-1,-1,7,-1,-1,-1},{0,0,0,7,12,0,7,0}};
  int pat=choice(Pattern,p[Pattern]),step=patternStep++%8;
  int offset=notes[pat][step];if(offset>=0){patternNote=40+offset;noteOn(patternNote,step==0?114:87,14);}
  patternCountdown=std::max(1,int(rate*60/(60+160*p[Tempo])/(pat==5?4:2)));
 }
};
} // namespace bass
