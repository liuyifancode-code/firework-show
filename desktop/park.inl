// Shanghai garden. Everything, including the castle silhouette, is generated
// in 3D. Surface decoration comes from the original atlas in tools/.
#include "park.h"
namespace gardens {
constexpr Surface peachStone{{.893f,.536f,.414f},21,.014f,.63f};
constexpr Surface roseStone{{.733f,.377f,.311f},21,.017f,.56f};
constexpr Surface lilac{{.62f,.415f,.492f},21,.018f,.61f};
constexpr Surface calcite{{.96f,.811f,.634f},23,.038f,.37f};
constexpr Surface midnight{{.036f,.116f,.268f},22,.355f,.297f};
constexpr Surface seaTile{{.047f,.228f,.324f},22,.27f,.354f};
constexpr Surface bronze{{.067f,.124f,.149f},24,.581f,.261f};
constexpr Surface paved{{.61f,.379f,.293f},25,.072f,.339f};
constexpr Surface marble{{.784f,.646f,.52f},25,.053f,.31f};
constexpr Surface cloth{{.72f,.033f,.093f},26,.074f,.47f};
constexpr Surface gilt{{1,.564f,.105f},27,.725f,.218f};
constexpr Surface rockface{{.351f,.274f,.256f},29,.032f,.67f};
constexpr Surface recess{{.098f,.036f,.062f},0,.083f,.553f};
constexpr Surface floorGold{{.883f,.473f,.179f},0,.69f,.241f,.062f};
constexpr Surface lightHoney{{1,.493f,.163f},0,.01f,.47f,2.85f};
constexpr Surface lightOpal{{.963f,.728f,.41f},0,.01f,.39f,2.67f};
constexpr V champagne{1,.601f,.226f},blush{1,.151f,.284f},aqua{.077f,.531f,1};
constexpr float Zc=130;
inline Surface art(int slot,float glow=0,float k=1,float metal=.03f){
 return {White*k,float(30+slot),metal,.472f,glow};
}
inline void panel(Geo& g,V p,V right,V up,Surface m){
 g.sheet(p-right-up,p+right-up,p+right+up,p-right+up,m);
}
inline void block(Geo& g,float x,float y,float z,float w,float h,float d,Surface m){
 g.box({x,y+h*.5f,z},{w,h,d},m);
}
// A lathed section without hidden caps between adjacent mouldings.
void taper(Geo& g,V p,float r,float h,float top,Surface m,int segments=20,bool flat=false){
 V last=X;float slope=(r-top)/h;
 for(int i=1;i<=segments;i++){
    V next=polar(tau*i/segments);
    V a=norm(last+Y*slope),b=norm(next+Y*slope);
    if(flat)a=b=norm(a+b);
    g.quad(p+last*r,p+next*r,p+next*top+Y*h,p+last*top+Y*h,a,b,b,a,m,
           float(i-1)/segments,0,float(i)/segments,h);
    last=next;
 }
}
void rim(Geo& g,V p,float r,float h,Surface m,int seg=20){
 g.pole(p-Y*(h*.5f),p+Y*(h*.5f),r,m,seg);
}
void wheel(Geo& g,V p,float radius,float w,Surface m,int n=32){
 for(int i=0;i<n;i++){
    float a=tau*i/n,b=tau*(i+1)/n;
    auto x=X*cosf(a)+Y*sinf(a),y=X*cosf(b)+Y*sinf(b);
    g.sheet(p+x*(radius-w),p+x*radius,p+y*radius,p+y*(radius-w),m);
 }
}
void edgeStar(Geo& g,V p,V side,float radius,int n,Surface m){
 auto point=[&](int i){
    float a=i*pi/n;
    return p+(side*sinf(a)+Y*cosf(a))*(radius*(i%2?.376f:1.f));
 };
 for(int i=0;i<n*2;i++)g.tri(p+cross(side,Y)*(.188f*radius),point(i),point(i+1),m.tint(i%2?.79f:1.f));
}
void frieze(Geo& g,V p,float w,float d,float h,Surface m){
 g.box(p,{w,h,d},m);
 g.box(p+Y*(h*.591f),{w+.26f,h*.34f,d+.26f},m);
 g.box(p-Y*(h*.68f),{w-.08f,h*.286f,d-.08f},gilt);
}
// Radius, height and width refer to the whole opening, including the voussoirs.
void archTrim(Geo& g,V base,V right,float width,float height,float border,Surface mat,int n=12){
 float radius=width*.5f;
 V start=base+Y*(height-radius);
 for(int i=0;i<n;i++){
    auto at=[&](int j){return right*cosf(pi*j/n)+Y*sinf(pi*j/n);};
    V u=at(i),v=at(i+1);
    g.sheet(start+u*(radius-border),start+v*(radius-border),start+v*radius,start+u*radius,mat.tint(i%3?.998f:.92f));
 }
 for(float s:{-1.f,1.f}){
    V o=right*s;
    g.sheet(base+o*(radius-border),base+o*radius,start+o*radius,start+o*(radius-border),mat);
 }
}
void window(Geo& g,V p,V dir,float width,float height,float glow,bool detailed=false){
 auto right=cross(dir,Y);float w=width*.5f;
 // Intrados and sill are separate surfaces, so a window catches light in profile.
 archTrim(g,p, right,width*1.18f,height+.084f*width,.162f*width,calcite,detailed?14:8);
 panel(g,p+Y*(height*.5f)+dir*.012f,right*w,Y*(height*.5f),art(12,glow*.624f));
 g.timber(p-right*(w*1.25f),p+right*(w*1.25f),width*.27f,.145f*width,calcite);
 if(!detailed)return;
 archTrim(g,p+dir*.023f,right,width,height,.04f*width,gilt,12);
 for(float side:{-1.f,1.f}){
    V pos=p+right*(width*.542f*side);
    g.pole(pos,pos+Y*(height-w),width*.065f,calcite,6);
    rim(g,pos+Y*(height-w),width*.101f,width*.117f,gilt,6);
 }
 g.box(p+Y*(height+.044f*width),V{.135f,.221f,.126f}*width,gilt);
}
void crest(Geo& g,V p,float radius,bool clock){
 // Keep the center unobstructed for the moving hands and stained glass.
 g.pole(p+Z*.17f,p+Z*.018f,radius*.996f,bronze,40);
 panel(g,p-Z*.018f,X*radius,Y*radius,art(clock?9:8,clock?.965f:1.27f));
 wheel(g,p-Z*.026f,radius*1.046f,radius*.095f,gilt,56);
 wheel(g,p-Z*.03f,radius*1.156f,radius*.113f,calcite,56);
 for(int j=0;j<24;j++){
    float a=j*tau/24;
    V n=X*sinf(a)+Y*cosf(a);
    g.tri(p-Z*.07f+n*(radius*(j%3?1.236f:1.343f)),p+(n*1.121f+cross(n,Z)*.081f)*radius,p+(n*1.121f-cross(n,Z)*.081f)*radius,gilt);
 }
}
void pennant(Geo& g,V top,float k,Surface paint){
 // Segmented cloth and a swallowtail, animated about the flagpole in the vertex shader.
 auto corner=[&](float u,float v){return top+V{u*1.77f,-.72f*(1-v)+.094f*sinf(u*5),.062f*sinf(u*9)}*k;};
 for(int i=0;i<8;i++){
    float u=i/8.f,v=u+.125f;
    g.quad(corner(u,0),corner(v,0),corner(v,1),corner(u,1),Z,Z,Z,Z,paint,u,0,v,1);
 }
}
void crown(Geo& g,V p,float r,float h,bool flag,bool flower){
 g.pole(p,p+Y*h,r*.057f,gilt,8,.014f);
 g.pearl(p+Y*(.168f*h),V{.127f,.151f,.127f}*r,gilt,9,6);
 if(flower){
    V o=p+Y*(.451f*h);
    for(int j=0;j<10;j++){
       V direction=polar(j*tau/10);
       V side=cross(direction,Y);
       g.tri(o-Y*r*.34f,o+direction*r*.344f+side*r*.132f,o+direction*r*.396f+Y*r*.258f,gilt);
       g.tri(o-Y*r*.34f,o+direction*r*.396f+Y*r*.258f,o+direction*r*.344f-side*r*.132f,gilt);
    }
    for(int i=0;i<2;i++)edgeStar(g,p+Y*(.874f*h),i?Z:X,.287f*r,8,gilt);
 }
 if(flag)pennant(g,p+Y*(h*.936f),clamp(r*.692f,.65f,2.21f),cloth);
 g.pearl(p+Y*h,White*(.078f*r),lightHoney,7,4);
}
void tent(Geo& g,V p,float r,float h,Surface m,bool high,bool flag,bool flower=false){
 const int sides=high?20:10;
 const float k=r*.026f;
 taper(g,p-Y*(1.43f*k),r*.931f,1.63f*k,r*1.02f,calcite,sides);
 rim(g,p,r*1.028f,k*1.08f,gilt,sides);
 float levels[]={0,.067f,.234f,.512f,.794f,1},widths[]={1.01f,.834f,.654f,.392f,.166f,.046f};
 V prev=p;
 for(int i=1;i<6;i++){
    V next=p+Y*(h*levels[i]);
    float a=widths[i-1]*r,b=widths[i]*r;
    taper(g,prev,a,next.y-prev.y,b,i==5?gilt:m,sides,true);
    if(i==1||i==3||high&&i==2)rim(g,next,b+.63f*k,.77f*k,gilt,sides);
    if(high)for(int j=0;j<10;j++){
       V d=polar(j*tau/10);
       g.pole(prev+d*a,next+d*b,k*.294f,gilt,4);
    }
    prev=next;
 }
 if(high)for(int j=0;j<8;j++){
    V d=polar(j*tau/8),pos=p+d*r*.865f+Y*(h*.06f);
    g.pole(pos-Y*(r*.111f),pos+Y*(h*.122f),r*.113f,calcite,8);
    panel(g,pos+Y*(h*.074f)+d*r*.112f,cross(d,Y)*r*.073f,Y*(h*.046f),art(12,1.27f));
    taper(g,pos+Y*(h*.12f),r*.168f,h*.121f,.01f,m,8,true);
 }
 crown(g,p+Y*h,r,h*(flower?.381f:flag?.346f:.224f),flag,flower);
}

void tower(Geo& g,float x,float z,float base,float r,float floor,float cap,Surface body,Surface top,int shape){
 V p{x,base,z};float h=floor-base;int n=r>2.3f?20:12;
 float neck=max(.27f,min(1.f,r/3.1f));
 float gallery=neck*4.37f;
 if(base>6){
    taper(g,p-Y*(r*1.78f),r*.16f,r*.87f,r*.64f,calcite,n);
    taper(g,p-Y*(r*.91f),r*.64f,r*.91f,r,body,n);
    rim(g,p-Y*r*.74f,r*.786f,r*.083f,gilt,n);
 }
 taper(g,p,r,h-gallery,r*.919f,body,n);
 if(base<6){
    taper(g,p,r*1.14f,r*.86f,r*1.021f,rockface,n);
    rim(g,p+Y*(r*.91f),r*1.05f,.245f,calcite,n);
 }
 for(float q:{.34f,.707f}){
    V o=p+Y*((h-gallery)*q);float w=r*(1.028f-.08f*q);
    rim(g,o,w,.19f*neck,calcite,n);rim(g,o+Y*(.176f*neck),w*.997f,.08f*neck,gilt,n);
 }
 int bays=r>3.4f?10:8;
 for(int j=0;j<bays;j++){
    V d=polar(-pi*.5f+tau*j/bays);
    if(d.z>.41f)continue;
    float w=r*.316f;
    if(h-gallery>5){
       float y=(h-gallery)*.434f;
       window(g,p+d*(r*.981f)+Y*y,d,w,w*2.63f,.57f+1.38f*unit(j*61+int(z)));
       if(h-gallery>12)window(g,p+d*(r*.95f)+Y*((h-gallery)*.771f),d,w,w*2.03f,1.22f);
    }
    if(r>2.f&&h-gallery>6.4f){
       V lane=polar(-pi*.5f+tau*(j+.5f)/bays);
       g.pole(p+lane*r,p+lane*(r*.928f)+Y*(h-gallery),.097f*neck,calcite,5);
    }
 }
 V shoulder=p+Y*(h-gallery);
 taper(g,shoulder-Y*neck*.43f,r*.937f,.71f*neck,r*1.126f,calcite,n);
 rim(g,shoulder+Y*neck*.34f,r*1.117f,.162f*neck,gilt,n);
 taper(g,shoulder+Y*neck*.375f,r*1.068f,gallery,r*1.042f,shape==1?lilac:body,n);
 for(int j=0;j<bays;j++){
    V d=polar(-pi*.5f+tau*j/bays);
    if(d.z>.53f)continue;
    float width=min(r*.436f,neck*1.48f);
    V spot=shoulder+d*(r*1.076f)+Y*(neck*.83f);
    window(g,spot,d,width,2.76f*neck,.94f+unit(6*j)*1.43f,r>2.08f);
    V ledge=spot-Y*neck*.48f;
    if(r>2.11f){
       g.pole(ledge-d*(r*.16f),ledge+Y*(.79f*neck)-d*(r*.16f),width*.52f,calcite,8,width*.73f);
       rim(g,ledge+Y*(.81f*neck)-d*(r*.16f),width*.78f,.096f*neck,gilt,8);
    }
 }
 V eave=p+Y*h;
 rim(g,eave-Y*(.36f*neck),r*1.128f,neck*.23f,calcite,n);
 if(shape==2){
    // Octagonal lantern with a second, smaller blue roof and its own lookout.
    taper(g,eave,r*1.27f,cap*.236f,r*.666f,top,12,true);
    rim(g,eave,r*1.277f,neck*.183f,gilt,12);
    eave+=Y*(cap*.236f);
    g.pole(eave,eave+Y*cap*.258f,r*.664f,calcite,12);
    for(int j=0;j<8;j++){
       auto d=polar(tau*j/8);
       window(g,eave+d*(r*.673f)+Y*.24f,d,r*.316f,cap*.21f,1.476f);
    }
    rim(g,eave,r*.716f,neck*.19f,gilt,12);
    tent(g,eave+Y*(cap*.258f),r*.844f,cap*.59f,top,true,true);
 }else{
    tent(g,eave,r*1.238f,cap,top,r>=2.65f,shape==1,shape==3);
 }
}
void hip(Geo& g,V p,float w,float d,float h,Surface roofMat){
 V x=X*(w*.5f),z=Z*(d*.5f),peak=p+Y*h,end=x*.66f;
 for(float s:{-1.f,1.f}){
    V e=z*s;
    g.sheet(p-x+e,p+x+e,peak+end,peak-end,roofMat);
    g.tri(p+x*s+z,p+x*s-z,peak+end*s,roofMat);
    for(float k:{-1.f,1.f})
       g.pole(p+x*k+e,peak+end*k,.086f,gilt,6);
 }
 g.pole(peak-end,peak+end,.126f,gilt,8);
 g.box(p,{w,.22f,d},calcite);
 for(int i=0;i<13;i++){
    auto s=lerp(-.984f,.984f,i/12.f);
    g.pole(p+x*s-z,peak+end*s,.044f,bronze,4);
 }
}
void steppedGable(Geo& g,V p,float w,float height,Surface stone){
 V t=p+Y*height;
 g.tri(p-X*w,p+X*w,t,stone);
 for(float s:{-1.f,1.f}){
   V prev=p+X*(s*w);
   g.timber(prev,t,.86f,.438f,calcite);
   g.pole(prev-Z*.441f,t-Z*.441f,.097f,gilt,8);
   for(int j=0;j<6;j++){
      V q=lerp(prev,t,(j+.11f)/6);
      taper(g,q,.213f,.72f,.01f,gilt,6);
   }
 }
 crown(g,t,1.56f,3.68f,false,true);
}
void gatehouse(Geo& g){
 constexpr float z=110.4f,r=arch,depth=gate-z;
 // The passage is open all the way to the ornamented double door.
 V pivot{0,upper+6.82f,z};
 V entrance{0,upper,z};
 for(float s:{-1.f,1.f}){
    block(g,s*(r+1.73f),upper,z+.5f*depth,3.46f,18.42f,depth,peachStone);
    V line=entrance+X*(s*(r+.53f));
    g.pole(line,line+Y*6.94f,.45f,calcite,14,.39f);
    for(float h:{.16f,.51f,1.15f,6.43f,6.77f})
       rim(g,line+Y*h,.688f,.214f,h==6.43f||h==.51f?gilt:calcite,12);
    for(int i=0;i<3;i++){
       V base=entrance+X*(s*r)+Z*(.19f+3.738f*i);
       g.pole(base,base+Y*6.83f,.318f,calcite,12);
       for(float y:{.19f,.68f,6.56f})rim(g,base+Y*y,.424f,.241f,gilt,12);
    }
    V flag=entrance+X*(s*6.96f)+Y*12.52f-Z*.32f;
    panel(g,flag,X*.867f,Y*2.936f,art(10,.387f));
    g.pole(flag+Y*2.929f-X*1.05f,flag+Y*2.929f+X*1.05f,.076f,gilt);
    V lamp=line+Z*3.95f-X*(s*1.272f)+Y*4.28f;
    g.pole(lamp,lamp+X*(s*.779f),.05f,gilt);
    g.pearl(lamp,White*.275f,lightOpal);
 }
 block(g,0,upper+6.82f+r,z+depth*.5f,2*r,18.42f-6.82f-r,depth,peachStone);
 auto opening=[&](int i){return pivot+(X*cosf(pi*i/28)+Y*sinf(pi*i/28))*r;};
 for(int i=0;i<28;i++){
    V a=opening(i),b=opening(i+1);
    g.sheet(a,b,b+Z*depth,a+Z*depth,calcite.tint(.754f));
    g.sheet(a,b,V{b.x,pivot.y+r,z},V{a.x,pivot.y+r,z},peachStone,1,1,-Z);
    for(float offset:{.104f,3.94f,7.67f}){
       g.pole(a+Z*offset,b+Z*offset,.119f,offset>2?gilt:calcite,8);
    }
    g.tri(pivot+Z*(depth-.053f),a+Z*(depth-.053f),b+Z*(depth-.053f),midnight);
 }
 for(int i=0;i<4;i++){
    float shift=.19f+i*.284f;
    archTrim(g,entrance-Z*(.288f+.022f*i),X,(r+shift)*2,6.82f+r+shift,.277f,i%2?calcite:gilt,28);
 }
 panel(g,{0,upper+3.41f,gate-.048f},X*r,Y*3.41f,art(13,.142f));
 for(float s:{-1.f,1.f}){
    V door={s*r*.5f,upper,gate-.093f};
    for(float q:{-1.f,1.f}){
       g.box(door+V{q*2.17f,3.41f,0},{.109f,6.667f,.181f},gilt);
       for(float y:{.236f,3.762f,6.581f})
          g.box(door+Y*y,{4.392f,.079f,.087f},gilt);
    }
    for(float y:{1.59f,5.037f}){
       V pos=door+Y*y-Z*.092f;
       wheel(g,pos,.994f,.064f,gilt);
       edgeStar(g,pos-X*.002f-Z*.057f,X,.517f,8,lightHoney);
    }
    V h=door+V{-s*1.567f,3.521f,-.247f};
    for(int j=0;j<16;j++){
       V a=h+(X*cosf(tau*j/16)+Y*sinf(tau*j/16))*.251f;
       V b=h+(X*cosf(tau*(j+1)/16)+Y*sinf(tau*(j+1)/16))*.251f;
       g.pole(a,b,.046f,gilt,7);
    }
    g.pearl(h+Y*.237f+Z*.061f,{.117f,.171f,.221f},gilt);
 }
 crest(g,pivot+Y*2.12f+Z*(depth-.162f),1.57f,false);
 block(g,0,upper,gate+.17f,13,14,.34f,rockface);
 frieze(g,entrance+Y*18.37f+Z*4.36f,17.6f,9.52f,.429f,calcite);
 steppedGable(g,entrance+Y*18.51f-Z*.34f,8.53f,8.57f,peachStone);
 crest(g,entrance+Y*17.396f-Z*.91f,3.02f,true);
 crest(g,entrance+Y*22.52f-Z*.51f,1.124f,false);
 // A stone balcony over the arch and a pierced gilded blind arcade in the gable.
 for(float s:{-1.f,1.f}){
    for(int i=0;i<6;i++){
       float a=(i+1.f)/7;
       V root=entrance+V{s*(1.63f+a*5.48f),18.93f,-.473f};
       float h=(1-a)*5.346f;
       archTrim(g,root,X,.692f,h,.133f,calcite);
       if(i<4)g.pole(root,root+Y*(h-.41f),.054f,gilt,6);
    }
    for(int i=0;i<8;i++){
       V pos=entrance+V{s*(i+.62f)*.831f,13.972f,-.557f};
       g.pole(pos,pos+Y*.546f,.087f,calcite,8,.061f);
       g.pearl(pos+Y*.32f,White*.114f,gilt,7,4);
       taper(g,pos-Y*.731f,.075f,.682f,.291f,calcite,7);
    }
 }
 g.box(entrance+V{0,13.967f,-.319f},{14.37f,.277f,1.388f},calcite);
 g.box(entrance+V{0,14.58f,-.543f},{14.411f,.126f,.396f},gilt);
 edgeStar(g,entrance+V{0,12.79f,-.537f},X,.885f,8,gilt);
 for(float s:{-1.f,1.f}){
    for(int i=0;i<3;i++){
       float x=s*(4.3f+i*1.37f);
       window(g,entrance+X*x+Y*15.17f-Z*.174f,-Z,.876f,2.47f,1.42f);
    }
    tower(g,s*8.397f,112.55f,upper,1.728f,21.18f,7.31f,roseStone,midnight,0);
 }
}
void palace(Geo& g){
 // Asymmetric pairs: lantern, tall needle, corbelled turrets and the peony finial.
 block(g,0,upper,134,36.8f,27.07f,26.01f,peachStone);
 for(float y:{10.11f,16.64f,23.71f,30.97f})frieze(g,{0,y,134},37.48f,26.7f,.54f,calcite);
 hip(g,{0,31.74f,134},38.74f,28.11f,8.11f,midnight);
 for(int i=-7;i<=7;i++)for(float y:{11.52f,18.12f,25.25f}){
   window(g,{i*2.26f,y,120.89f},-Z,1.328f,3.723f,1.24f+.71f*unit(i+48+int(y)));
 }
 block(g,0,18.9f,129,17.4f,19.4f,22.1f,roseStone);
 frieze(g,{0,38.4f,129},18.2f,22.66f,.58f,calcite);
 for(int i=-3;i<=3;i++)
    window(g,{i*2.136f,32.51f,117.82f},-Z,1.337f,4.617f,1.412f,true);
 hip(g,{0,38.96f,129},18.84f,22.87f,6.36f,seaTile);
 for(float s:{-1.f,1.f}){
    // Lower residential wings, deep arcades and outward-facing terraces.
    block(g,31.7f*s,1.18f,134,29,16.84f,26.41f,roseStone);
    frieze(g,{31.7f*s,9.23f,134},29.54f,26.92f,.384f,calcite);
    frieze(g,{31.7f*s,18.06f,134},29.81f,27.34f,.423f,calcite);
    hip(g,{31.7f*s,18.41f,134},30.42f,27.87f,6.47f,s>.1f?midnight:seaTile);
    for(int j=0;j<10;j++){
       float x=s*(18.135f+j*2.936f);
       window(g,{x,10.767f,120.641f},-Z,1.69f,4.73f,1.23f+.816f*unit(j+43));
       window(g,{x,5.02f,120.682f},-Z,1.42f,3.31f,.773f+.58f*unit(16*j));
       V terraceP={x,upper,112.22f};
       g.pole(terraceP,terraceP+Y*3.873f,.305f,calcite,10);
       for(float y:{.251f,3.41f,3.749f})rim(g,terraceP+Y*y,.416f,.205f,gilt,10);
       if(j<9)archTrim(g,terraceP+X*(1.468f*s)-Z*.079f,X,2.927f,3.84f,.248f,calcite);
       block(g,x,8.29f,112.22f,1.2f,.941f,1,calcite);
       if(j%2==0)g.pearl(terraceP+Y*4.99f,White*.203f,lightHoney,7,5);
    }
    frieze(g,{s*31.43f,8.379f,115.99f},28.84f,8.6f,.279f,calcite);
    tower(g,s*42.26f,120.49f,upper,3.266f,17.896f,9.32f,lilac,seaTile,1);
    tower(g,s*30.43f,123.74f,8.27f,2.468f,s>0?23.81f:25.78f,8.42f,peachStone,midnight,0);
    tower(g,s*24.38f,133.23f,12.31f,2.679f,27.4f,s>0?11.43f:9.119f,roseStone,midnight,1);
    tower(g,s*16.18f,116.93f,upper,4.1f,s>0?26.61f:29.16f,s>0?12.11f:10.01f,peachStone,seaTile,s>0?0:2);
    tower(g,s*20.14f,114.64f,14.41f,1.687f,24.79f,6.84f,calcite,midnight,0);
    tower(g,s*11.77f,129.1f,14.15f,3.51f,s>0?36.61f:34.39f,12.8f,peachStone,midnight,s>0?2:1);
    tower(g,s*7.91f,119.27f,20.94f,1.87f,s>0?34.38f:35.56f,7.91f,lilac,seaTile,1);
    tower(g,s*5.63f,132.57f,35.18f,1.76f,s>0?43.91f:45.52f,8.3f,calcite,midnight,0);
 }
 tower(g,0,Zc,29,3.896f,45.36f,12.92f,peachStone,midnight,3);
 gatehouse(g);
}

void rail(Geo& g,V a,V b,int bays,bool lights,bool balustrade=false){
 auto d=(b-a)/float(bays);
 V dir=norm(V{d.x,0,d.z});
 V side=cross(dir,Y);
 for(int j=0;j<=bays;j++){
    auto p=a+d*float(j);
    bool lamp=lights&&j%3==0;
    float width=balustrade?.26f:.204f;
    g.box(p+Y*.51f,{width,.986f,width},balustrade?calcite:bronze);
    g.box(p+Y*.134f,White*(width*1.34f),rockface);
    g.box(p+Y*.949f,{width*1.37f,.108f,width*1.37f},gilt);
    if(lamp){
       g.pole(p+Y*1.015f,p+Y*1.219f,.122f,lightHoney,8);
       taper(g,p+Y*1.22f,.16f,.157f,.019f,bronze,8);
    }else g.pearl(p+Y*1.059f,White*(width*.425f),gilt,8,5);
    if(j==bays)continue;
    V q=p+d;
    g.timber(p+Y*.94f,q+Y*.94f,.125f,.102f,bronze);
    g.timber(p+Y*.996f,q+Y*.996f,.079f,.018f,gilt);
    g.timber(p+Y*.108f,q+Y*.108f,.078f,.092f,bronze);
    for(int section=0;section<2;section++){
       V start=lerp(p,q,section*.5f),end=start+d*.5f;
       g.sheet(start+Y*.132f,end+Y*.132f,end+Y*.922f,start+Y*.922f,art(11,.109f,1,.547f),1,1,side);
    }
 }
}
void lantern(Scene& sc,V base,float k,bool ornate,bool skyGlow){
 auto& g=sc.mesh;
 float h=3.46f*k;V p=base+Y*h;
 g.pole(base,p,.089f*k,bronze,11,.054f*k);
 for(auto a:{V{0,.148f,.254f},V{.153f,.306f,.205f},V{.31f,.731f,.17f},V{.76f,.835f,.109f}}){
    g.pole(base+Y*(k*a.x),base+Y*(k*a.y),k*a.z,bronze,12,k*a.z*.81f);
    rim(g,base+Y*(k*a.y),k*a.z*.961f,.035f*k,gilt,12);
 }
 for(float y:{.965f,2.78f,3.01f,3.387f})rim(g,base+Y*(k*y),.126f*k,.035f*k,gilt,9);
 V tangent=X*(base.x>0?1.f:-1.f);
 for(int i=ornate?-1:0;i<=(ornate?1:0);i++){
    float width=k*(i?.7f:1);
    V axis=tangent*float(i);
    V pos=p+axis*.637f*k-Y*(i?.287f*k:0);
    if(i){
       V prev=p-Y*(.584f*k);
       for(int j=1;j<11;j++){
          float t=j*.1f;
          V q=lerp(p-Y*(.584f*k),pos,t)-Y*(.093f*k*sinf(pi*t));
          g.pole(prev,q,k*.035f,bronze,6);prev=q;
       }
       g.pole(pos,p-Y*(.052f*k),.025f*k,gilt,6);
    }
    g.pole(pos-Y*width*.048f,pos+Y*(width*.113f),width*.176f,bronze,8,width*.25f);
    V glow=pos+Y*(width*.421f);
    taper(g,pos+Y*(width*.11f),width*.236f,width*.625f,width*.326f,lightOpal,8);
    for(float y:{.108f,.174f,.659f,.73f})rim(g,pos+Y*(width*y),width*(.23f+.153f*y),.028f*width,y>.6f?bronze:gilt,8);
    for(int j=0;j<8;j++){
       V d=polar(tau*j/8);
       g.pole(pos+Y*(width*.096f)+d*(width*.245f),pos+Y*(width*.745f)+d*(width*.342f),width*.022f,bronze,5);
    }
    taper(g,pos+Y*(width*.754f),width*.408f,.282f*width,width*.058f,bronze,8,true);
    rim(g,pos+Y*(width*.765f),width*.417f,width*.041f,gilt,8);
    g.pearl(pos+Y*(1.081f*width),V{.072f,.161f,.072f}*width,gilt,8,5);
    if(skyGlow)sc.points.push_back({glow,champagne,width*(i?.779f:1.191f)});
 }
 sc.lamps.push_back({p+Y*(k*.35f)-Z*(k*.23f),{1,.518f,.209f},k*k*(ornate?23.86f:12.6f)});
}
void bench(Geo& g,V p){
 for(int j=0;j<4;j++){
    g.box(p+Y*.49f+Z*(j*.142f-.209f),{2.39f,.064f,.126f},polewood);
    g.box(p+Y*(.64f+.137f*j)-Z*(.246f+j*.041f),{2.39f,.117f,.06f},polewood);
 }
 for(float s:{-1.f,1.f}){
    V base=p+X*(s*1.022f);
    for(float a:{-.23f,.23f})g.pole(base+Z*a,base+Z*(a*.82f)+Y*.699f,.049f,bronze,9);
    g.pole(base+Y*.36f-Z*.179f,base+Y*1.14f-Z*.416f,.048f,bronze,8);
    g.pole(base-Z*.336f+Y*.71f,base+Z*.251f+Y*.71f,.054f,gilt,12);
    g.pearl(base+Y*.71f+Z*.246f,White*.067f,gilt,10,6);
 }
}
void spray(Geo& g,V p,float size,int slot,float a,float tilt,float k){
 // Each spray turns about its own branch with a different normal.
 V side=polar(a),up=Y*cosf(tilt)+cross(Y,side)*sinf(tilt);
 V n=norm(cross(side,up)+Y*.37f);
 V x=side*(size*.5f),h=up*size;
 g.quad(p-x,p+x,p+x+h,p-x+h,n,n,n,n,art(slot,0,k),0,0,1,1);
}
void canopy(Geo& g,V p,float h,u32 seed,int kind,bool isClose,Rng& branches){
 float thick=h*.033f;
 V fork=p+Y*(h*.381f)+X*(h*.042f*sinf(float(seed)));
 g.pole(p,fork,thick,polewood,isClose?10:6,thick*.5f);
 int count=isClose?12:6;
 for(int j=0;j<count;j++){
    float a=2.4f*j+seed;
    V d=polar(a);
    V end=fork+Y*(h*branches.range(.13f,.317f))+d*(h*branches.range(.06f,.238f));
    V knuckle=lerp(fork,end,.526f)+d*h*.043f-Y*h*.048f;
    g.pole(fork,knuckle,thick*.419f,polewood,isClose?7:4,thick*.261f);
    g.pole(knuckle,end,thick*.261f,polewood,isClose?7:4,thick*.158f);
    int leaves=isClose?6:3;
    for(int b=0;b<leaves;b++){
       float angle=branches.range(0,tau);
       V u=polar(angle);
       auto pos=end+u*(h*branches.range(.013f,.102f))-Y*(h*branches.range(.004f,.109f));
       g.pole(knuckle,pos,thick*.146f,polewood,4,thick*.049f);
       spray(g,pos,h*branches.range(.335f,.47f),kind,a+b*2.42f,branches.range(-1.17f,1.17f),branches.range(.77f,1.39f));
    }
    if(isClose)for(int j=0;j<5;j++){
       V q=end+branches.jitter()*(h*.225f);
       g.pearl(q,White*.029f,j%3?lightHoney:lightOpal,4,3);
    }
 }
}
void planter(Geo& g,V p,float r,bool tree,int color,u32 seed,Rng& b){
 int seg=32;
 g.pole(p,p+Y*.479f,r-.13f,rockface,seg,r-.048f);
 rim(g,p+Y*.103f,r-.032f,.148f,calcite,seg);
 rim(g,p+Y*.386f,r-.021f,.048f,gilt,seg);
 rim(g,p+Y*.49f,r,.148f,calcite,seg);
 rim(g,p+Y*.564f,r-.208f,.021f,{V{.049f,.057f,.021f}},seg);
 if(tree)canopy(g,p+Y*.47f,b.range(6.4f,8.2f),seed,seed%3,true,b);
 for(int i=0;i<77;i++){
    float f=sqrtf((i+1)/78.f);
    V at=p+Y*.512f+polar(2.397f*i)*(f*(r-.29f));
    int slot=i%5?(i%7?4+color:7):3;
    float k=(tree?.65f:1.08f)-f*.186f;
    for(int side:{0,1})
       spray(g,at,k*b.range(.86f,1.41f),slot,i*1.704f+side*pi*.5f,b.range(-.58f,.58f),b.range(.84f,1.46f));
 }
 for(int j=0;j<14;j++){
    V q=p+polar(j*tau/14)*(r-.135f)+Y*.596f;
    g.pearl(q,White*.047f,lightHoney,5,3);
 }
}
// Small inlaid medallions follow the horizontal treads rather than floating over the sloped part.
void inlay(Geo& g,V c,float r){
 panel(g,c+Y*.004f,X*r,Z*r,art(15,.119f,.881f,.194f));
 for(int i=0;i<64;i++){
    V a=polar(tau*i/64),b=polar(tau*(i+1)/64);
    g.sheet(c+a*(r+.26f),c+a*(r+.143f),c+b*(r+.143f),c+b*(r+.26f),floorGold);
 }
}
void bridgeWalk(Scene& sc,float s){
 auto& g=sc.mesh;
 float x=s*bridge;
 for(int bay=0;bay<bridgeBays;bay++){
    float z0=bridgeZ(bay);
    auto top=[&](float u){float z=z0+span*u;return V{x,bridgeLevel(z),z};};
    for(int j=0;j<12;j++){
       float u=j/12.f,v=(j+1)/12.f;
       V a=top(u),b=top(v);
       V dx=X*half;
       g.sheet(a-dx,a+dx,b+dx,b-dx,bay%2?marble:paved.tint(1.236f),1,1,norm(cross(b-a,X)));
       float peak=min(top(0).y,top(1).y)-.579f;
       V lowerA={x,-.24f+(peak+.24f)*sqrtf(sat(1-(u*2-1)*(u*2-1))),a.z};
       V lowerB={x,-.24f+(peak+.24f)*sqrtf(sat(1-(v*2-1)*(v*2-1))),b.z};
       g.sheet(lowerA-dx,lowerA+dx,lowerB+dx,lowerB-dx,rockface.tint(.72f));
       for(float sign:{-1.f,1.f}){
          V edgeX=dx*sign;
          g.sheet(a+edgeX,b+edgeX,lowerB+edgeX,lowerA+edgeX,rockface);
          g.timber(lowerA+edgeX,lowerB+edgeX,.239f,.214f,calcite);
          g.timber(lowerA+edgeX+Y*.141f,lowerB+edgeX+Y*.141f,.183f,.036f,lightHoney);
          g.timber(a+edgeX-Y*.123f,b+edgeX-Y*.123f,.19f,.179f,calcite);
          g.timber(a+edgeX*.848f,b+edgeX*.848f,.092f,.016f,floorGold);
       }
    }
    for(float sign:{-1.f,1.f}){
       V side=X*(sign*(half-.154f));
       for(int j=0;j<2;j++)rail(g,top(j*.5f)+side,top((j+1)*.5f)+side,2,false,true);
    }
 }
 for(int bay=0;bay<=bridgeBays;bay++){
    float z=bridgeZ(bay),y=bridgeLevel(z);
    for(float sign:{-1.f,1.f}){
       V p{x+sign*(half-.13f),y,z};
       block(g,p.x,-1,p.z,.77f,y+1.39f,1.18f,rockface);
       g.box(p+Y*.32f,{.87f,.211f,1.241f},calcite);
       g.box(p-Y*.11f,{.83f,.23f,1.20f},calcite);
       lantern(sc,p,.718f,false,true);
    }
 }
}

void precinct(Scene& sc,Rng& b){
 auto& g=sc.mesh;
 // Lower promenade, broad central steps and a rail-free line of sight to the pool.
 block(g,0,-1,(back+steps)*.5f,edge*2,pave+1,steps-back,paved);
 for(float s:{-1.f,1.f}){
    block(g,s*(edge+ramp)*.5f,-1,(shore+steps)*.5f,edge-ramp,pave+1,shore-steps,paved);
    for(float z:{-15.17f,-14.98f,-4.91f,-4.54f,4.94f,5.29f})
       block(g,s*edge*.5f,pave+.002f,z,edge,.007f,.079f,floorGold);
    for(float x:{3.79f,4.26f,bridge-2.83f,bridge+2.83f}){
       float end=x<10?steps:shore;
       block(g,x*s,pave+.001f,(back+end)*.5f,.173f,.007f,end-back,marble);
    }
    rail(g,{s*ramp,pave,shore-.114f},{s*(bridge-half),pave,shore-.114f},6,true,true);
    rail(g,{s*(bridge+half),pave,shore-.114f},{s*edge,pave,shore-.114f},4,true,true);
    rail(g,{edge*s,pave,back},{edge*s,pave,shore},11,true);
    rail(g,{s*(bridge+half),pave,landing+.127f},{s*edge,pave,landing+.127f},4,true,true);
    rail(g,{s*edge,pave,landing},{s*edge,pave,86},3,false,true);
    rail(g,{s*edge,upper,99},{s*edge,upper,terrace},3,false,true);
    rail(g,{s*arch,upper,terrace},{s*edge,upper,terrace},13,true,true);
    rail(g,{s*arch,upper,terrace},{s*arch,upper,110.411f},2,false,true);
    block(g,s*ramp,.1f,(shore+steps)*.5f,.232f,pave+.08f,shore-steps+.316f,calcite);
    auto end=V{s*ramp,pave+.317f,shore};
    g.timber(end,end-Z*(shore-steps),.118f,.131f,gilt);
    for(float z:{steps,shore,(steps+shore)*.5f})
       g.pole({s*ramp,pave,z},{s*ramp,pave+.31f,z},.054f,bronze);
    bridgeWalk(sc,s);
 }
 for(int j=0;j<stepCount;j++){
    float z=steps+tread*j,h=pave-rise*(j+1);
    float dz=j==stepCount-1?shore-z:tread;
    block(g,0,-1,z+dz*.5f,2*ramp,h+1,dz,marble);
    block(g,0,h-.055f,z+dz,2*ramp,.042f,.037f,gilt);
    if(j%2==1)for(int k=-4;k<=4;k++)block(g,k*1.451f,h-.104f,z+dz,.587f,.021f,.034f,lightHoney);
 }
 inlay(g,{0,pave+.009f,-2.55f},3.49f);
 inlay(g,{0,upper+.009f,103},3.22f);
 block(g,0,-1,(landing+86)*.5f,edge*2,1+pave,86-landing,marble);
 rail(g,{half-bridge,pave,landing+.127f},{bridge-half,pave,landing+.127f},17,true,true);
 for(int i=0;i<26;i++){
    float z=86+i*.5f;
    V a={0,courtLevel(z),z},q={0,courtLevel(z+.5f),z+.5f};
    for(float s:{-1.f,1.f}){
       V border=X*(s*edge),axis=X*(s*4.62f);
       g.sheet(a,a+axis,q+axis,q,paved);g.sheet(a+axis,a+border,q+border,q+axis,marble);
       g.timber(a+axis,q+axis,.212f,.025f,floorGold);
       g.sheet(a+border,q+border,{s*edge,-1,q.z},{s*edge,-1,a.z},rockface);
       g.timber(a+border+Y,q+border+Y,.185f,.137f,gilt);
       g.timber(a+border,q+border,.474f,.325f,calcite);
       if(i%2==0)g.pole(a+border,a+border+Y,.101f,calcite,8);
       if(i%5==2)g.timber(a+axis,q+axis,.246f,.036f,lightHoney);
    }
 }
 block(g,0,0,(99+terrace)*.5f,edge*2,upper,terrace-99,marble);
 block(g,0,0,(terrace+gate)*.5f,arch*2,upper,gate-terrace,paved);
 for(float s:{-1.f,1.f}){
    for(auto a:posts)lantern(sc,{s*a.x,courtLevel(a.z),a.z},1.058f,true,true);
    for(auto a:seats)bench(g,{a.x*s,courtLevel(a.z),a.z});
    int id=0;
    for(auto a:beds){
       id++;
       planter(g,{a.x*s,courtLevel(a.z),a.z},a.r,a.tree,id%4,121+id+u32(s>0?8:0),b);
    }
 }
 // Light the threshold from below; physical lamps along the rail stay visible
 // as separate sources in the reflection camera.
 for(float sign:{-1.f,1.f}){
    sc.lamps.push_back({{sign*4.21f,upper+3.98f,114.47f},champagne,23.63f});
    sc.lamps.push_back({{sign*5.77f,pave+.68f,8.36f},champagne,3.81f});
 }
}
void villa(Geo& g,float x,float z,int i,bool rear,Rng& random){
 constexpr Surface pastel[]={peachStone,calcite,lilac,roseStone};
 const float s=rear?1.f:-1.f;
 const V front=Z*s,right=X*(-s);
 float h=random.range(8.3f,11.92f);
 V p{x,pave,z};
 Surface wall=pastel[i%4];
 block(g,x,-.52f,z-s*5.5f,10.249f,h+.52f+pave,11,wall);
 for(float y:{.315f,4.436f,h-.214f})frieze(g,p+Y*y-front*5.479f,10.31f,11.47f,.241f,calcite);
 hip(g,p+Y*h-front*5.5f,10.861f,11.938f,3.24f,i%2?seaTile:midnight);
 for(int col=-2;col<=2;col++){
    window(g,p+right*(col*1.89f)+Y*5.22f+front*.092f,front,1.25f,2.62f,
      .216f+1.748f*random.f(),true);
    if(h>10.867f)window(g,p+right*(col*1.89f)+Y*8.87f+front*.096f,front,.809f,1.336f,.973f);
    if(abs(col)<=1)continue;
    V pier=p+right*(col*2.296f)+front*.216f;
    g.pole(pier,pier+Y*4.376f,.236f,calcite,10);
    for(float y:{.237f,.63f,3.52f,3.98f})rim(g,pier+Y*y,.326f,.161f,gilt,10);
 }
 for(int j=-1;j<=1;j++){
    V q=p+right*(j*2.77f)+front*.091f;
    if(j==0)panel(g,q+Y*1.447f,right*1.231f,Y*1.477f,art(13,.188f));
    else window(g,q+Y*.338f,front,2.233f,2.771f,.697f,true);
 }
 for(int j=0;j<21;j++){
    V a=p+right*((j-10)*.42f)+Y*3.68f+front*.327f;
    Surface m=j%2?calcite:i%2?Surface{{.631f,.075f,.047f},0,.04f,.47f,.133f}:Surface{{.026f,.324f,.298f},0,.05f,.54f,.137f};
    V b=a+front*1.22f-Y*.693f;
    g.sheet(a-right*.213f,a+right*.213f,b+right*.213f,b-right*.213f,m);
    g.sheet(b-right*.213f,b+right*.213f,b+right*.213f-Y*.218f,b-right*.213f-Y*.218f,m);
    g.pearl(b-Y*.262f,White*.043f,lightHoney,5,4);
 }
 if(rear){
    V sign=p+Y*4.23f+front*.457f;
    float off=(3-i%4)*.25f;
    V halfW=right*2.4f,v=Y*.60f;
    g.quad(sign-halfW-v,sign+halfW-v,sign+halfW+v,sign-halfW+v,front,front,front,front,art(14,.694f),0,off,1,off+.25f);
 }
 if(i%3==1){
    V turret=p+Y*h+right*3.638f-front*2.664f;
    g.pole(turret-Y*2,turret+Y*2,1.843f,calcite,12);
    tent(g,turret+Y*2,2.28f,4.743f,seaTile,false,true);
 }
}
void parkTreeLine(Geo& g,Rng& b){
 // Low, overlapping groves close the skyline from high and turning cameras.
 // Keep a broad unoccluded lake in front of the castle and the two side canals.
 const Surface sod={{.029f,.091f,.054f},20,0,.957f};
 block(g,0,-3,399,1540,3.385f,503,sod);
 block(g,0,-3,-230,1400,3.394f,409,sod);
 for(float side:{-1.f,1.f})block(g,side*395,-3,54,610,3.36f,216,sod);
 for(int k=0;k<5;k++){
    V prev{};
    float lastH=0;
    for(int j=0;j<=172;j++){
       float a=(j%172)*(tau/172);
       float r=151+b.range(-6,9)+k*36;
       V pos=V{0,0,61}+polar(a)*r;
       float height=7+4.2f*k+b.range(0,6)+3.61f*cosf(6*a+k)+2.79f*sinf(3*a-k);
       if(j){
          V upA=prev+Y*lastH,upB=pos+Y*height;
          V normal=norm(V{0,12,61}-pos);
          auto tint=sod.tint(.734f+.056f*k+.03f*(j%3));
          g.quad(prev,pos,upB,upA,normal,normal,normal,normal,tint,0,0,1,1);
          if(k<2){
             float w=b.range(8,14);
             spray(g,upB-Y*(w*.71f),w,j%2,a+.5f*pi,.123f,.518f);
             if(j%2==0){
                V root=lerp(prev,pos,.47f)+normal*1.7f;
                g.box(root+Y*3.91f,{3.3f,7.79f,4.36f},rockface);
                g.pearl(root+Y*8.24f,White*.136f,lightHoney,4,3);
             }
          }
       }
       prev=pos;lastH=height;
    }
 }
 for(float s:{-1.f,1.f}){
    for(int j=0;j<41;j++){
       V p={s*b.range(56,113),.42f,b.range(-64,-13)};
       canopy(g,p,b.range(8,18),j+71,j%2,false,b);
    }
 }
}
void neighbourhood(Geo& g,Rng& b){
 for(int i=0;i<9;i++)villa(g,(i-4)*10.27f,back-1.7f,i,true,b);
 block(g,0,-.67f,back-4,102,2.109f,8.52f,paved);
 for(float s:{-1.f,1.f}){
    block(g,24*s,-1,126,38,upper+1,38,rockface);
    block(g,78*s,-1,49,47,2.19f,139,rockface);
    block(g,86*s,-1,138,83,3.241f,63,rockface);
    for(int j=0;j<8;j++)villa(g,s*(52+10.53f*j),118+4.99f*sinf(j*1.21f),j,false,b);
    for(int i=0;i<81;i++){
       float z=b.range(-12,109);
       float x=s*b.range(55,87);
       float h=b.range(6.8f,15.46f);
       canopy(g,{x,1.18f,z},h,153+i,(i+1)%3,false,b);
    }
    for(int i=0;i<52;i++){
       float x=s*b.range(40.6f,55.7f),z=b.range(94,140);
       float h=b.range(6.38f,12.1f);
       V p{x,.63f,z};
       g.pearl(p,V{4.761f,3.117f,5.437f},rockface.tint(b.range(.66f,1.09f)),7,4);
       canopy(g,p+Y*1.9f,h,5+i,i%3,false,b);
    }
    for(int j=0;j<28;j++){
       V front={s*(6.8f+j*1.32f),upper,108.31f};
       spray(g,front,2.991f,3+j%5,.052f,b.range(-.58f,.58f),1);
       if(j%2)g.pearl(front+Y*1.847f,White*.069f,lightOpal,7,4);
    }
    for(int j=0;j<42;j++){
       V front={s*54.47f,1.16f,5+j*2.448f};
       spray(g,front,3.244f,3+j%5,pi*.5f,b.range(-.58f,.58f),1);
       g.pearl(front+Y*1.863f,White*.098f,lightHoney,7,4);
    }
 }
}

void animate(Frame& f,const Settings& cfg,float t,float night){
 // Jets use a common phase clock for droplets, spray, illumination and the
 // corresponding reflection. A sheet breaks up as it falls back to the lake.
 bool staged=f.parkBeat>=0;
 if(staged)t=f.parkBeat;
 float tempo=t*.693f;
 for(int side:{-1,1}){
    for(int j=0;j<11;j++){
       int id=j+11*(side+1);
       float offset=j*.56f;
       float wave=.5f+.5f*sinf(offset-tempo*1.46f);
       V pos{side*(3.13f+j*1.719f),.082f,58+2.61f*sinf(j*.39f)};
       float height=(j==6?8.361f:j%2?4.68f:6.347f)*(.34f+.672f*wave);
       if(staged){
          float beat=.5f+.5f*cosf(t*pi+j*.57f);
          float end=smooth(20.f,22.1f,t)*(1-smooth(26,30,t));
          height*=.73f+.37f*beat+end*(.64f+.42f*j/10);
       }
       float width=1.08f+.481f*sinf(tempo+offset);
       V color=lerp(aqua,blush,.5f+.5f*sinf(.862f*tempo+offset*.61f));
       color=lerp(color,champagne,.32f+.319f*cosf(tempo*.65f-offset));
       if(staged){
          color=lerp(color,aqua,smooth(7.7f,9.6f,t)*(1-smooth(13.7f,15.2f,t)));
          color=lerp(color,blush,smooth(15.3f,16.8f,t)*(1-smooth(20,21.8f,t)));
          color=lerp(color,champagne,smooth(22.8f,24.4f,t)*(1-smooth(27.8f,30,t)));
       }
       V dye=lerp(V{.431f,.681f,.841f},color,night);
       auto along=[&](float u,float flow,float branch){
          return pos+Y*(4*height*u*(1-u)*flow)+V{side*width*branch+.131f*cfg.wind,0,-1.961f}*u;
       };
       float brightness=.144f+night*.931f;
       for(int branch:{-1,1}){
          V prev=pos;
          for(int i=1;i<=21;i++){
             float u=i/21.f;
             V next=along(u,branch>0?1.f:.636f,branch);
             float sprinkle=.79f+.21f*sinf(.74f*i-12.19f*t+j*4.3f);
             f.streak(prev,next,.071f+.139f*u,dye,brightness*(1-.81f*u)*sprinkle);
             prev=next;
          }
       }
       for(int i=0;i<77;i++){
          auto seed=977*id+i;
          float u=fmodf(.472f*t+unit(seed+96),1.f);
          float flight=unit(seed+311);
          V p=along(u,.589f+.556f*flight,(i%2?1:-1)*(.66f+.74f*unit(seed+288)));
          p.x+=u*(unit(811+seed)-.5f)*.689f;
          f.star(p,.034f+flight*.067f,dye,brightness*(.32f+flight*.77f));
       }
       f.star(pos,.66f,dye,1.638f*night);
       f.star(pos+Y*.71f,2.35f,dye,.453f*night,2);
       f.puff(pos+Y*.75f,dye,2.34f,.125f+.149f*night,unit(721+id),t*.28f,.641f);
       f.puff(pos+Y*(height*.598f),dye,height*.57f,.039f+.107f*night,unit(id+188),t*.396f,.912f);
    }
    for(int j=0;j<3;j++){
       auto p=V{side*(20.f+j*11.2f),9.01f,154};
       f.star(p,5.01f,aqua,.29f*night,2);
    }
 }
 for(int i=0;i<37;i++){
    auto pos=V{(2*unit(i+1441)-1)*33,14+unit(i+441)*23,108+unit(i+323)*12};
    float twinkle=smooth(.61f,.99f,cosf(t*1.94f+61*unit(i)));
    f.star(pos,.261f,champagne,twinkle*7.3f*night,.64f);
 }
 f.star({0,63.211f,Zc},.891f,champagne,4.6f*night,.88f);
 f.star({0,63.211f,Zc},3.603f,champagne,night*.313f,2);
}
} // namespace gardens

void Scene::park(){
 Rng rng{734570};
 auto& g=mesh;
 g.points.reserve(679000);g.indices.reserve(1130000);
 gardens::precinct(*this,rng);
 gardens::neighbourhood(g,rng);
 gardens::palace(g);
 nearCount=u32(g.indices.size());
 gardens::parkTreeLine(g,rng);
}
