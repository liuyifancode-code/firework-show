#pragma once
#include "core.h"

// The footpaths, bridge decks, tour plan, moving boats and scenery use the
// same metre coordinates. Positive Z runs from the market towards the lake.
namespace hetou {
constexpr float paving=1.45f,edge=18,front=34,south=-37,north=484,waterStart=8;
constexpr float firstTower=18,span=14,post=18.85f;
constexpr int towerCount=30;
constexpr float bridges[]={53,179,305,431};
constexpr float quays[]={95,235,389};
constexpr float stageZ=137,treeZ=263,gateZ=-22;
constexpr float gatePost[]={5.7f,12.9f};
constexpr float bridgeWidth(int i){return i==3?5.6f:3.75f;}
constexpr float towerZ(int i){return firstTower+i*span;}
inline int towerAt(float z){return clamp(int(lroundf((z-firstTower)/span)),0,towerCount-1);}
inline int crossing(float z,float inset=0){
 for(int i=0;i<int(std::size(bridges));i++)
    if(fabsf(z-bridges[i])<=bridgeWidth(i)-inset)return i;
 return -1;
}
inline int quay(float z,float inset=0){
 for(int i=0;i<int(std::size(quays));i++)
    if(fabsf(z-quays[i])<=3.75f-inset)return i;
 return -1;
}
inline float deck(int i,float x){
 float top=i==3?6.57f:i==2?5.85f:6.26f;
 float u=sat((fabsf(x)-3.6f)/(edge-3.6f));
 return paving+top*(1-u*u*(3-2*u));
}
inline float floorAt(V p){
 int i=crossing(p.z);
 return i<0?paving:deck(i,p.x);
}
inline bool dry(V p,float gap=0){
 float x=fabsf(p.x);
 if(x>front-gap||p.z<south+gap||p.z>north-gap)return false;
 return x>=edge+gap||p.z<=waterStart-gap||crossing(p.z,gap)>=0||
     (p.x<=-14.3f-gap&&quay(p.z,gap)>=0);
}
inline bool reservedBay(int side,float z){
 return (side>0&&fabsf(z-stageZ)<18)||(side<0&&fabsf(z-treeZ)<18);
}
inline bool stall(int side,int i){
 return i%3!=1&&!reservedBay(side,towerZ(i));
}
// A shell needs a line to the open sky. Use the actual canopies, beams and
// arcade roofs. Ground effects remain available on level sections of the deck.
inline bool openSky(V p,float margin){
 float x=fabsf(p.x),z=p.z;
 auto under=[&](float a,float b,float w,float l){
    return fabsf(x-a)<w+margin&&fabsf(z-b)<l+margin;
 };
 if(under(0,bridges[3],15.3f,6.66f))return false;
 if(under(0,gateZ,13.61f,2.46f)||under(0,gateZ+11.32f,15.05f,8.18f))return false;
 if(x>front-1.83f-margin||z<south+1.81f+margin)return false;
 if(under(24.1f,-14.6f,2.43f,16.07f))return false;
 if(p.x<0){
    if(under(30.65f,treeZ,4.54f,4.53f))return false;
    for(float dock:quays)if(under(17.31f,dock,1.13f,4.27f))return false;
 }else if(under(32,stageZ,4.32f,11.4f))return false;
 int i=towerAt(z);float at=towerZ(i);
 if(under(post,at,3.37f,3.37f))return false;
 if(!reservedBay(p.x<0?-1:1,at)&&under(30.65f,at,i%3==1?2.88f:1.62f,i%3==1?2.88f:2.37f))return false;
 if(i%2==0&&fabsf(at-treeZ)>14&&fabsf(at-stageZ)>13&&x>=post&&x<=front&&
    fabsf(z-at+5*(x-post)/(front-post))<.324f+margin)return false;
 return true;
}
constexpr V coats[]={{.48f,.017f,.021f},{.011f,.071f,.18f},{.344f,.146f,.096f},{.054f,.248f,.249f},
 {.143f,.019f,.067f},{.58f,.247f,.087f},{.72f,.61f,.447f},{.028f,.04f,.061f}};
inline Surface guestCoat(int index){return {coats[index%std::size(coats)],12,.066f,.534f};}
inline bool occupied(V p,float pad){
 float x=fabsf(p.x),z=p.z;
 auto in=[&](float a,float b,float w,float l){return fabsf(x-a)<w+pad&&fabsf(z-b)<l+pad;};
 if(p.x<0&&fabsf(x-17.31f)<.114f+pad)
    for(float q:quays)if(fabsf(fabsf(z-q)-3.442f)<.114f+pad)return true;
 if(fabsf(z-gateZ)<.46f+pad)
    for(float h:gatePost)if(fabsf(x-h)<.46f+pad)return true;
 // Covered market stalls flank the open square.
 if(z<4+pad&&z>-31-pad&&fabsf(x-24)<2.16f+pad)return true;
 int i=towerAt(z);float at=towerZ(i);
 if(in(post,at,1.34f,1.41f))return true;
 if(stall(p.x<0?-1:1,i)){
    if(in(30.65f,at,1.39f,2.41f))return true;
 }else if(!reservedBay(p.x<0?-1:1,at)&&in(30.65f,at,.66f,.66f))return true;
 if(p.x>0&&z>stageZ-9.8f-pad&&z<stageZ+9.8f+pad&&x>28.7f-pad)return true;
 if(p.x<0&&in(30.65f,treeZ,2.5f,2.42f))return true;
 if(crossing(z)>=0&&crossing(z,.48f+pad)<0&&x<edge+.15f+pad)return true;
 // Posts below the upper rooms of the gallery bridge sit at the rail.
 if(fabsf(z-bridges[3])>4.54f-pad&&fabsf(z-bridges[3])<5.25f+pad&&x<edge+pad)return true;
 return false;
}
inline bool walkable(V p){
 return dry(p,.532f)&&!occupied(p,.339f);
}
inline V constrain(V from,V p){
 // Resolve each short motion independently to allow sliding along a wall.
 if(!walkable(p)){
    V q{p.x,0,from.z};
    if(!walkable(q))q={from.x,0,p.z};
    p=walkable(q)?q:from;
 }
 p.y=floorAt(p);return p;
}
inline bool clearView(V p){
 if(fabsf(p.x)>front-.18f||p.z<south+.12f||p.y<.32f)return false;
 if(dry(p)&&p.y<floorAt(p)+.19f)return false;
 if(p.y<8.8f&&occupied(p,.19f))return false;
 if(fabsf(p.z-bridges[3])<6.69f&&fabsf(p.x)<15.44f){
    float dy=p.y-deck(3,p.x);
    if(dy>4.04f||dy>2.94f&&fabsf(p.x)<2.32f&&fabsf(fabsf(p.z-bridges[3])-5.46f)<.41f)return false;
    if(fabsf(fabsf(p.z-bridges[3])-4.94f)<.39f&&fabsf(std::remainder(p.x,3.f))<.46f)return false;
 }
 if(p.y<5.69f&&fabsf(p.x+17.31f)<.542f&&quay(p.z)>-1&&p.y>4.168f)return false;
 float x=fabsf(p.x);
 if(p.y>3.56f&&fabsf(x-post)<3.01f&&fabsf(p.z-towerZ(towerAt(p.z)))<3.11f)return false;
 if(p.y<2.76f&&((fabsf(x-edge)<.39f&&p.z>waterStart&&crossing(p.z)<0&&(p.x>0||quay(p.z)<0))||
     (x<edge&&fabsf(p.z-waterStart)<.451f)))return false;
 return true;
}
struct Stop{const wchar_t* name; const wchar_t* note; float x,z,yaw,pitch;};
constexpr Stop stops[]={
 {L"南门 · 水上市集",L"穿过牌楼，逛小吃摊",0,-34,0,.23f},
 {L"灯火长河",L"沿中轴看灯楼和红桥",0,2.83f,0,.107f},
 {L"怀远桥",L"红色拱桥，登高望湖",0,53,0,.051f},
 {L"盛世码头",L"乘画舫，穿桥看两岸",-16.5f,95,1.22f,.064f},
 {L"戏楼广场",L"看戏楼与水上铁花",21.7f,137,pi*.5f,.28f},
 {L"灯树 · 中码头",L"左岸泛舟，沿街看灯",-16.5f,235,1.12f,.035f},
 {L"祈福树",L"树下有蓝色流萤",-21.9f,263,-pi*.5f,.357f},
 {L"东市老街",L"砖楼、牌匾与灯笼巷",25,334,0,.061f},
 {L"湖口码头",L"沿运河穿过金檐廊桥",-16.5f,389,.89f,.113f},
 {L"金檐廊桥",L"过桥看灯塔和湖心岛",-11.8f,431,pi*.5f,.224f},
 {L"惠丰湖",L"近看旋转的摩天轮",-23.6f,474,.431f,.526f}
};
constexpr float cruise=5.8f,turnRadius=4.15f,endA=26,endB=467;
struct Boat{V p;float yaw;};
inline Boat course(double distance,float t){
 constexpr float run=endB-endA,arc=pi*turnRadius;
 float d=float(fmod(distance,2.*(run+arc)));
 float x,z,yaw;
 if(d<run){x=-turnRadius;z=endA+d;yaw=0;}
 else if((d-=run)<arc){yaw=d/turnRadius;x=-turnRadius*cosf(yaw);z=endB+turnRadius*sinf(yaw);}
 else if((d-=arc)<run){x=turnRadius;z=endB-d;yaw=pi;}
 else{yaw=pi+(d-run)/turnRadius;x=-turnRadius*cosf(yaw);z=endA+turnRadius*sinf(yaw);}
 return {{x,.975f+.037f*sinf(t*1.89f+d*.031f),z},yaw};
}
inline Boat tour(int dock,double sec,float t){
 double meters=sec*cruise;
 auto b=course(quays[dock]-endA+meters,t);
 float u=sat(float(meters)/26.f);
 b.p.x-=(12.45f-turnRadius)*(1-u*u*(3-2*u));
 b.yaw+=atanf((12.45f-turnRadius)*6*u*(1-u)/26);
 return b;
}
void animate(Frame& frame,const Settings& settings,const Lens& cam,float time,int dock,double travel);
inline V landing(int dock){return {-16.5f,paving,quays[dock]};}
inline int nearestDock(float z){
 int best=0;
 for(int i=1;i<int(std::size(quays));i++)
    if(fabsf(z-quays[i])<fabsf(z-quays[best]))best=i;
 return best;
}
}
