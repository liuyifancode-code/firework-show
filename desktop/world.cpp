#include "core.h"
#include "hetou.h"
static Vertex makeVert(V p,V n,V2 uv,Surface s){return {p,n,s.c,uv,s.id,s.metal,s.rough,s.ao,s.glow};}
void Geo::tri(V a,V b,V c,Surface m,V n,float scale){
 if(dot(n,n)<.001f)n=norm(cross(b-a,c-a));
 u32 k=(u32)points.size();
 points.push_back(makeVert(a,n,{0,0},m));points.push_back(makeVert(b,n,{scale,0},m));points.push_back(makeVert(c,n,{scale*.5f,scale},m));
 indices.insert(indices.end(),{k,k+1,k+2});
}
void Geo::quad(V a,V b,V c,V d,V na,V nb,V nc,V nd,Surface mat,float u0,float v0,float u1,float v1){
 u32 k=(u32)points.size();
 points.push_back(makeVert(a,na,{u0,v0},mat));points.push_back(makeVert(b,nb,{u1,v0},mat));points.push_back(makeVert(c,nc,{u1,v1},mat));points.push_back(makeVert(d,nd,{u0,v1},mat));
 indices.insert(indices.end(),{k,k+1,k+2,k,k+2,k+3});
}
void Geo::sheet(V a,V b,V c,V d,Surface m,float u,float v,V n){
 if(dot(n,n)<.001f)n=norm(cross(b-a,d-a));
 quad(a,b,c,d,n,n,n,n,m,0,0,u,v);
}
static void cuboid(Geo& g,V o,V x,V y,V z,Surface m,float tile) {
 float w=len(x)*2/tile,h=len(y)*2/tile,d=len(z)*2/tile;
 for(int k:{-1,1}){
   auto p=o+x*float(k);
   g.sheet(p-z-y,p+z-y,p+z+y,p-z+y,m.tint(.96f),d,h);
   p=o+y*float(k);
   g.sheet(p-x-z,p+x-z,p+x+z,p-x+z,k>0?m:m.tint(.69f),w,d);
   p=o+z*float(k);
   g.sheet(p-x-y,p+x-y,p+x+y,p-x+y,m,w,h);
 }
}
void Geo::box(V p,V s,Surface m,float angle,float tile){
 cuboid(*this,p,yawed(X,angle)*(.5f*s.x),Y*(.5f*s.y),yawed(Z,angle)*(.5f*s.z),m,tile);
}
void Geo::timber(V a,V b,float w,float h,Surface m,float tile){
 auto f=norm(b-a);auto side=norm(cross(f,fabsf(f.y)>.998f?Z:Y));auto up=norm(cross(side,f));
 cuboid(*this,(a+b)*.5f,(b-a)*.5f,up*(h*.5f),side*(w*.5f),m,tile);
}
void Geo::pole(V a,V b,float r,Surface m,int sides,float r2){
 if(r2<0)r2=r;
 auto delta=b-a,f=norm(delta);auto x=norm(cross(f,fabsf(f.y)>.98f?Z:Y)),z=cross(f,x);
 float shape=(r-r2)/max(.0001f,len(delta));
 V last=x;
 for(int i=1;i<=sides;i++){
   float t=tau*i/sides;V next=x*cosf(t)+z*sinf(t);
   V n=norm(last+f*shape),m2=norm(next+f*shape);
   quad(a+last*r,a+next*r,b+next*r2,b+last*r2,n,m2,m2,n,m,float(i-1)/sides,0,float(i)/sides,len(delta));
   last=next;
 }
 if(f.y>.45f&&r2>.018f&&r2>len(delta)*.025f){
   V last=x;
   for(int i=1;i<=sides;i++){float t=tau*i/sides;V next=x*cosf(t)+z*sinf(t);tri(b,b+last*r2,b+next*r2,m,f);last=next;}
 }
}
void Geo::pearl(V p,V r,Surface mat,int sides,int rings){
 for(int j=0;j<rings;j++){
   auto sample=[&](int k,int s){float h=pi*(float(k)/rings-.5f);return polar(tau*s/sides)*cosf(h)+Y*sinf(h);};
   for(int i=0;i<sides;i++){
     V a=sample(j,i),b=sample(j,i+1),c=sample(j+1,i+1),d=sample(j+1,i);
     quad(p+r*a,p+r*b,p+r*c,p+r*d,a,b,c,d,mat,float(i)/sides,float(j)/rings,float(i+1)/sides,float(j+1)/rings);
   }
 }
}
void Geo::rope(V a,V b,float drop,float r,Surface m,int steps){
 V last=a;
 for(int i=1;i<=steps;i++){
   float t=float(i)/steps;V p=lerp(a,b,t)-Y*(4*t*(1-t)*drop);
   pole(last,p,r,m,6);last=p;
 }
}
namespace {
constexpr Surface iron{{.029f,.04f,.061f},0,.71f,.244f},steel{{.251f,.305f,.372f},0,.83f,.225f},brass{{.71f,.347f,.085f},0,.84f,.186f},gold{{.97f,.576f,.124f},0,.73f,.215f};
constexpr Surface granite{White*1.4f,3,.04f,.32f},plank{V{1,1.05f,1.31f},1,.08f,.388f},polewood{White,4,.05f,.42f};
constexpr Surface lacquer{{2.25f,.85f,.64f},2,.08f,.26f},vermilion{{.38f,.022f,.009f},0,.15f,.326f};
constexpr Surface roof{{.055f,.071f,.096f},0,.117f,.43f},tile{{.117f,.138f,.152f},0,.28f,.46f};
constexpr Surface ivory{{.69f,.617f,.51f},0,.02f,.64f},snow{{.7f,.83f,.975f},0,0,.79f},fir{{.019f,.087f,.058f},0,0,.71f};
constexpr V Amber{1,.376f,.079f},Pearl{1,.703f,.328f};
Surface lit(V c,float power=2.7f){return {c,0,0,.51f,power};}
V add(V p,float x,float y,float z){return p+V{x,y,z};}
void bulb(Geo& g,V p,float r,V c=Amber,float brightness=3.2f){
 g.pearl(p,{r,r,r},lit(c,brightness),6,4);
}
void ring(Geo& g,V p,float r,float h,Surface m){
 g.pole(p-Y*(h*.5f),p+Y*(h*.5f),r,m,24);
}
void silk(Geo& g,V p,float s,bool fine){
 auto k=Surface{{1,.056f,.006f},7,0,.43f,1.77f};
 g.pearl(p,V{1.03f,.914f,1.03f}*s,k,fine?48:10,fine?22:6);
 for(float sign:{-1.f,1.f}){
    V o=p+Y*(s*sign*.903f);
    g.pole(o-Y*(.099f*s),o+Y*(.099f*s),s*.424f,vermilion,fine?24:8);
    if(fine)for(float b:{-.069f,.056f})ring(g,o+Y*(b*s),s*.431f,s*.038f,gold);
 }
 if(!fine)return;
 for(int i=0;i<24;i++){
   float angle=tau*i/24;
   V direction=polar(angle);
   auto at=[&](float a){return p+Y*(s*.922f*sinf(a))+direction*(s*1.034f*cosf(a));};
   for(int j=0;j<16;j++)g.pole(at(-1.24f+j*.155f),at(-1.24f+(j+1)*.155f),s*.0085f,i%3?vermilion:gold,4);
 }
 for(int i=0;i<38;i++){
    V d=polar(tau*i/38);
    g.pole(p-Y*s+d*(s*.106f),p-Y*(s*(1.982f+unit(i)*.19f))+d*(s*.127f)+X*(s*.089f),s*.011f,i%4?vermilion:brass,4);
 }
 ring(g,p-Y*(s*1.28f),s*.124f,s*.105f,gold);
 g.pearl(p-Y*(s*1.128f),V{.145f,.182f,.145f}*s,gold,12,7);
}
void lanternPost(Scene& sc,V root,bool festive,bool twin){
 auto& g=sc.mesh;
 float height=festive?3.07f:3.745f;
 auto u=root+Y*height;
 g.pole(root,u,.085f,iron,24,.048f);
 for(auto a:{V{0,.09f,.29f},V{.09f,.148f,.231f},V{.147f,.22f,.196f},V{.22f,.485f,.163f},V{.49f,.67f,.153f},V{.68f,.736f,.119f},V{.74f,.911f,.096f}}){
    g.pole(root+Y*a.x,root+Y*a.y,a.z,iron,18,a.z*(a.y-a.x>.14f?.78f:.96f));
    ring(g,root+Y*a.y,.975f*a.z,.017f,brass);
 }
 for(float a:{1.f,1.14f,height-.59f,height-.18f,height-.133f,height-.011f})ring(g,root+Y*a,.10f-a*.006f,.038f,brass);
 float side=root.x>0?-1.f:1.f;
 if(festive){
    V o=u+X*(side*.713f);
    g.pole(u-X*(side*.18f),o+X*(side*.17f),.045f,iron,12);
    g.pole(u-Y*.43f,o-X*(side*.25f),.025f,brass,8);
    g.pole(o,o-Y*.24f,.013f,iron,6);
    silk(g,o-Y*.55f,.321f,true);
    sc.lamps.push_back({o-Y*.55f,{1,.089f,.024f},2.28f});
    sc.points.push_back({o-Y*.55f,{1,.06f,.015f},.76f});
 }
 if(twin){
    for(float s:{-1.f,1.f}){
      V a=u-Y*.64f,b=u+X*(s*.46f);
      for(int k=0;k<11;k++) {
        auto arc=[&](float t){return a+X*(s*.46f*sinf(t*pi*.5f))+Y*(.64f*(1-cosf(t*pi*.5f)));};
        g.pole(arc(k/11.f),arc((k+1)/11.f),.029f,iron,6);
      }
      g.pole(u,b,.023f,iron,8);
    }
 }
 for(int k=twin?-1:0;k<=(twin?1:0);k++){
   V base=u+X*(k*.46f)+Y*((twin&&!k)?.245f:0);
   g.pole(base-Y*.28f,base,.052f,iron,12);
   g.pole(base,base+Y*.088f,.068f,iron,12,.145f);
   g.pole(base+Y*.089f,base+Y*.441f,.123f,lit(Pearl,3.8f),6,.193f);
   for(int i=0;i<6;i++){
      auto a=polar(tau*i/6);g.pole(base+Y*.078f+a*.124f,base+Y*.44f+a*.199f,.011f,iron,6);
   }
   ring(g,base+Y*.444f,.228f,.036f,brass);
   g.pole(base+Y*.445f,base+Y*.603f,.245f,iron,8,.04f);
   g.pearl(base+Y*.64f,{.047f,.067f,.047f},brass);
   sc.points.push_back({base+Y*.24f,Pearl,.65f});
   if(k==0)sc.lamps.push_back({base+Y*.285f,Pearl,twin?13.1f:6.8f});
 }
}
void railing(Geo& g,V a,V b,bool modern,bool ropes=false){
 int n=std::max(1,(int)round(len(a-b)/1.96f));V d=norm(b-a);
 for(int i=0;i<=n;i++){
    V p=lerp(a,b,float(i)/n),q=lerp(a,b,float(i+1)/n);
    if(ropes){
       g.pole(p-Y*1.7f,p+Y*.858f,.135f,polewood,12,.109f);
       for(int k=0;k<3;k++)ring(g,p+Y*(.646f+k*.037f),.129f,.034f,ivory.tint(.44f));
       if(i<n)g.rope(p+Y*.697f,q+Y*.697f,.14f,.028f,ivory.tint(.47f));
       continue;
    }
    if(modern){
       g.pole(p,p+Y*.801f,.043f,iron,14);
       for(auto h:{.064f,.118f,.708f,.804f})ring(g,p+Y*h,.073f,.044f,brass);
       g.pearl(p+Y*.909f,{.086f,.102f,.086f},brass);
       if(i<n){
          for(float j:{.135f,.711f,.802f})g.pole(p+Y*j,q+Y*j,j>.75f?.033f:.019f,j>.75f?brass:iron,12);
          for(int j=1;j<12;j++){
            V r=lerp(p,q,float(j)/12);
            g.pole(r+Y*.14f,r+Y*.717f,.012f,iron,6);
            if(j%2)g.pearl(r+Y*.518f,{.024f,.053f,.024f},brass,6,4);
          }
       }
    }else{
       g.box(p+Y*.45f,{.171f,.936f,.171f},lacquer);
       g.box(p+Y*.15f,{.204f,.30f,.204f},granite);
       g.box(p+Y*.94f,{.204f,.068f,.204f},brass);
       g.pearl(p+Y*1.04f,{.082f,.094f,.082f},gold);
       if(i<n){
          g.timber(p+Y*.74f,q+Y*.74f,.13f,.11f,lacquer);
          for(int k=0;k<2;k++)g.timber(p+Y*(.23f+k*.32f),q+Y*(.23f+k*.32f),.052f,.073f,lacquer);
          for(int j=1;j<12;j++){
            V r=lerp(p,q,j/12.f);g.box(r+Y*.415f,{.037f,.414f,.041f},lacquer);
          }
       }
    }
 }
}
void tree(Geo& g,V p,float height,int seed,bool snowy){
 Rng rnd{u32(9017+seed)};
 g.pole(p,p+Y*height,.023f*height,{V{.171f,.082f,.041f},16,0,.74f},8,.002f*height);
 int levels=height>9?15:13;
 int branches=height>9?8:7;
 for(int j=0;j<levels;j++){
    float y=.153f+j*(.847f/levels);
    float w=powf(1-y,.786f)*height*.308f;
    for(int i=0;i<branches;i++){
       auto d=polar(tau*i/branches+j*2.393f+rnd.range(-.224f,.224f));auto side=cross(Y,d);
       auto a=p+Y*(y*height);
       auto b=a+d*(w*rnd.range(.65f,1.21f))-Y*w*rnd.range(.065f,.54f);
       V offset=Y*(.1f*w),head=b-Y*(.08f*w),last=a+offset;
       V breadth=side*(w*.447f);
       Surface leaf{fir.c*rnd.range(.71f,1.41f),snowy?18.f:17.f,0,.75f,0,.53f+y*.44f};
       g.sheet(head-breadth,head+breadth,last+breadth,last-breadth,leaf);
       if(seed<50||!snowy){
         auto up=(side*.16f+Y*.39f)*w;
         g.sheet(head-up,head+up,last+up,last-up,leaf.tint(.89f));
         g.pole(a,b-Y*(.02f*w),.014f*w,polewood,4,.003f*w);
       }
    }
 }
}
void palmTree(Geo& g,V root,float scale,float bend,int seed){
 Rng rnd{u32(146+seed)};
 V start=root;
 for(int i=0;i<26;i++){
   float t=(i+1)/26.f;V p=root+V{bend*t*t,5.38f*t,.67f*t}*scale;
   g.pole(start,p,(.171f-.053f*t)*scale,polewood.tint(.71f+.29f*rnd.f()),9,(.15f-.057f*t)*scale);start=p;
 }
 for(int k=0;k<19;k++){
    V dir=polar(2.39996f*k);V ortho=cross(dir,Y);float rad=scale*rnd.range(2.1f,3.61f),h=rnd.range(-1.9f,1.27f);
    V a=start;
    auto sample=[&](float t){return start+dir*(t*rad)+Y*((1.02f*sinf(t*2.79f)+h*t)*scale);};
    for(int i=1;i<=27;i++){
       float t=i/27.f;V m=sample(t);g.pole(a,m,.018f*scale*(1.1f-t),fir,4);
       for(int s:{-1,1}){
         float w=powf(max(0.f,sinf(t*3.08f)),.7f)*scale*rnd.range(.336f,.646f);
         auto b=m+(ortho*(float(s))+dir*(.49f+.88f*t)-Y*(.32f+rnd.f()*.74f))*w;
         Surface leaf={{.035f,.136f,.048f},8,0,.53f};
         g.sheet(a,m,b,b+(a-m)*rnd.range(.18f,.63f),leaf.tint(.66f+.74f*rnd.f()));
       }
       a=m;
    }
 }
}
void mountain(Geo& g,V p,V r,u32 seed,bool snowTop=false){
 auto at=[&](int i,int j){
    float a=(i%52)*tau/52;
    float h=j/13.f;
    float n=sin(a*5.0f+.58f*h)+.44f*cos(a*11-h*3.1f);
    float k=1-h*h+.088f*n*(1-h)+.08f*(unit(seed+i%52+j*524)-.5f)*(1-h);
    return p+(polar(a)*k+Y*(h+.22f*h*(1-h)*n))*r;
 };
 for(int i=0;i<52;i++)for(int j=0;j<13;j++){
   V a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
   auto n=norm(cross(b-a,d-a));auto col=Surface{V{.53f,.59f,.65f},5,0,.68f};
   if(snowTop&&fabs(n.y)>.37f)col=snow.tint(.825f);
   g.quad(a,b,c,d,n,n,n,n,col,i*.22f,j*.18f,(i+1)*.22f,(j+1)*.18f);
 }
}
}
void Scene::foreground(){
 auto& g=mesh;
 constexpr float surface=1.45f;
 Surface rock={{.95f,.98f,1.12f},6,.057f,.161f};
 Surface land=id==0?rock:id==2?snow.tint(.86f):plank;
 float width=id==0?86:id==1?18:10;
 float length=id==0?9.61f:8.81f;
 g.box({0,surface-.93f,(length-15)*.5f},{width,1.86f,length+15},land,0,id==0?2.94f:2.5f);
 if(id==2||id==3)g.box({0,surface-.034f,4.20f},{5,.126f,10.04f},plank,0,2.66f);
 for(float s:{-1.f,1.f}){
   if(id==0){
     V p{s*6.1f,surface,7.4f};lanternPost(*this,p,true,true);
     for(int k=0;k<4;k++)lanternPost(*this,p+X*(s*8.3f*(k+1)),false,false);
     railing(g,{s*2.87f,surface,9.32f},{s*37,surface,9.32f},true);
     railing(g,{s*2.87f,surface,9.32f},{s*2.87f,surface,12.15f},true);
     g.box({s*17.1f,surface+.071f,9.32f},{28.52f,.152f,.45f},granite.tint(.84f),0,1.2f);
     g.box({s*4.8f,surface+.002f,6.61f},{.12f,.018f,5.6f},brass);
     g.box({s*6.1f,surface+.045f,7.4f},{1.1f,.14f,1.1f},granite);
     for(int i=0;i<6;i++){
        float z=9.7f+i*.41f,y=surface-.106f-i*.191f;
        g.box({0,y,z},{5.72f,.205f,.425f},granite,0,1.1f);
        g.box({s*2.87f,y,z},{.38f,1.05f,.42f},granite);
        g.box({s*2.87f,y+.526f,z},{.41f,.03f,.43f},brass);
     }
     for(int i=0;i<23;i++){
       float x=s*(3.44f+i*1.65f);
       g.box({x,surface+.151f,9.124f},{.53f,.024f,.033f},lit(Amber,2.86f));
     }
   }
   if(id==1){
     V p{s*5.35f,surface,6.94f};
     g.pole(p,p+Y*4.6f,.203f,lacquer,28,.177f);
     g.box(p+Y*.28f,{.60f,.56f,.60f},granite);
     for(float h:{.51f,.60f,2.97f,3.36f,3.68f,4.07f})ring(g,p+Y*h,.224f,.051f,brass);
     for(float h:{3.66f,4.17f})g.timber(p+Y*h,p+Y*h-Z*10,.31f,.265f,lacquer);
     V hook=p-X*(s*.79f)+Y*4.23f;
     g.timber(p+Y*4.23f+X*(.48f*s),hook-X*(s*.28f),.16f,.16f,lacquer);
     g.timber(p+Y*3.27f,hook,.122f,.15f,brass);
     g.pole(hook,hook-Y*.60f,.015f,vermilion);
     V center=hook-Y*1.01f;silk(g,center,.478f,true);
     lamps.push_back({center,{1,.107f,.035f},12.f});
     points.push_back({center,{1,.04f,.021f},1.29f});
     railing(g,{s*2.2f,surface,8.4f},{s*19,surface,8.4f},false);
     railing(g,{s*3.91f,surface,8.4f},{s*3.91f,surface,-6.5f},false);
     V box{s*2.22f,surface+.22f,8.3f};
     g.box(box,{.37f,.441f,.37f},lit(Amber,2.41f));g.box(box+Y*.256f,{.57f,.09f,.57f},roof);
     g.box(box+Y*.377f,{.339f,.155f,.339f},roof);g.pearl(box+Y*.493f,{.067f,.12f,.067f},brass);
     for(int a:{-1,1})for(int b:{-1,1})g.box(box+V{a*.19f,0,b*.19f},{.024f,.45f,.024f},iron);
     lamps.push_back({box-X*(s*.28f),Amber,1.49f});
   }
   if(id>=2){
      railing(g,{s*2.45f,surface,9.14f},{s*2.45f,surface,-5},false,true);
      V base={s*2.43f,surface+.994f,9.13f};
      g.pole(base-Y*.16f,base+Y*.17f,.122f,lit(Pearl,2.88f),8);
      ring(g,base-Y*.144f,.151f,.055f,iron);g.pole(base+Y*.17f,base+Y*.26f,.168f,iron,10,.049f);
      for(int i=0;i<5;i++)g.pole(base+polar(i*tau/5)*.133f-Y*.13f,base+polar(i*tau/5)*.133f+Y*.195f,.011f,iron,6);
      lamps.push_back({base,Pearl,2.41f});points.push_back({base,Pearl,.83f});
      if(id==2){
         for(int j=0;j<5;j++)tree(g,{s*(5.99f+.26f*j),.26f,6.08f-3.6f*j},6.9f+j*.65f,j+int(5*s),true);
         mountain(g,{s*9,-1.8f,1.2f},{5.56f,4.2f,14},99,true);
         for(int j=0;j<9;j++)g.pearl({s*(3.9f+unit(j)*1.1f),1.54f,8-j*.6f},{1.f,.276f,1.41f},snow,8,5);
      }else{
         for(int j=0;j<3;j++)palmTree(g,{s*(4.56f+1.8f*j),.36f,6.25f-j*3.88f},1.38f+j*.09f,s*(1.6f-j),int(s*15)+j);
         mountain(g,{s*16.f,-1.f,-1.5f},{13.6f,3.03f,10.6f},24);
      }
   }
 }
 promenade();
 nearCount=(u32)g.indices.size();
}
#include "park.inl"
#include "hetou.inl"
#include "shoreline.inl"
#include "promenade.inl"
#include "river.inl"

