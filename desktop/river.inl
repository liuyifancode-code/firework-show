#include "riverbank.h"
namespace {
const Surface limeStone{{1.62f,1.667f,1.76f},3,.029f,.475f},slate{{.914f,1.009f,1.12f},6,.037f,.184f};
void riverRail(Geo& g,V u,V v,bool carved=true){
 float span=len(v-u);
 V dir=(v-u)/span,out=cross(dir,Y);
 int count=max(1,int(span/2.38f+.71f));
 for(int i=0;i<=count;i++){
    V a=lerp(u,v,float(i)/count),b=lerp(u,v,float(i+1)/count);
    auto cap=[&](V p,float w,float y,float h,Surface m){g.box(p+Y*y,{w,h,w},m,0,.71f);};
    cap(a,.276f,.142f,.277f,limeStone.tint(.72f));cap(a,.205f,.56f,.65f,limeStone);
    cap(a,.236f,.837f,.046f,brass);cap(a,.288f,.904f,.094f,limeStone);
    g.pole(a+Y*.95f,a+Y*1.054f,.169f,limeStone,8,.062f);
    if(i==count)break;
    g.timber(a+Y*.702f,b+Y*.702f,.156f,.149f,limeStone);
    g.timber(a+Y*.782f,b+Y*.782f,.186f,.033f,brass);
    g.timber(a+Y*.186f,b+Y*.186f,.12f,.143f,granite);
    int n=carved?5:3;
    float step=span/count/n;
    for(int k=0;k<n;k++){
       V p=lerp(a,b,(k+.5f)/n)+Y*.443f;
       V h=Y*.205f,w=dir*(step*.49f);
       if(carved){
          for(float s:{-1.f,1.f}){
             g.timber(p+h*s,p+w,.071f,.058f,limeStone);
             g.timber(p+h*s,p-w,.071f,.058f,limeStone);
          }
          g.pole(p-out*.048f,p+out*.048f,.049f,gold,6);
       }else g.timber(p-h,p+h,.09f,.109f,limeStone);
    }
    if(carved){
       g.timber(a+Y*.105f-out*.082f,b+Y*.105f-out*.082f,.029f,.034f,lit(Amber,1.62f));
    }
 }
}
void lanternStandard(Scene& sc,V p,float side,bool detailed){
 Geo& g=sc.mesh;
 g.box(p+Y*.153f,{.74f,.302f,.74f},granite,0,.89f);
 g.box(p+Y*.366f,{.61f,.124f,.61f},limeStone);
 g.pole(p+Y*.403f,p+Y*4.691f,.136f,lacquer,12,.088f);
 for(float t:{.476f,.636f,3.423f,4.206f,4.295f,4.479f})
    g.pole(p+Y*t,p+Y*(t+.057f),t<=1?.173f:.119f,brass,12);
 V root=p+Y*4.236f,arm=X*(-side);
 for(float s:{1.f,-1.f}){
    V tip=root+arm*(s*.97f);
    g.timber(root,tip,.116f,.17f,lacquer);
    g.timber(root+Y*.105f,tip+Y*.105f,.128f,.039f,brass);
    g.timber(root-Y*.52f,root+arm*(s*.69f),.078f,.088f,lacquer);
    g.timber(tip-arm*(s*.102f),tip+arm*(s*.156f)+Y*.134f,.114f,.121f,gold);
    V hook=tip-arm*(s*.121f);
    V bulb=hook-Y*(s>0?.905f:1.245f);
    g.pole(hook,bulb,.012f,brass,5);
    silk(g,bulb,s>0?.417f:.304f,detailed);
    sc.points.push_back({bulb,{1,.084f,.023f},1.12f});
    sc.lamps.push_back({bulb,{1,.138f,.039f},4.15f});
 }
 g.pole(p+Y*4.566f,p+Y*4.745f,.142f,brass,8,.031f);
 g.pearl(p+Y*4.722f,{.073f,.118f,.073f},gold,9,6);
 V port=p+Y*.616f;
 g.pole(port-Y*.061f,port+Y*.14f,.176f,lit(Pearl,2.22f),8);
 sc.lamps.push_back({port-Z*.245f,Pearl,2.044f});
}
void paperChain(Scene& sc,V a,V b,int count,float sag){
 auto& g=sc.mesh;
 g.rope(a,b,sag,.012f,iron,28);
 for(int i=0;i<count;i++){
    float t=(i+.5f)/count;
    V hook=lerp(a,b,t)-Y*(sag*4*t*(1-t));
    V p=hook-Y*(i%2?.322f:.441f);
    g.pole(hook,p,.006f,iron,4);
    if(i%2)bulb(g,p,.053f,Pearl,3.96f);
    else{
       silk(g,p,.235f,false);
       g.pole(p-Y*.237f,p-Y*.347f,.039f,brass,6);
       g.pole(p-Y*.315f,p-Y*.544f,.037f,vermilion,6,.019f);
    }
    sc.points.push_back({p,i%2?Pearl:Red,i%2?.198f:.47f});
 }
}
#include "market.inl"
// Festive street behind the spectator promenade. The open centre frames the tower up the hill.
void riversideShop(Scene& sc,V p,int floors,u32 seed,int flag){
 auto& g=sc.mesh;Rng rnd{seed};
 auto point=[&](float x,float y,float z){return p+V{x,y,z};};
 constexpr float w=4.88f;
 Surface wood=lacquer.tint(.494f+rnd.f()*.5f);
 shopFront(sc,p,wood,flag,seed);
 for(int i=0;i<floors;i++){
    float y=i*3.69f;
    g.box(point(0,y+1.703f,-3.62f),{w*2,3.46f,7.23f},ivory.tint(.41f+.46f*rnd.f()),0,1.741f);
    for(int k=-3;k<=3;k++){
       V s=point(k*1.301f,y+.512f,.03f);
       V hue=lerp(Pearl,Amber,rnd.f());
       float power=rnd.f()<.29f?.034f:rnd.range(.363f,1.477f);
       power*=i?.646f:.573f;
       g.box(s+Y*.896f,{1.16f,1.796f,.048f},lit(hue,power));
       for(float dx:{-.603f,-.224f,.224f,.603f})
          g.box(s+Y*.884f+X*dx+Z*.034f,{.046f,1.8f,.044f},wood);
       for(float dy:{.01f,.375f,1.284f,1.806f})
          g.box(s+Y*dy+Z*.074f,{1.253f,.055f,.051f},wood);
    }
    for(int j:{-1,1}){
       V r=point(j*4.49f,y,1.021f);
       g.pole(r,r+Y*3.361f,.124f,wood,10);
       g.pole(r,r+Y*.498f,.19f,granite,8,.14f);
       g.timber(r+Y*2.41f,r+Y*3.115f-X*(j*.924f),.201f,.188f,wood);
       if(!i){
          V q=r+Y*2.349f+Z*.743f;
          g.pole(q,q+Y*.9f,.018f,iron,5);
          silk(g,q,.363f,false);
          sc.points.push_back({q,Red,.86f});
       }
    }
    V mid=point(0,y+3.173f,1.101f);
    g.box(mid,{w*2,.304f,.32f},wood);
    g.box(mid-Y*.17f,{w*2,.052f,.386f},brass);
    for(int j=-14;j<=14;j++){
       float x=j*w/14.f;
       float curl=.417f*powf(abs(x/w),4.f);
       V a=point(x,y+3.321f+curl,2.19f);
       V b=point(x,y+3.98f,-.47f);
       g.timber(a,b,.369f,.096f,j%2?roof:tile);
       g.pole(a,b,.061f,roof,5);
       if(j<14){
          V c=point(x+w/14.f,y+3.321f+.417f*powf(abs((x+w/14.f)/w),4.f),2.19f);
          g.timber(a,c,.176f,.192f,wood);
          g.timber(a+Z*.09f,c+Z*.09f,.051f,.041f,lit(Amber,.95f));
       }
    }
    if(i+1==floors){
       V a=point(-w-.217f,y+3.96f,-.56f),b=point(w+.217f,y+3.96f,-.56f);
       g.timber(a,b,.34f,.367f,roof);g.timber(a+Y*.19f,b+Y*.19f,.171f,.08f,tile);
    }
 }
}
}
namespace {
// Wrapped layers keep the silhouettes and their reflections continuous during a full turn.
void mountainRing(Geo& g,float radius,float summit,int band,Rng& rng){
 // Closed rings with shared vertices, macro ridges and finer gullies. Smooth normals
 // keep reflected hills continuous while moving around the jetty at sunrise.
 constexpr int segments=1152,levels=9;
 float seed=1.721f*band;
 auto node=[&](int i,int j){
    i=(i+segments)%segments;
    float a=tau*i/segments,v=sat(j*1.f/levels);
    float h=.836f+.187f*sinf(9*a+.433f*band)+.154f*cosf(4*a+seed)+.11f*sinf(19*a+band)
        +.045f*cosf(53*a+seed)+.021f*sinf(119*a+seed)+.037f*unit(i+2112*band);
    float channel=sin(16*a+seed+2.16f*v+.33f*cosf(a*31+seed-2*v));
    float wrinkle=.63f*cosf(a*43-v*1.7f)+.37f*cosf(a*76-2*v+band);
    float depth=.814f+.033f*sinf(9*a+v+band)+.184f*v+.044f*channel+.013f*wrinkle;
    float y=summit*h*(1-.372f*powf(fabsf(cosf(a)),6.f));
    float altitude=v+.095f*sinf(pi*v)*(-.42f*channel+wrinkle);
    return V{sinf(a)*radius*depth,-1.7f+altitude*y,cosf(a)*radius*depth};
 };
 V green{.046f+.015f*band,.099f+.014f*band,.064f+.024f*band};
 for(int i=0;i<=segments;i++)for(int j=0;j<=levels;j++){
    float v=j*1.f/levels;
    V p=node(i,j);
    V tangent=node(i+2,j)-node(i-2,j),up=node(i,j+1)-node(i,j-1);
    V n=norm(cross(up,tangent));
    float east=.76f+.27f*sinf(p.x*.093f)*cosf(p.z*.082f);
    V tint=green*(.64f+.33f*v+.15f*east);
    u32 corner=(u32)g.points.size();
    g.points.push_back({p,n,tint,{i*1.f/segments,v},20,.0f,.96f,.68f+.29f*v,0});
    if(i&&j){
       u32 k=corner-levels-1;
       g.indices.insert(g.indices.end(),{k-1,k,corner,corner,k-1,corner-1});
    }
 }
 if(band>1)return;
 for(int i=0;i<segments;i++){
    V v0=node(i,levels),v1=node(i+1,levels);
    for(int j=0;j<3;j++){
       V p=lerp(v0,v1,(j+rng.f())/3.f);
       float high=rng.range(1.087f,3.817f);
       V n=norm(-p+Y*173.f);
       V side=norm(cross(p,Y))*(high*rng.range(.29f,.52f));
       p+=n*.093f-Y*high*.31f;
       Surface canopy{green*(.41f+.31f*rng.f()),17,0,.84f,0,.84f};
       g.sheet(p-side+Y*high,p+side+Y*high,p+side,p-side,canopy,1,1,n);
    }
 }
}
void stagingShore(Scene& sc,Rng& rng){
 auto& g=sc.mesh;
 // The quays and signal lamps are intentionally subdued so the launch flashes can light them.
 for(int j=-9;j<=9;j++){
    float x=j*16.42f;
    V base{x,.197f,226.9f+fabsf(x)*.061f};
    g.box(base,{16.07f,.64f,5.81f},iron);
    for(int k=0;k<8;k++){
       V q=base+X*(k*1.924f-6.747f)+Y*.437f;
       g.box(q,{1.558f,.336f,2.04f},tile);
       g.box(q+Y*.216f,{1.22f,.137f,1.59f},iron);
    }
    V pin=base-Z*2.67f+Y*.537f;
    auto color=j%3?Red:Amber;
    if(j%2==0){
       bulb(g,pin,.226f,color,2.26f);sc.points.push_back({pin,color,1.216f});
    }
 }
 for(int j=0;j<8;j++){
    float s=j%2?1.f:-1.f;
    V p={s*(97+29.f*(j/2)),.22f,192-19.f*(j/2)};
    g.pole(p-Y*.37f,p+Y*.347f,.47f,vermilion,8,.33f);
    g.pole(p+Y*.347f,p+Y*1.174f,.091f,iron,6);
    auto tint=s>0?Jade:Red;bulb(g,p+Y*1.18f,.15f,tint,2.37f);
    sc.points.push_back({p+Y*1.18f,tint,.98f});
 }
 for(int j=0;j<6;j++){
    float side=j%2?1.f:-1.f;
    V p={side*(217+(j/2)*29.f),-.59f,258-(j/2)*64.f};
    g.pearl(p,{68.6f,4.016f,52.2f},fir,17,5);
    for(int i=0;i<22;i++){
       float theta=rng.f()*tau;
       V village=p+V{41*cosf(theta),2.68f,33*sinf(theta)};
       float h=rng.range(2.5f,6.18f),w=rng.range(3.431f,7.09f);
       g.box(village+Y*h*.5f,{w,h,w},ivory.tint(.227f+.41f*rng.f()));
       g.box(village+Y*h,{w*1.09f,.407f,w*1.09f},roof);
       for(int k=0;k<3;k++){
          V pane=village+X*((k-1)*w*.268f)+Y*(h*.62f)-Z*(w*.5f+.05f);
          g.box(pane,{w*.152f,1.034f,.142f},lit(lerp(Amber,Silver,rng.f()*.83f),rng.range(.27f,1.89f)));
       }
    }
 }
 V town={-231,2.94f,199};pagoda(sc,town,4.28f,5,pi*.218f);
 pagoda(sc,{242,2.64f,157},4.08f,3,.65f);
}
}
void Scene::river(){
 using namespace bank;
 auto& g=mesh;Rng rng{20261222};
 float width=(edge+3)*2;
 g.box({0,paving-.967f,(rear+rim-7)*.5f},{width,1.925f,rim-rear+7},granite.tint(.492f));
 // Staggered polished stone. Separate slabs preserve sub-centimetre seams and varied roughness.
 for(int j=0;j<22;j++){
    const float u=2.368f,v=1.28f;
    float z=rim-(j+.5f)*v;
    for(int i=-24;i<=24;i++){
       float x=(i+.5f*(j%2))*u;
       auto rock=slate.tint(rng.range(.87f,1.122f));
       rock.rough=rng.range(.162f,.263f);
       g.box({x,paving-.029f,z},{u-.011f,.058f,v-.009f},rock,0,2.643f);
    }
 }
 for(float x:{-4.76f,-4.601f,4.601f,4.76f})g.box({x,paving+.002f,-4.77f},{.044f,.006f,27.188f},brass);
 for(float side:{-1.f,1.f}){
    V start{side*half,paving,rim-.054f};
    V end{side*edge,paving,rim-.054f};
    riverRail(g,start,end);
    riverRail(g,end,{side*edge,paving,rear},false);
    g.timber(start-Y*.067f,end-Y*.067f,.426f,.171f,granite);
    for(int k=0;k<steps;k++){
       V p{0,paving-(k+1)*riser,rim+(k+.5f)*step};
       if(side>0){
          g.box(p-Y*.168f,{half*2,.336f,step+.003f},granite,0,.932f);
          g.box(p+Z*(step*.5f)-Y*.041f,{half*1.935f,.037f,.019f},lit(Pearl,.672f));
       }
       V q=p+X*(half*side);
       g.box(q+Y*.145f,{.353f,.92f,step+.006f},limeStone,0,.681f);
       g.box(q+Y*.626f,{.391f,.066f,step+.006f},brass);
    }
    V a={side*half,level(jetty),rim+step*steps},b={side*half,level(jetty),jetty};
    g.timber(a+Y*.361f,b+Y*.361f,.259f,.731f,limeStone);
    g.timber(a+Y*.729f,b+Y*.729f,.287f,.042f,brass);
    g.box(b+Y*.31f,{.456f,.733f,.456f},granite);
    g.box(b+Y*.756f,{.317f,.29f,.317f},lit(Amber,2.36f));
    g.box(b+Y*.935f,{.464f,.091f,.463f},roof);
    this->lamps.push_back({b+Y*.878f-X*(side*.21f),Amber,1.663f});
    for(float x:posts)lanternStandard(*this,{side*x,paving,postZ},side,x<10);
    for(float x:seats)bench(g,{side*x,paving,seatZ});
    for(float x:bank::lamps){
       V a={side*x,paving,lanternZ},b=a+Y*5.69f;
       g.pole(a,b,.147f,lacquer,12,.097f);
       g.pole(a,a+Y*.54f,.231f,granite,8,.177f);
       for(float h:{.514f,4.71f,5.21f,5.551f})ring(g,a+Y*h,.165f,.068f,brass);
       g.pearl(b,{.131f,.19f,.131f},gold,12,6);
       if(x>6||side>0)paperChain(*this,b,b-X*(side*10.10f),13,.728f);
       this->lamps.push_back({b-Y*.83f,{1,.174f,.043f},7.33f});
    }
 }
 float limit=rim+step*steps;
 g.box({0,level(jetty)-.53f,(limit+jetty)*.5f},{half*2,1.06f,jetty-limit+.012f},granite,0,1.97f);
 for(int i=-3;i<=3;i++)g.box({i*.978f,level(jetty)-.038f,jetty+.02f},{.513f,.029f,.037f},lit(Amber,1.49f));
 for(float sign:{-1.f,1.f}){
    for(int i=0;i<5;i++){
       V p={sign*(10.32f+i*10.055f),paving,rear-1.769f};
       int index=sign>0?i:5-i;
       riversideShop(*this,p,1+rng.pick(3),rng.next(),65+index);
    }
    for(int j=0;j<10;j++)tree(g,{sign*(55.31f+rng.f()*4),.46f,7.34f-j*3.53f},rng.range(6.35f,13.f),354+j,false);
 }
 // Low stone wall along the inland trail and a tower above the alley.
 g.box({0,1.966f,rear-.433f},{11.63f,1.146f,.814f},granite,0,1.64f);
 g.box({0,2.576f,rear-.433f},{11.9f,.091f,.912f},limeStone);
 for(float side:{-1.f,1.f}){
    g.box({side*30.11f,1.56f,rear-.128f},{48.91f,.24f,.373f},granite,0,1.64f);
    g.box({side*30.11f,1.706f,rear-.128f},{48.91f,.063f,.42f},limeStone);
    for(int n=0;n<11;n++){
       V stop{side*(6.02f+n*4.68f),paving,rear-.121f};
       g.pole(stop,stop+Y*.78f,.131f,lacquer,8,.104f);
       g.pole(stop+Y*.769f,stop+Y*.839f,.117f,brass,8);
       if(n<10)g.rope(stop+Y*.661f,stop+Y*.661f+X*(side*4.68f),.218f,.026f,vermilion,13);
    }
 }
 nearCount=(u32)g.indices.size();
 g.box({0,.379f,-47.3f},{136,1.98f,55.86f},fir);
 for(float s:{-1.f,1.f})for(int k=0;k<6;k++)tree(g,{s*(5.4f+rng.f()*6),.95f,-28-k*5.2f},rng.range(5.f,12.f),664+k,false);
 pagoda(*this,{0,1.34f,-53},5.18f,6,pi*.126f);
 mountainRing(g,362,33,0,rng);
 mountainRing(g,526,72,1,rng);
 mountainRing(g,861,142,2,rng);
 stagingShore(*this,rng);
}

