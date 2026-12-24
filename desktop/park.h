#pragma once
#include "core.h"

// In metres. All ledges, steps, flower beds and approach ramps are shared by the
// mesh, spring arm, pedestrian controller and the ember / placement queries.
namespace gardens {
constexpr float edge=40,back=-18,shore=10,landing=78,terrace=107,gate=119;
constexpr float bridge=26.25f,half=3.45f,ramp=6.35f,steps=6.22f,tread=.535f,rise=.155f;
constexpr float pave=1.45f,upper=4.45f,arch=4.8f;
constexpr int bridgeBays=6,stepCount=6;
constexpr float span=(landing-shore)/bridgeBays;
constexpr float bridgeZ(int bay){return shore+bay*span;}
constexpr float bridgeLevel(float z){
 float t=sat((z-shore)/(landing-shore));
 // Nearly level at the ends, continuous curvature across all six spans.
 return pave+3.25f*16*t*t*(1-t)*(1-t);
}
constexpr float courtLevel(float z){return pave+(upper-pave)*smooth(86,99,z);}
inline float floorAt(V p){
 if(p.z>=landing)return courtLevel(p.z);
 if(p.z>shore)return bridgeLevel(p.z);
 if(fabsf(p.x)<ramp&&p.z>=steps)
    return pave-rise*clamp(1+int((p.z-steps)/tread),1,stepCount);
 return pave;
}
inline bool dry(V p){
 float x=fabsf(p.x);
 if(p.z>shore&&p.z<landing)return fabsf(x-bridge)<=half;
 return x<=edge&&p.z>=back&&p.z<=gate&&(p.z<=terrace||x<arch);
}
struct Bed{float x,z,r;bool tree;};
constexpr Bed beds[]={
 {10.65f,-.68f,2.39f,true},{22.25f,-5.77f,2.61f,true},{33.74f,3.06f,2.47f,true},
 {6.82f,-11.47f,2.15f,false},{31.12f,-12.36f,1.99f,true},
 {11.76f,82.46f,2.34f,false},{34.21f,82.64f,2.26f,true},
 {15.3f,102.65f,2.96f,false},{32.43f,102.33f,2.67f,true}
};
struct Post{float x,z;};
constexpr Post posts[]={
 {7.18f,6.84f},{18.5f,7.73f},{37.69f,7.73f},
 {3.86f,-7.14f},{16.12f,-8.64f},{36.42f,-6.1f},
 {6.11f,81.24f},{18.51f,81.24f},{6.45f,102.79f},{22.17f,102.58f},{37.49f,103.52f}
};
constexpr Post seats[]={{15.6f,-1.53f},{26.98f,-1.53f},{12.07f,-11.55f},{18.44f,84.36f}};
constexpr float frontAngle=.183f;
inline void bridgeRails(V from,V& p){
 float x=fabsf(p.x);
 constexpr float room=.49f;
 if(p.z>shore-room&&p.z<landing+room&&fabsf(x-bridge)>half-room){
    if(from.z<=shore-room)p.z=shore-room;
    else if(from.z>=landing+room)p.z=landing+room;
    else p.x=copysignf(clamp(x,bridge-half+room,bridge+half-room),p.x);
 }
 if(p.z>terrace-room&&x>arch-room){
    if(from.z<=terrace-room)p.z=terrace-room;
    else p.x=copysignf(arch-room,p.x);
 }
 if(p.z>steps-.39f&&p.z<=shore&&fabsf(fabsf(p.x)-ramp)<.37f){
    if(from.z<=steps-.39f)p.z=steps-.39f;
    else p.x=copysignf(ramp+(fabsf(from.x)<ramp?-.371f:.371f),p.x);
 }
}
inline V constrain(V from,V p){
 constexpr float space=.31f;
 p.z=clamp(p.z,back+.71f,gate-.68f);p.x=clamp(p.x,-edge+.62f,edge-.62f);
 bridgeRails(from,p);
 float side=p.x<0?-1.f:1.f;
 auto avoid=[&](float x,float z,float r){
    V d{p.x-side*x,0,p.z-z};
    float r2=dot(d,d),total=r+space;
    if(r2>=total*total)return;
    V offset=r2<1e-8f?X*side:d/sqrtf(r2);
    p.x=side*x+offset.x*(total+.001f);p.z=z+offset.z*(total+.001f);
 };
 for(auto b:beds)avoid(b.x,b.z,b.r);
 for(auto h:posts)avoid(h.x,h.z,.265f);
 for(auto s:seats)if(fabsf(fabsf(p.x)-s.x)<1.513f&&fabsf(p.z-s.z)<.72f){
    if(fabsf(from.z-s.z)>=.72f)p.z=s.z+copysignf(.721f,from.z-s.z);
    else p.x=side*(s.x+copysignf(1.514f,fabsf(from.x)-s.x));
 }
 bridgeRails(from,p);p.y=floorAt(p);
 return p;
}
inline bool clearView(V p){
 float x=fabsf(p.x);
 if(p.z<back+.19f||x>edge-.21f||p.z>gate-.27f)return false;
 if(p.z>terrace-.19f&&(x>arch-.31f||p.y>upper+7.04f))return false;
 float deck=floorAt(p);
 if(p.y<deck+.135f)return false;
 if(p.y<deck+1.18f){
    if((fabsf(p.z-shore)<.38f||fabsf(p.z-landing)<.38f)&&fabsf(x-bridge)>half-.39f)return false;
    if(p.z>=shore&&p.z<=landing&&fabsf(fabsf(x-bridge)-half)<.414f)return false;
    if(p.z>steps-.3f&&p.z<shore&&fabsf(x-ramp)<.27f)return false;
    if(fabsf(p.z-terrace)<.42f&&x>arch-.28f)return false;
    for(auto s:seats)if(fabsf(x-s.x)<1.379f&&fabsf(p.z-s.z)<.58f)return false;
 }
 auto touches=[&](float a,float b,float r){return (x-a)*(x-a)+(p.z-b)*(p.z-b)<r*r;};
 for(auto b:beds){
    if(p.y<deck+1.12f&&touches(b.x,b.z,b.r+.14f))return false;
    if(b.tree&&touches(b.x,b.z,p.y>deck+3.5f?b.r+.45f:.48f))return false;
 }
 for(auto post:posts)if(p.y<deck+4.54f&&touches(post.x,post.z,p.y>deck+3.1f?.73f:.34f))return false;
 if(p.z>shore-.5f&&p.z<landing+.5f&&fabsf(fabsf(x-bridge)-half)<.51f&&p.y<deck+3.34f){
    float u=(p.z-shore)/span;
    if(fabsf(u-roundf(u))<.045f)return false;
 }
 return true;
}
}
