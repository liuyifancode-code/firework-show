#pragma once
#include "core.h"
#include <queue>
namespace fx {
enum Curve {Ballistic,Launch,Curl,Honey,Step,Shape,Shimmer,Spiral};
struct Star{
 double born=0;
 V p,speed,head,tail;
 float life=1,length=0,width=.10f,radius=.46f,drag=1.2f,fall=9.81f,brightness=1,glitter=0,noise=.05f,spin=1,amp=1;
 u32 seed=0;
 // Each pellet burns through two independent colour layers. Old embers retain
 // the colour they had when they separated from the pellet.
 V second{},third{};
 float change=2,finish=2,strobe=0;
 bool handheld=false,hot=false,silverDust=false,local=false;
 // Only nearby embers can touch a walkable deck. Store the first contact in world space
 // so a wind change does not drag an ember across the ground.
 float landed=1.e6f;
 V ground{};
 V burn(float fraction)const;
 Curve path=Ballistic;
 V position(float t,float wind)const;
 void paint(Frame& f,float age,float wind,float day,int quality)const;
};
struct Haze{double born;V p,velocity,col;float size,life,density,seed;bool colored;int plume=0;bool local=false;};
struct Glow{double born;V p,col;float strength,duration,radius;bool flash;bool local=false;};
struct Art{
 int id=-1,style=0,hue=0,accent=0;
 V primary{},secondary{},spark{},base{},right{};
 float phase=0,scale=1;
 double start=0;
 bool fromBox=false;
 bool custom()const{return style||accent||hue;}
};
struct ScopedArt{
 Art& out;Art backup;
 ScopedArt(Art& current,Art in):out(current),backup(current){out=in;}
 ~ScopedArt(){out=backup;}
};
struct Pending {double at;u32 order;bool stream;bool local;std::function<void()> doIt;
 bool operator<(const Pending& b)const{return at==b.at?order>b.order:at>b.at;}};
struct Shot{
 V p,base,right,front;float k=1;int hue=0;
 // Copied into every delayed cue. The original tube and its orientation
 // stay fixed even when the player turns, moves or lights another parcel.
 bool placed=false;
 V vec(float x,float y,float z=0)const{return (right*x+Y*y+front*z)*k;}
 // A bank of launchers in the distant show is a single box in hand-lit mode.
 V port(float x,float y=0,float z=0)const{return placed?base:base+vec(x,y,z);}
 // Lay motifs across the sky when viewed from below. Gravity and all
 // trajectories still use the world's vertical axis, never the live camera.
 V figure(float x,float y,float z=0)const{
    if(!placed)return vec(x,y,z);
    constexpr float c=.216f,s=.97639336f;
    return vec(x,c*y+s*z,c*z-s*y);
 }
 V at(float x,float y,float z=0)const{return p+figure(x,y,z);}
 Shot offset(float x,float y,float z=0,float scale=1)const{Shot other=*this;other.p=at(x,y,z);other.k*=scale;return other;}
};
struct Platform{double until;Shot zone;int family;};
struct Jet{double start,end,next;int id;Shot target;V p;Art art;};
struct Engine{
 double now=0;
 u32 events=0,shots=0,bursts=0,lit=0;
 Rng rng{2027};
 int design=0,accent=0;
 std::array<unsigned,FX_COUNT> rounds{};
 std::array<int,FX_COUNT> lastStyle{};
 Art art,wandArt;
 Art choose(int id,int hue);
 void colorize(Star& s);
 void ornament(int id,Shot a,V tint);
 void tiara(Shot a,int design,bool finale=false);
 void grandTree(Shot a);
 float wind=1.1f;
 float density=1;
 bool silent=false;
 bool flash=true;
 vector<Star> stars;vector<Haze> puffs;vector<Glow> glows;
 vector<Jet> jets;
 vector<Platform> platforms;
 std::priority_queue<Pending> future;
 std::function<void(SoundEvent)> audio;
 V wandTip{},wandLast{},wandBase{};double wandUntil=0,wandTrace=0,wandNext=0;
 vector<std::pair<V,double>> trace;
 bool attachOnStep=false;
 void scatterWand(double end);
 void sound(Sound kind,V pos,float volume=1,float rate=1);
 void after(float seconds,std::function<void()> f,bool stream=false);
 void step(double dt);
 void clear();void stopSources();void stopRemoteSources();
 void aimWand(const Lens& cam,float u,float v);
 void wandAt(V base,V target);
 void render(Frame& f,const Settings& cfg,const Lens& lens)const;
 void greet(const wstring& wish,const Lens& lens,int hue);
 void launch(int id,const Lens& cam,float u,float v,float scale=1,int hue=0,float depth=1);
 void salvo(int id,Shot a);
 bool spectacle(int id,Shot a);
 void feathers(const Shot& a,int style,int layer);
 void curlCloud(const Shot& a,bool halo);
 void drape(Shot a,int id);
 void plumage(Shot a,int id);
 void constellation(Shot a,int id);
 void smoulder(V p,V tint,float k);
 void silverTree(Shot a);
 void fountainWall(Shot a,int id);
 void platform(const Platform& stage,Frame& frame)const;
 void rise(Shot shot,int id,float duration=1.5f,bool spiral=false);
 void burst(int id,const Shot& a);
 void emitJet(Jet& jet);
 void puff(V p,V velocity,V c,float size,float life,float opacity,bool colored=false,int plume=0);
 void flare(V p,V c,float intensity,float duration,float size,bool blast=false);
 void flashAt(const Shot& a,V c,float energy=1,bool smoke=true);
 void shell(Shot a,int id,V col,int count,float radius,float life,float length,float glitter);
 void pattern(Shot a,int id,V col);
 void jelly(Shot a,V col);
 void whip(const Shot& a,V target,V c,float time,float brightness=1,float tail=.74f);
 void bouquet(V p,V col,int count,float speed,float scale,float life=.63f,bool tail=true);
 void spray(const Shot& a,int id,int index);
 void leaves(const Shot& a,int id);
 V tone(const Shot& a,V base,int index=0)const;
 Star& star(V p,V speed,V color,float life,float length=0,float radius=.48f,float width=.1f);
private: Star sink;
};
struct Show {
 bool running=false,opening=false,scheduled=false,midnight=false;
 int index=0;
 double due=0,next=0,deadline=0;
 Settings score;
 Rng rng{552026};
 void welcome(Engine& w,const Lens& cam,int scene);
 void start(Engine& w,const Lens& cam,const Settings& s,double when=0,bool nye=false);
 void begin(Engine& w,const Lens& cam);
 void stop(Engine& w,bool clear=false);
 bool step(Engine& w,const Lens& cam,double dt,double real);
 float cue(Engine& w,const Lens& cam);
};
}


