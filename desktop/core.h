#pragma once
#include <windows.h>
#include <windowsx.h>
#include <wrl/client.h>
#include <cmath>
#include <cstdint>
#include <array>
#include <chrono>
#include <algorithm>
#include <vector>
#include <filesystem>
#include <string>
#include <string_view>
#include <memory>
#include <functional>
#include <iostream>
#include <fstream>
#include <optional>
#include <map>
#include <stdexcept>
#include <sstream>
#include "catalog.h"

using Microsoft::WRL::ComPtr;
using std::vector;
using std::wstring;
using std::string;
using std::max;
using std::min;
using std::clamp;
using std::to_wstring;
namespace fs=std::filesystem;
using u32=uint32_t;
constexpr float pi=3.14159265359f, tau=2*pi;
constexpr float sat(float a){return a<0?0:a>1?1:a;}
constexpr float smooth(float a,float b,float t){float u=sat((t-a)/(b-a));return u*u*(3-2*u);}
template<class T> constexpr T lerp(T a,T b,float t){return a+(b-a)*t;}
inline double seconds(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline double localSeconds(){SYSTEMTIME st{};GetLocalTime(&st);return st.wHour*3600.+st.wMinute*60.+st.wSecond+st.wMilliseconds/1000.;}
template<class ...T> wstring fmt(const wchar_t* f,T... args){wchar_t s[1024];_snwprintf_s(s,_TRUNCATE,f,args...);return s;}
string utf8(const wstring& s);
wstring widen(const string& s);
fs::path outputPath();
void logLine(const wstring& msg);
struct NativeError:std::runtime_error{
 HRESULT code;
 NativeError(HRESULT h,const char* message):std::runtime_error(message),code(h){}
};
inline void check(HRESULT h,const char* where){if(FAILED(h)){char buf[512];sprintf_s(buf,"%s (0x%08X)",where,(unsigned)h);throw NativeError(h,buf);}}
#define OK(x) check((x),#x)
struct V2 {float x=0,y=0;};
struct V {
 float x=0,y=0,z=0;
 constexpr V operator*(float k)const{return {x*k,y*k,z*k};}
 constexpr V operator/(float k)const{return (*this)*(1/k);}
 constexpr V operator*(V v)const{return {x*v.x,y*v.y,z*v.z};}
 constexpr V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 constexpr V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 constexpr V operator-()const{return {-x,-y,-z};}
 V& operator+=(V v){*this=*this+v;return *this;}
 V& operator*=(float k){*this=*this*k;return *this;}
 bool finite()const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
constexpr V operator*(float k,V v){return v*k;}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},White{1,1,1};
constexpr float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
constexpr V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V v){return sqrtf(dot(v,v));}
inline V norm(V v){return v/max(len(v),1e-7f);}
inline V polar(float a){return {cosf(a),0,sinf(a)};}
inline V yawed(V p,float angle){float c=cosf(angle),s=sinf(angle);return {p.x*c+p.z*s,p.y,p.z*c-p.x*s};}
struct Q{
 float x=0,y=0,z=0,w=0;
 Q()=default;
 constexpr Q(float a,float b,float c,float d):x(a),y(b),z(c),w(d){}
 constexpr Q(V a,float v=0):x(a.x),y(a.y),z(a.z),w(v){}
 V xyz()const{return {x,y,z};}
};
inline u32 scramble(u32 a){a^=a>>16;a*=0x7feb352dU;a^=a>>15;a*=0x846ca68bU;return a^(a>>16);}
inline float unit(u32 seed){return (scramble(seed)>>8)*(1.f/16777216.f);}
struct Rng{
 u32 seed=123;
 u32 next(){return scramble(seed+=0x9e3779b9U);}
 float f(){return (next()>>8)*(1.f/16777216.f);}
 float range(float a,float b){return a+(b-a)*f();}
 int pick(int n){return int(next()%max(1,n));}
 V sphere(){float h=2*f()-1;return polar(f()*tau)*sqrtf(1-h*h)+Y*h;}
 V jitter(){return {f()-.5f,f()-.5f,f()-.5f};}
};
constexpr V Gold{1,.443f,.102f}, Straw{1,.708f,.325f}, Red{1,.033f,.038f}, Rose{1,.079f,.263f}, Ice{.084f,.424f,1}, Jade{.043f,1,.47f}, Violet{.45f,.117f,1}, Silver{.75f,.865f,1}, Teal{.05f,.805f,1}, Peach{1,.244f,.084f};
constexpr V Palette[]={Gold,Red,Rose,Ice,Jade,Violet,Silver,Teal,Peach};
constexpr const wchar_t* places[]={L"上海外滩",L"江南灯火",L"极光雪境",L"椰风海岸",L"浏阳河畔",L"上海迪士尼",L"河头老街"};
constexpr int parkScene=5,hetouScene=6,placeCount=int(std::size(places));
constexpr const wchar_t* views[]={L"自由走动",L"水面",L"高空",L"运镜"};
constexpr const wchar_t* modes[]={L"漫天花火",L"迎春盛典",L"星海来信",L"心心相映",L"我的编排",L"此生不换",L"流光集锦",L"浏阳盛典",L"城堡星愿"};
constexpr int parkShow=8;
constexpr float parkDuration=30;
struct Lens{
 V eye{0,3.28f,0};float yaw=0,pitch=.139f,zoom=1,aspect=16.f/9;
 V right()const{return yawed(X,yaw);}
 V front()const{return yawed(Z,yaw);}
 V dir()const{return front()*cosf(pitch)+Y*sinf(pitch);}
 V up()const{return Y*cosf(pitch)-front()*sinf(pitch);}
 float tangent()const{return .516f/zoom*max(1.f,1.36f/aspect);}
 V ray(float u,float v)const{return dir()+right()*((2*u-1)*aspect*tangent())+up()*((1-2*v)*tangent());}
 V at(float u,float v,float meters)const{V d=ray(u,v);return eye+d*(meters/max(.11f,dot(front(),d)));}
 void preset(int id){float a=aspect;*this={};aspect=a;if(id==1){eye={0,1.46f,14};pitch=.15f;}if(id==2){eye={-18,54,-13};pitch=.001f;yaw=.074f;}if(id==3){eye={0,6.6f,13};pitch=.139f;}}
};
struct Look {
 int style=4,hue=0,accent=0;
 bool operator==(const Look&)const=default;
 int code()const{return style+5*hue+45*accent;}
 static Look decode(int n){return n>=0&&n<405?Look{n%5,n/5%9,n/45}:Look{};}
};
struct Cue {
 int effect;
 Look look{};
 bool operator==(const Cue&)const=default;
};
struct Settings{
 int scene=4,res=2560,minute=1260,clock=0,view=0,effect=E_liuyang,hue=0,count=1,quality=1;
 int program=7,delay=0,duration=0,alarm=0;
 int style=4,accent=0;
 int filmDelay=0,filmLength=0;
 bool filmHUD=false,filmSound=true,autoQuality=true,filmExact=false;
 bool third=true,visitors=true,invert=false,sync=true;float sensitivity=1;
 bool sound=true,smoke=true,flash=true,reflect=true,shadow=true,ambient=true,tips=true;
 float wind=1.1f,scale=1,volume=.47f,bloom=1,speed=1,exposure=1,gap=2.4f,ripple=1;
 uint64_t stars=0,moreStars=0;
 vector<Cue> list{{E_chrys},{E_peony},{E_jelly},{E_thousand},{E_titan},{E_heart}};
 std::array<Look,FX_COUNT> choices{};
 Look lookFor(int id)const{return id==effect?Look{style,hue,accent}:choices[id];}
 void select(int id){
    if(id<0||id>=FX_COUNT)return;
    choices[effect]=lookFor(effect);
    const auto& picked=choices[id];
    effect=id;style=picked.style;hue=picked.hue;accent=picked.accent;
 }
 wstring wish;
};
struct Vertex {V p,n,color;V2 uv;float mat=0;float metal=0,rough=.42f,ao=1,glow=0;};
struct Surface{
 V c; float id=0,metal=0,rough=.5f,glow=0,ao=1;
 Surface tint(float f)const{auto a=*this;a.c*=f;return a;}
};
struct Geo{
 vector<Vertex> points;vector<u32> indices;
 void tri(V a,V b,V c,Surface mat,V n={},float scale=1);
 void sheet(V a,V b,V c,V d,Surface mat,float u=1,float v=1,V n={});
 void quad(V a,V b,V c,V d,V na,V nb,V nc,V nd,Surface mat,float u0,float v0,float u1,float v1);
 void box(V center,V size,Surface m,float turn=0,float tile=1);
 void timber(V a,V b,float width,float height,Surface m,float tile=1);
 void pole(V a,V b,float r,Surface m,int sides=10,float r2=-1);
 void pearl(V p,V r,Surface m,int sides=12,int rings=7);
 void rope(V a,V b,float drop,float r,Surface m,int steps=16);
};
inline void labelQuad(Geo& mesh,V p,V horizontal,V vertical,int tile,float sheen=1){
 float x=((tile%8)+.006f)/8,y=((tile/8)+.006f)/9;
 V n=norm(cross(vertical,horizontal));
 mesh.quad(p-horizontal+vertical,p+horizontal+vertical,p+horizontal-vertical,p-horizontal-vertical,n,n,n,n,
           {White*sheen,19,.13f,.44f},x,y,x+.988f/8,y+.988f/9);
}
struct Light{V p,color;float power=1;};
struct Scene{
 Geo mesh;int id=-1;
 u32 nearCount=0;
 vector<Light> lamps,points,lanterns;
 void make(int n);
 void foreground();void promenade();
 void city();
 void town();
 void north();
 void islands();
 void river();
 void park();
 void oldStreet();
};
struct Sprite{Q pos,prev,color;};
struct Frame{
 vector<Sprite> sparks,smoke;
 Geo actors;std::array<Q,6> feet{};V center{0,1.6f,4.8f};
 u32 visibleIndices=UINT32_MAX;
 float parkBeat=-1;
 vector<Light> emit,nearby;
 void closeLight(V p,V col,float k){if(k>.001f)nearby.push_back({p,col,k});}
 void light(V p,V col,float k){if(k>.002f)emit.push_back({p,col,k});}
 // The radius is a physical world-space half-width. Negative width indicates a pixel radius.
 void star(V p,float radius,V col,float lum,float style=0){if(lum>0.0001f)sparks.push_back({{p,radius},{p,lum},{col,style}});}
 void streak(V a,V b,float width,V col,float lum,float taper=0){if(lum>.0001f)sparks.push_back({{a,width},{b,lum},{col,1+taper*.48f}});}
 void puff(V p,V col,float size,float alpha,float random,float age,float kind=0){smoke.push_back({{p,size},{random,age,kind,alpha},{col,0}});}
 void clear(){sparks.clear();smoke.clear();emit.clear();nearby.clear();actors.points.clear();actors.indices.clear();feet={};visibleIndices=UINT32_MAX;parkBeat=-1;}
 void decorate(const Scene& scene,const Settings& cfg,const Lens& lens,float time);
};
inline float daylight(float hour){return smooth(5.2f,7.1f,hour)*(1-smooth(17.f,19.24f,hour));}
inline float sunset(float h){return max(1-smooth(.09f,1.27f,fabsf(h-5.92f)),1-smooth(.08f,1.37f,fabsf(h-18.41f)));}
enum class Sound {Lift,Burst,Crackle,Thunder,Tick,Sizzle,Flute,Bell,Wind,Water,Cicada,Chime,Foot,Wood,Snow,Strike,Rustle,Fuse,Pop};
struct SoundEvent{Sound kind; V p;float volume=1,rate=1;};

