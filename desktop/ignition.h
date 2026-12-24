#pragma once
#include "effects.h"
struct Parcel {
 int serial=0,id=0;
 V at{};
 float yaw=0,scale=1;
 Look look{};
 double born=0,ignited=-1,started=-1;
 float fuseTime=2.51f;
 fx::Art art{};
 int sparks=0,hiss=0,jetBeat=0;
 double vanish=0;
 float burnTimer=0,drip=0;
 bool lit()const{return ignited>=0;}
 bool fired()const{return started>=0;}
 bool paper()const{return id>=E_cracker&&id<=E_dragon;}
 bool fountain()const{return id==E_fountain||id==E_long||id==E_square||id==E_cold;}
 bool wand()const{return id==E_wand;}
 bool tall()const{return id==E_candle||id==E_step||id==E_rocket||id==E_gatling;}
 bool aerial()const{return !paper()&&!fountain()&&!wand();}
 bool panoramic()const{return items[id].group>=4||id==E_cloud||id==E_meteor||id==E_day||id==E_jelly5||id==E_ballet||id==E_rose;}
 float height()const{return paper()?.114f:wand()?.443f:fountain()?.386f:tall()?.632f:.479f;}
 float width()const{return paper()?.423f:wand()?.173f:fountain()?.246f:tall()?.202f:.318f;}
 V pt(float x,float y,float z)const{return at+yawed({x,y,z},yaw);}
 V origin()const{return at+Y*(height()+.022f);}
 V fuse(float t)const;
 V roll(int j)const;
 float beatTime(int i)const{
    if(i>52)return 100.f;
    if(id==E_door)return i<50?i*.054f:2.891f+(i-50)*.466f;
    if(id==E_bless)return i/11*.883f+i%11*.038f;
    if(id==E_lion)return i/4*.294f+i%4*.045f;
    if(id==E_dragon)return i/2*.142f+i%2*.024f;
    if(id==E_roll)return .079f*i-.000311f*i*i;
    return i*.068f;
 }
 int beatIndex(int i)const{
    int k=art.style==1?(i%2?52-i/2:i/2):art.style==2?(i*7)%53:art.style==3?52-i:i;
    if(id==E_dragon)k=k%2?52-k/2:k/2;
    return k;
 }
 void model(Frame& f,double now,bool selected)const;
};
struct Ignition {
 bool active=false,returnThird=true,mouse=false,contact=false,valid=false,covered=false;
 int serial=1,nearest=0,held=0,lastLit=0;
 V candidate{};
 float progress=0,lean=0;
 double fallBack=0;
 vector<Parcel> boxes;
 bool any()const{return !boxes.empty();}
 Parcel* find(int id){for(auto& b:boxes)if(id&&b.serial==id)return &b;return nullptr;}
 bool pushing()const{return mouse&&held;}
 void release(){held=0;mouse=contact=false;progress=0;}
 void clear(){release();boxes.clear();nearest=lastLit=0;fallBack=0;lean=0;covered=false;}
};
