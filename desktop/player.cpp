#include "player.h"
#include "hetou.h"
#include "ignition.h"
#include "riverbank.h"
#include "park.h"
namespace {
struct Cylinder{float x,z,r;};
static constexpr Cylinder posts[]={{6.1f,7.4f,.64f},{14.4f,7.4f,.42f},{22.7f,7.4f,.42f},{31.f,7.4f,.42f},{7.1f,-6,.38f},{20.1f,-6,.38f},{33.1f,-6,.38f}};
float wrap(float a){return std::remainder(a,tau);}
void pushAway(V& p,Cylinder c,float pad){
 float x=p.x-c.x,z=p.z-c.z,d=x*x+z*z,r=c.r+pad;
 if(d>=r*r)return;
 if(d<.00001f){p.x+=r;return;}
 float k=r/sqrtf(d);
 p.x=c.x+x*k;p.z=c.z+z*k;
}
bool collides(V v,Cylinder c,float pad=.19f){
 float x=v.x-c.x,z=v.z-c.z;float r=c.r+pad;return x*x+z*z<r*r;
}
struct Body{
 Geo& g;
 V feet;float headTurn,turn,clock,gait,stride,run;int index;bool detailed;
 float scale=1;
 float inclination=0,wind=0,crouch=0,flight=0,land=0;
 int scene=-1;
 V root{},rt{},ft{};
 Surface coat,trim,scarf,trousers;
 const Surface boot{V{.064f,.049f,.04f},14,.045f,.348f};
 const Surface dark{V{.011f,.014f,.023f},0,.117f,.43f};
 const Surface hair{V{.035f,.016f,.011f},0,.09f,.297f};
 const Surface metal{V{.9f,.414f,.094f},0,.72f,.248f};
 const Surface skin{V{.73f,.355f,.219f},0,0,.563f};
 const Surface porcelain{V{.851f,.767f,.613f},0,.123f,.237f};
 struct Slice{float y,x,z,d=0;};
 V at(float x,float y,float z)const{return feet+(rt*x+Y*y+ft*z)*scale;}
 V hip(float x,float y,float z)const{return at(x,y,z)+root;}
 V joint(V c,float x,float y,float z)const{return c+(rt*x+Y*y+ft*z)*scale;}
 // Smooth rings in a moving local coordinate system. Ring radii and centres describe the anatomy and garment folds.
 void loft(V p,V rx,V ry,V rz,std::initializer_list<Slice> seq,Surface m,float folds=0,float flow=0,int res=0){
    const int count=(int)seq.size();
    const int n=res?res:detailed?24:10;
    const auto rows=seq.begin();
    auto get=[&](int j,int i){
       auto s=rows[clamp(j,0,count-1)];
       float a=tau*i/n;
       float r=1+folds*(.56f*sinf(a*7.12f+3*s.y)+.29f*sinf(a*13.02f-6*s.y)+.19f*cosf(a*9-2*gait));
       float dy=flow*(1-float(j)/(count-1));
       return p+(rx*(cosf(a)*s.x*r)+ry*(s.y+dy*.021f*sinf(3*a+clock))+rz*(sinf(a)*s.z*r+s.d+dy*.061f*cosf(1.8f*clock+2*a)))*scale;
    };
    u32 base=(u32)g.points.size();
    for(int j=0;j<count;j++)for(int i=0;i<=n;i++){
       auto a=get(j,i);
       V nrm=norm(cross(get(j+1,i)-get(j-1,i),get(j,i+1)-get(j,i-1)));
       if(dot(nrm,nrm)<.3f)nrm=ry;
       float occ=.82f+.18f*sinf(pi*j/(count-1));
       g.points.push_back({a,nrm,m.c,{1.6f*i/n,rows[j].y*1.42f},m.id,m.metal,m.rough,occ,m.glow});
       if(i&&j){
          u32 k=base+j*(n+1)+i;
          g.indices.insert(g.indices.end(),{k,k-n-1,k-n-2,k,k-n-2,k-1});
       }
    }
 }
 void limb(V a,V b,float top,float bottom,Surface m){
   V y=norm(b-a),r=norm(cross(y,ft));if(len(r)<.2f)r=rt;
   auto z=norm(cross(r,y));float h=len(b-a)/scale;
   loft(a,r,y,z,{{-.015f,top*.66f,top*.68f},{0,top,top},{h*.27f,top*1.015f,top*1.05f},{h*.76f,bottom*1.04f,bottom*1.08f},{h*.88f,bottom*.961f,bottom},{h,bottom*1.01f,bottom*1.02f},{h+.019f,bottom*.72f,bottom*.72f}},m,.048f,0,detailed?15:8);
 }
 void shoes(V p){
   loft(p,rt,Y,ft,{{0,.045f,.123f,.03f},{.019f,.06f,.145f,.038f},{.041f,.061f,.147f,.038f},{.055f,.058f,.142f,.039f}},dark);
   loft(p,rt,Y,ft,{{.045f,.059f,.146f,.036f},{.066f,.061f,.144f,.038f},{.09f,.057f,.137f,.03f},{.108f,.051f,.111f,.009f},{.139f,.048f,.077f,0},{.17f,.055f,.067f,-.005f}},boot,.026f);
 }
 void leg(float side,V pelvis){
    float phase=gait+(side<0?pi:0);
    float reach=lerp(.318f,.493f,run);
    // Keep the foot on the ground during stance and lift it on the return swing.
    float arc=fmodf(phase,tau);
    float progress=arc/pi;
    float sweep=arc<pi?1-2*progress:-1+2*smooth(1,2,progress);
    float step=lerp(sweep,cosf(phase),.264f)*reach*stride;
    float lift=powf(sat(-sinf(phase)),1.5f)*lerp(.155f,.27f,run)*stride;
    float tuck=flight*(side<0?.177f:.082f);
    V shoe=at(side*(.116f-.029f*stride+.036f*flight),lift+tuck,step+side*flight*.143f);
    if(scene>=0)shoe.y=max(feet.y*float(flight>0),Walker::floor(scene,shoe))+(lift+tuck)*scale;
    V ankle=joint(shoe,0,.107f,-.014f),thigh=joint(pelvis,side*.096f,0,-.018f);
    V dir=norm(ankle-thigh),across=norm(cross(rt,dir));
    if(dot(across,ft)<0)across=-across;
    float dist=len(thigh-ankle)*.5f;
    float liftKnee=sqrtf(max(.001f,.425f*.425f*scale*scale-dist*dist));
    V knee=lerp(thigh,ankle,.508f)+across*liftKnee;
    limb(thigh,knee,.102f,.065f,trousers);
    g.pearl(knee,V{.066f,.068f,.066f}*scale,trousers,10,6);
    limb(knee,ankle,.063f,.052f,trousers);
    shoes(shoe);
    V top=lerp(ankle,knee,.54f);
    limb(ankle,top,.057f,.068f,boot);
    if(detailed){
       g.pole(top,lerp(ankle,knee,.59f),.073f*scale,boot.tint(1.5f),16);
       g.pole(lerp(ankle,knee,.481f),lerp(ankle,knee,.502f),.069f*scale,metal,16);
       for(int k=0;k<5;k++)g.pole(joint(ankle,-.029f,.003f+.018f*k,.099f-.007f*k),joint(ankle,.029f,.005f+.018f*k,.099f-.007f*k),.003f,boot.tint(2.65f),4);
    }
 }
 V arm(float side,bool hold){
   float swing=cosf(gait)*stride*side,r=run*stride;
   V shoulder=hip(side*.193f,1.374f,.013f+swing*.042f);
   V elbow=joint(shoulder,side*(.057f+.022f*stride),-.269f+.056f*fabsf(swing),-.047f-swing*.135f-.061f*r);
   V wrist=joint(elbow,side*(-.012f),-.246f+.089f*fabsf(swing)+r*.124f,.094f-.184f*swing+.149f*r);
   if(flight>0){
      elbow=lerp(elbow,joint(shoulder,side*.19f,-.119f,.132f*side),flight);
      wrist=lerp(wrist,joint(elbow,side*.182f,-.067f,.168f),flight);
   }
   if(hold&&side>0){
      elbow=joint(shoulder,.096f,-.192f,.164f);
      wrist=joint(elbow,.066f+.103f*sinf(2*clock),.069f+.088f*sinf(3.1f*clock),.216f);
   }
   g.pearl(shoulder,V{.101f,.101f,.103f}*scale,coat,12,7);
   limb(shoulder,elbow,.094f,.082f,coat);
   g.pearl(elbow,V{.084f,.084f,.082f}*scale,coat,10,6);
   limb(elbow,wrist,.083f,.064f,coat);
   auto down=norm(wrist-elbow);
   g.pole(wrist-down*.038f,wrist+down*.018f,.071f*scale,trim,14);
   g.pole(wrist-down*.049f,wrist-down*.041f,.068f*scale,metal,14);
   V hand=wrist+down*.082f;
   g.pearl(hand,V{.049f,.071f,.048f}*scale,boot,10,7);
   g.pearl(hand+ft*.043f-rt*(side*.022f),V{.018f,.044f,.022f}*scale,boot.tint(1.37f),8,6);
   return hand;
 }
 void head(){
    V p=hip(0,1.598f,.012f),x=yawed(rt,headTurn),ahead=yawed(ft,headTurn);
    float angle=inclination+.017f*sinf(clock*1.17f);
    V z=ahead*cosf(angle)+Y*sinf(angle),up=Y*cosf(angle)-ahead*sinf(angle);
    p+=ahead*(.044f*(1-cosf(angle))-.083f*sinf(angle));
    auto ht=[&](float dx,float dy,float dz){return p+(x*dx+up*dy+z*dz)*scale;};
    g.pole(hip(0,1.383f,0),p,.067f*scale,skin,12);
    loft(p,x,up,z,{{-.14f,.033f,.056f,.04f},{-.11f,.075f,.092f,.025f},{-.05f,.091f,.113f,.012f},{.022f,.094f,.121f},{.092f,.083f,.089f},{.115f,.036f,.058f}},skin);
    // Local visitors have a mix of wool caps, ear muffs and festival masks.
    // Build features in the rotated head basis so glances follow the wearer.
    if(scene==hetouScene&&index>0&&index%5){
       auto hat=index%4==0?trim:scarf;
       auto color=skin.tint(.78f+.34f*unit(78+index));
       Surface cheeks{{.68f,.193f,.144f},0,.023f,.53f};
       auto oval=[&](V mid,float w,float h,float dep,Surface material){
          loft(mid,x,up,z,{{-h,w*.061f,dep*.061f},{-h*.68f,w*.75f,dep*.75f},{0,w,dep},
             {h*.686f,w*.75f,dep*.75f},{h,w*.061f,dep*.061f}},material,0,0,8);
       };
       // Chin, brows and hairline.
       loft(p,x,up,z,{{-.139f,.044f,.055f,.044f},{-.108f,.077f,.091f,.026f},
          {-.049f,.095f,.117f,.013f},{.022f,.094f,.124f},{.085f,.087f,.098f},
          {.125f,.055f,.067f},{.134f,.023f,.037f}},color,0,0,16);
       loft(p,x,up,z,{{-.111f,.072f,.057f,-.076f},{-.058f,.103f,.089f,-.044f},
          {.035f,.104f,.096f,-.031f},{.076f,.095f,.125f,.002f},{.119f,.074f,.083f},
          {.139f,.011f,.017f}},hair,0,0,14);
       bool open=fmodf(clock+index*1.19f,3.81f)>.116f;
       for(int k:{-1,1}){
          oval(ht(.093f*k,-.026f,.012f),.017f,.026f,.02f,color);
          V a=ht(.016f*k,.021f,.123f),b=ht(.049f*k,.028f,.108f),c=ht(.064f*k,.023f,.094f);
          g.pole(a,b,.0031f*scale,hair,4,.0047f*scale);g.pole(b,c,.0047f*scale,hair,4,.0019f*scale);
          if(open){
             oval(ht(.038f*k,-.006f,.117f),.014f,.0051f,.0041f,porcelain.tint(.78f));
             oval(ht(.037f*k,-.006f,.122f),.0048f,.0058f,.0031f,dark);
          }
          g.pole(ht(.023f*k,-.007f,.125f),ht(.055f*k,-.002f,.106f),.0019f*scale,dark,4);
          g.pole(ht(0,-.083f,.128f),ht(.024f*k,-.078f,.121f),.0027f*scale,cheeks,5,.0016f*scale);
          if(index%4==1){
             oval(ht(.105f*k,-.013f,.005f),.036f,.046f,.049f,hat);
             V q=ht(.127f*k,-.02f,.012f);
             for(int a=0;a<=7;a++){
                float v=.5f*pi*a/7;
                V u=ht(.119f*k*cosf(v),.163f*sinf(v),.004f);
                g.pole(q,u,.011f*scale,hat,5);q=u;
             }
             oval(ht(.074f*k,-.093f,-.104f),.053f,.124f,.054f,hair);
          }
       }
       oval(ht(0,-.044f,.129f),.013f,.019f,.014f,color);
       if(index%4!=1){
          loft(p,x,up,z,{{.037f,.113f,.144f},{.067f,.124f,.151f},{.116f,.111f,.125f,-.009f},
             {.173f,.064f,.092f,-.037f},{.188f,.023f,.048f,-.046f}},hat,.082f);
          loft(p,x,up,z,{{.037f,.118f,.141f},{.042f,.134f,.162f},{.086f,.131f,.159f},
             {.095f,.114f,.145f}},index%2?hat:coat,.075f);
          if(index%3)oval(ht(0,.205f,-.06f),.047f,.049f,.051f,trim);
       }
       return;
    }
    // Knit hood, raised seams and a contrasting lining.
    loft(p,x,up,z,{{-.177f,.142f,.12f,-.073f},{-.122f,.151f,.136f,-.038f},{-.03f,.146f,.149f,-.042f},{.053f,.141f,.153f,-.027f},{.098f,.117f,.124f,-.019f},{.138f,.085f,.09f,-.023f},{.161f,.025f,.034f,-.024f},{.161f,.003f,.005f,-.024f}},coat,.057f);
    for(int sign:{-1,1}){
       V last=ht(0,.102f,.101f);
       int n=detailed?38:10;
       for(int i=1;i<=n;i++){
          float u=i*1.f/n,ang=2.38f*u;
          V point=ht(sign*.118f*sinf(ang),.143f*cosf(ang)-.042f,.098f-.014f*u);
          g.pole(last,point,.023f*scale,trim,6);
          if(detailed)g.pearl(point,V{.022f,.027f,.028f}*scale,trim.tint(.66f+unit(i)*.42f),6,4);
          last=point;
       }
    }
    // Original winter festival mask with a sculpted porcelain muzzle, two lacquer motifs and silk cords.
    auto mask=[&](float u,float v){return ht(u*.104f,v*.11f-.005f,.118f+.042f*std::exp(-13*u*u-8*(v+.26f)*(v+.26f))-.041f*u*u-.024f*v*v);};
    int rows=detailed?21:7,cols=detailed?29:10;
    for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
       auto point=[&](int a,int b){float v=b*2.f/rows-1,u=(2.f*a/cols-1)*sqrtf(sat(1-v*v));return mask(u,v);};
       auto a=point(i,j),b=point(i+1,j),c=point(i+1,j+1),d=point(i,j+1);
       g.sheet(a,b,c,d,porcelain);
    }
    for(float s:{-1.f,1.f}){
       V a=ht(s*.027f,.071f,.096f),b=ht(s*.104f,.16f,.074f),c=ht(s*.118f,.019f,.066f);
       g.tri(a,b,c,porcelain);g.tri(a,b,p,hair);g.tri(c,b,p,coat);
       g.tri(lerp(a,c,.18f)+z*.007f,lerp(b,a,.23f)+z*.007f,lerp(c,a,.14f)+z*.007f,scarf);
       for(int line=0;line<3;line++){
          V last{};
          for(int j=0;j<=14;j++){
             float t=j/14.f;float xx=.135f+t*.623f;
             float y=.038f+.128f*t*t+(line==1?.12f+.07f*sinf(t*pi):line==2?-.185f+.041f*cosf(t*pi):-.059f*sinf(t*pi));
             V q=mask(s*xx,y)+z*.005f;
             if(j)g.pole(last,q,(line?.0032f:.0026f+.006f*sinf(t*pi))*scale,line?scarf:dark,5);
             last=q;
          }
       }
       g.pearl(ht(s*.107f,-.053f,.092f),V{.012f,.013f,.012f}*scale,metal,7,5);
       V tassel=ht(s*.127f,-.199f,.068f+.018f*cosf(clock+s));
       g.pole(ht(s*.107f,-.058f,.092f),tassel,.004f,scarf,6,.01f);
    }
    g.pearl(mask(0,-.26f)+z*.003f,V{.015f,.008f,.006f}*scale,dark,8,5);
    g.pearl(mask(0,.45f)+z*.006f,V{.009f,.019f,.006f}*scale,metal,8,5);
 }
 V build(bool hold){
    rt=yawed(X,turn);ft=yawed(Z,turn);
    int color=index%3;
    auto fabric=Surface{V{1.43f,1.21f,.936f},11,.018f,.68f};
    auto red=Surface{V{.826f,.029f,.028f},12,.103f,.48f};
    auto blue=Surface{V{.062f,.152f,.226f},12,.09f,.57f};
    coat=color==0?fabric:color==1?red:blue;
    if(scene==hetouScene&&index>0)coat=hetou::guestCoat(index);
    trim=Surface{{1.49f,1.36f,1.13f},11,.031f,.652f};
    scarf=color==1?blue:red;
    if(scene==hetouScene&&index>0)scarf=hetou::guestCoat(index+3);
    trousers={{.054f,.068f,.113f},13,.023f,.711f};
    float bounce=(.019f+.029f*run)*(-cosf(gait*2))*stride;
    root=(Y*(.0033f*sinf(clock*1.76f)+bounce-.04f*stride-.047f*run*stride)+rt*(.031f*stride*sinf(gait)))*scale;
    root+=Y*(-.482f*crouch-.114f*land-.055f*flight)-ft*(.046f*crouch);
    V pelvis=hip(0,.941f,-.021f);
    leg(-1,pelvis);leg(1,pelvis);
    float twist=.168f*stride*cosf(gait)+.027f*sinf(clock*.91f);
    rt=yawed(rt,twist);ft=yawed(ft,twist);
    float lean=run*stride*.081f+crouch*.232f;
    loft(hip(0,0,0),rt,Y,ft,{{.627f,.247f,.204f,-.047f},{.659f,.245f,.198f,-.042f},{.856f,.231f,.169f,-.019f},{.98f,.204f,.158f,0},{1.112f,.171f,.131f,0},{1.19f,.173f,.143f,.017f},{1.285f,.196f,.159f,.017f+lean},{1.355f,.219f,.142f,.011f+lean},{1.417f,.199f,.129f,lean},{1.451f,.114f,.126f,lean}},coat,.032f+.013f*stride,stride,detailed?34:14);
    loft(hip(0,0,0),rt,Y,ft,{{.611f,.251f,.211f,-.052f},{.642f,.253f,.211f,-.052f},{.658f,.25f,.204f,-.049f}},trim,.041f,.036f*stride);
    loft(hip(0,0,0),rt,Y,ft,{{1.035f,.198f,.154f},{1.046f,.196f,.151f},{1.091f,.192f,.15f},{1.104f,.19f,.149f}},boot);
    for(int i=0;i<5;i++){
       float y=1.36f-.119f*i;
       V q=hip(.013f,y,.171f+lean*(i==0));
       g.pearl(q,V{.017f,.017f,.011f}*scale,metal,9,6);
       g.pole(q-rt*.043f,q+rt*.05f,.005f,hair,6);
    }
    root+=ft*lean;
    arm(-1,false);V hand=arm(1,hold);
    head();
    loft(hip(0,0,0),rt,Y,ft,{{1.347f,.174f,.194f,-.028f},{1.397f,.193f,.21f,-.014f},{1.435f,.171f,.204f,-.006f},{1.471f,.176f,.181f,0},{1.503f,.147f,.172f,0}},scarf,.089f);
    for(int j=0;j<2;j++){
       V last=hip(j?-.068f:.04f,1.43f,-.201f);
       V left=last-rt*.053f,right=last+rt*.053f;
       for(int i=1;i<=22;i++){
          float t=i/22.f;
          auto p=hip((j?-.068f:.04f)+(.18f+.065f*j)*sinf(t*1.18f)+.092f*t*sinf(t*5+clock*2),1.43f-t*(j?.57f:.716f)+.17f*t*stride,-.203f+.064f*sinf(3*t)-.235f*t*t-.296f*t*stride-.041f*t*cosf(t*6+clock*2+j));
          float gust=wind*(.037f+.011f*cosf(3.7f*clock-t*5.91f+j));
          p+=(rt*(gust*dot(X,rt))+Y*(.014f*abs(wind))-ft*(.011f*abs(wind)))*(scale*t*t);
          V axis=(rt*cosf(t*1.12f)+ft*sinf(t*1.12f))*(.062f*scale);
          g.sheet(left,right,p+axis,p-axis,i==19||i==21?metal:scarf,.3f,.084f);
          if(detailed){
             g.pole(right,p+axis,.0031f,metal,4);
             if(i==22)for(int k=0;k<12;k++){auto a=p+axis*(k/6.f-1);g.pole(a,a-Y*(.046f+.045f*unit(k))-ft*.048f,.0029f,scarf,4);}
          }
          left=p-axis;right=p+axis;last=p;
       }
    }
    return hand;
 }
};
}
#include "hetou_crowd.inl"
float Walker::floor(int id,V p){
 if(id==hetouScene)return hetou::floorAt(p);
 if(id==parkScene)return gardens::floorAt(p);
 if(id==4)return bank::level(p.z);
 if(id==0&&p.z>=9.51f&&fabsf(p.x)<2.72f)return 1.45f-.191f*clamp(int((p.z-9.51f)/.41f),0,5);
 return id>=2&&p.z>-.83f?1.48f:1.45f;
}
V Walker::allowed(int id,V from,V p){
 if(id==hetouScene)return hetou::constrain(from,p);
 if(id==parkScene)return gardens::constrain(from,p);
 float sign=p.x<0?-1.f:1.f;
 if(id==0){
   p.z=clamp(p.z,-12.78f,11.76f);
   p.x=clamp(p.x,-37.1f,37.1f);
   if(p.z>8.86f&&fabsf(p.x)>2.417f){
      if(from.z<=8.86f)p.z=8.86f;
      else p.x=sign*2.417f;
   }
   for(auto c:posts){c.x*=sign;pushAway(p,c,.291f);}
   if(fabsf(p.z+7.18f)<.77f){
      for(float a:{3.9f,11.f,17.f,25.f,29.f})if(fabsf(fabsf(p.x)-a)<1.69f)p.z=-7.18f+(from.z>-7.18f?.782f:-.782f);
   }
 }else if(id==1){
    p.z=clamp(p.z,-11.71f,8.02f);p.x=clamp(p.x,-8.41f,8.41f);
    for(float z:{-6.25f,-10.62f})pushAway(p,{sign*5.35f,z,.296f},.267f);
    if(p.z>-6.86f){
       if(fabsf(fabsf(p.x)-3.91f)<.407f){
         if(from.z<=-6.86f)p.z=-6.86f;else p.x=sign*(fabsf(from.x)>3.91f?4.329f:3.49f);
       }
       pushAway(p,{sign*5.35f,6.94f,.32f},.29f);pushAway(p,{sign*2.22f,8.3f,.276f},.293f);
    }
 }else if(id==4){
    using namespace bank;
    p.x=clamp(p.x,-edge+.512f,edge-.512f);
    p.z=clamp(p.z,rear+.532f,jetty-.328f);
    for(float x:bank::posts)pushAway(p,{sign*x,postZ,.481f},.291f);
    for(float x:lamps)pushAway(p,{sign*x,lanternZ,.237f},.291f);
    if(fabsf(p.z-seatZ)<.727f)for(float x:seats){
       float dx=fabsf(p.x)-x;
       if(fabsf(dx)>1.637f)continue;
       if(fabsf(from.z-seatZ)>=.724f)p.z=seatZ+(from.z>seatZ?.728f:-.728f);
       else p.x=sign*(x+(dx>0?1.638f:-1.638f));
    }
    if(p.z>rim-.503f&&fabsf(p.x)>half-.548f){
       if(from.z<=rim-.503f)p.z=rim-.503f;
       else p.x=sign*(half-.548f);
    }
 }else{
    p.z=clamp(p.z,-12.24f,8.76f);p.x=clamp(p.x,-4.42f,4.42f);
    if(p.z>-5.43f&&fabsf(p.x)>2.04f){
       if(from.z<=-5.43f)p.z=-5.43f;else p.x=sign*2.04f;
    }
 }
 p.y=floor(id,p);return p;
}
bool Walker::sight(int id,V p){
 if(id==hetouScene)return hetou::clearView(p);
 if(id==parkScene)return gardens::clearView(p);
 if(id==4){
    using namespace bank;
    float x=fabsf(p.x);V q{x,p.y,p.z};
    if(p.z<rear+.17f||x>edge-.193f||p.y<floor(id,p)+.16f)return false;
    for(float h:bank::posts){
       if(collides(q,{h,postZ,.27f}))return false;
       if(p.y>3.27f&&fabsf(p.z-postZ)<.65f&&fabsf(x-h)<1.52f)return false;
    }
    for(float h:lamps)if(collides(q,{h,lanternZ,.204f}))return false;
    if(p.y<paving+1.08f&&fabsf(p.z-seatZ)<.606f)
       for(float h:seats)if(fabsf(x-h)<1.549f)return false;
    if(x>half-.358f&&p.z>rim-.46f&&p.z<rim+.327f&&p.y<paving+1.19f)return false;
    if(fabsf(x-half)<.43f&&p.z>rim&&p.z<jetty+.44f&&p.y<level(p.z)+1.07f)return false;
    return true;
 }
 if(p.z< -14.15f||p.y<floor(id,p)+.148f)return false;
 float x=fabsf(p.x);
 if(id==0){
   for(auto c:posts)if(collides({x,0,p.z},c))return false;
   if(p.z< -12.89f)return false;
   if(p.y<2.49f&&fabsf(p.z+7.18f)<.64f)for(float a:{3.9f,11.f,17.f,25.f,29.f})if(fabsf(x-a)<1.56f)return false;
   if(p.y<2.518f&&((x>2.64f&&fabsf(p.z-9.32f)<.31f)||(fabsf(x-2.87f)<.29f&&p.z>9.1f&&p.z<12.22f)))return false;
 }else if(id==1){
   if(p.z< -12.74f||x>8.74f)return false;
   for(float cz:{-6.25f,-10.62f})if(collides({x,0,p.z},{5.35f,cz,.233f}))return false;
   if(collides({x,0,p.z},{5.35f,6.94f,.27f})||(x>4.16f&&x<5.71f&&p.z<7.49f&&p.y>4.32f))return false;
   if(p.y<2.64f&&((fabsf(x-3.91f)<.31f&&p.z>-6.66f)||(x>1.96f&&fabsf(p.z-8.4f)<.36f)))return false;
 }else if(p.z< -13.37f||x>4.68f||(x>2.2f&&p.y<2.89f&&p.z>-5.16f&&p.z<9.24f)||(x>3.3f&&p.z>1.6f&&p.z<8.91f))return false;
 return true;
}
void Walker::reset(int id){
 float a=camera.aspect;*this={};camera.aspect=a;feet.y=floor(id,feet);
 if(id==hetouScene)pitch=.107f;
 if(id==parkScene)pitch=gardens::frontAngle;
}
void Walker::look(float x,float y,bool overhead){
 // Keep a stable horizontal basis just below the zenith.
 yaw=wrap(yaw+x);pitch=clamp(pitch-y,-1.19f,overhead?pi*.5f-.002f:1.42f);
}
bool Walker::jump(){
 if(airborne)return false;
 airborne=true;riseSpeed=3.956f;landing=0;
 return true;
}
void Walker::move(const Settings& cfg,float dt,float forward,float strafe,bool sprint){
 dt=min(dt,.096f);clock+=dt;
 V direction=yawed(V{strafe,0,forward},yaw);
 float desired=sprint?4.85f:2.04f;
 if(len(direction)>1)direction=norm(direction);
 velocity=lerp(velocity,direction*desired,1-expf(-dt*(airborne?3.84f:14.f)));
 float speed=len(velocity);
 if(speed>.051f){
   float target=atan2f(velocity.x,velocity.z);
   facing+=wrap(target-facing)*(1-expf(-dt*12.1f));
   facing=wrap(facing);
 }
 V old=feet;
 bool inFlight=airborne;
 int n=1+int(max(speed,abs(riseSpeed))*dt/.065f);
 float slice=dt/n;
 for(int i=0;i<n;i++){
    float y=feet.y;
    feet=allowed(cfg.scene,feet,feet+velocity*slice);
    if(airborne){
       constexpr float gravity=9.81f;
       float altitude=y+riseSpeed*slice-.5f*gravity*slice*slice;
       riseSpeed-=gravity*slice;
       if(altitude>feet.y||riseSpeed>0)feet.y=max(altitude,feet.y);
       else{
          airborne=false;landing=sat(-riseSpeed/4.23f);
          riseSpeed=0;landings++;
       }
    }
 }
 landing*=expf(-dt*11.7f);
 flight=lerp(flight,airborne?1.f:0.f,1-expf(-dt*(airborne?9.81f:20.f)));
 if(!airborne&&flight<.005f)flight=0;
 V shift=feet-old;shift.y=0;
 float distance=len(shift);
 float stepSpeed=distance/max(dt,.001f);
 run=lerp(run,sat((stepSpeed-2.05f)/2.36f),1-expf(-dt*9));
 walk=lerp(walk,airborne?0.f:sat(stepSpeed/.98f),1-expf(-dt*14));
 float stride=lerp(1.65f,2.71f,run);
 int before=int(walkPhase/pi);
 if(!inFlight)walkPhase+=distance*tau/stride;
 if(int(walkPhase/pi)!=before)steps++;
 if(walkPhase>tau*6)walkPhase-=tau*6;
 spring=(spring+(inFlight?0:feet.y-old.y))*expf(-dt*14);
}
void Walker::updateCamera(const Settings& s,float dt,float aspect){
 camera.aspect=aspect;camera.zoom=zoom;camera.yaw=yaw;camera.pitch=pitch;
 float wave=cosf(walkPhase*2)*walk;
 V p=feet+Y*(1.533f-spring-.011f*wave-.097f*landing-.036f*flight);
 if(s.third){
    float height=max(.0f,feet.y-floor(s.scene,feet));
    p.y-=height*.739f;
    float distance=clamp(5.84f/zoom,1.32f,9.51f);
    V end=p-camera.dir()*distance+camera.right()*(.257f*distance)+camera.up()*(distance*.127f);
    end.y=max(floor(s.scene,end)+.41f,end.y);
    auto v=end-p;float limit=len(v);
    for(float r=.23f;r<=limit;r+=.083f)if(!sight(s.scene,p+v*(r/limit))){limit=max(.19f,r-.096f);break;}
    arm=min(limit,arm+dt*5.9f);
    camera.eye=p+norm(v)*arm;
    camera.zoom=1+(.093f*(zoom-1));
 }else{
    camera.eye=p+Y*(.119f-.014f*wave)+camera.front()*.044f;
 }
}
void Walker::pose(Frame& f,const Settings& s,bool wand,const Ignition* local){
 f.center={feet.x,s.scene>=parkScene?floor(s.scene,feet)+.16f:1.61f,feet.z+1.04f};
 if(s.third&&s.view==0&&arm>.67f){
    Body person{f.actors,feet,sinf(yaw-facing)*.66f,facing,clock,walkPhase,walk,run,0,true};
    person.inclination=clamp(pitch*.64f,-.41f,.69f);
    person.scene=s.scene;person.wind=s.wind;person.flight=flight;person.land=landing;
    hand=person.build(wand);f.feet[0]={feet,1-.82f*flight};
 }
 if(s.visitors&&s.scene==hetouScene){hetou::crowd(f,s,*this,local?&local->boxes:nullptr);return;}
 if(s.visitors){
   int n=s.scene==0||s.scene==4||s.scene==parkScene?5:s.scene==1?3:2;
   for(int i=0;i<n;i++){
      float along=(s.scene==parkScene?(i<2?9.f:26.f):s.scene==4?36.f:s.scene==0?27.f:s.scene==1?6.9f:3.46f);
      float t=clock*(1.13f+.23f*unit(10+i))+2*along*unit(79+i);
      float d=fmodf(t,4*along);
      float x=along-fabsf(d-2*along);
      float z=s.scene==0?(i<2?4.82f+.966f*i:-12.25f+(i-2)*.823f):s.scene==1?-9.66f+i*.878f:-9.8f+i*1.061f;
      if(s.scene==0&&i<2)x=(i==0?1:-1)*(10.8f+(x+along)*.37f);
      if(s.scene==4){
         z=i<2?5.11f+i*.663f:-12.815f+1.025f*i;
         if(i<2)x=(i==0?1:-1)*(8.61f+(x+along)*.505f);
      }
      if(s.scene==parkScene){
         z=i<2?3.57f+.65f*i:i==2?-15.91f:i==3?85.48f:99.26f;
         if(i<2)x=(i==0?1:-1)*(10.16f+(x+along));
      }
      V p={x,s.scene==parkScene?gardens::courtLevel(z):1.45f,z};
      if(len(p-feet)<1.66f)p.z+=(p.z>feet.z?1:-1)*smooth(1.66f,0,len(p-feet))*.96f;
      p=allowed(s.scene,p,p);
      V relative=p+Y*1.2f-camera.eye;
      if(len(relative)<.953f||(dot(relative,norm(camera.dir()))>0&&len(relative)<1.64f))continue;
      float turn=(d<2*along?1.f:-1.f)*pi*.5f;
      if((s.scene==0||s.scene==4||s.scene==parkScene)&&i==1)turn=-turn;
      float gait=t*4.865f+i;
      Body visitor{f.actors,p,-turn*.41f,turn,clock,gait,(s.scene==0||s.scene==4)&&i<2?.423f:.86f,0,1+(i%2),false};
      visitor.scale=.925f+.137f*unit(i+75);
      visitor.scene=s.scene;visitor.wind=s.wind;
      visitor.inclination=.136f+.129f*sinf(clock*.61f+i*3.13f);
      V handPoint=visitor.build(true);f.feet[i+1]={p,.86f};
      if(s.scene==parkScene){
         V tip=handPoint+Y*.33f+V{.063f*sinf(gait),0,-.04f};
         f.actors.pole(handPoint,tip,.011f,{Straw*.5f},6);
         f.actors.pearl(tip,{.045f,.072f,.045f},{i%2?Straw:Ice,0,0,.51f,2.2f},8,5);
         f.star(tip,.33f,i%2?Straw:Ice,.29f,2);
         continue;
      }
      V bulb=handPoint-Y*.246f+X*(.063f*sinf(gait));
      f.actors.pole(handPoint,bulb,.0045f,{V{.138f,.025f,.013f}},5);
      f.actors.pearl(bulb,{.116f,.103f,.116f},{V{1,.076f,.01f},7,0,.46f,2.2f},12,7);
      f.star(bulb,.58f,Peach,.244f,2);
   }
 }
}

void Walker::castBody(Frame& f,const Settings& s,float lean){
 if(s.view||!s.shadow||(s.third&&arm>.67f))return;
 // The first-person eye lives inside the hood. Keep the full silhouette in shadow
 // passes without drawing the inside of the coat or obstructing the view.
 f.visibleIndices=(u32)f.actors.indices.size();
 Body self{f.actors,feet,0,walk>.24f?facing:yaw,clock,walkPhase,walk,run,0,false};
 self.crouch=lean;self.inclination=clamp(pitch*.72f,-.62f,.66f);
 self.scene=s.scene;self.wind=s.wind;self.flight=flight;self.land=landing;self.build(false);
 f.feet[0]={feet,1-.82f*flight};
}
