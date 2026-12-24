// Virtual display props, illustrated independently of commercial products.
namespace parcelArt {
constexpr Surface gilded{{.993f,.51f,.153f},0,.756f,.254f},paperRed{{.749f,.021f,.013f},0,.11f,.386f};
constexpr Surface cloth{{.561f,.014f,.019f},12,.09f,.559f},blue{{.049f,.084f,.183f},12,.066f,.537f};
constexpr Surface black{{.014f,.014f,.017f},0,.08f,.481f};
constexpr Surface cord{{.166f,.51f,.139f},0,.015f,.73f};
constexpr Surface parchment{{.839f,.691f,.394f},0,.045f,.683f};
constexpr Surface handle{{.059f,.059f,.071f},0,.568f,.26f};
void hoop(Geo& g,V p,float r,float h,Surface s,int n=20){
   g.pole(p-Y*h*.5f,p+Y*h*.5f,r,s,n);
}
void graphic(Geo& g,V p,float yaw,float radius,float h,int id){
 V last{};
 for(int i=0;i<=64;i++){
    auto unitAt=[&](int j){return yawed(-Z,yaw+(0.5f-j/32.f)*pi);};
    V a=unitAt(i),b=unitAt(i+1);
    if(i==64)break;
    V u=p+a*radius,v=p+b*radius;
    float x=id%8,y=id/8;
    float lo=(x+.012f+(i%32)*(.976f/32))/8,hi=lo+.976f/(8*32);
    g.quad(u+Y*h,v+Y*h,v,u,a,b,b,a,{White*1.28f,19,.128f,.44f},lo,(y+.012f)/9,hi,(y+.988f)/9);
 }
}
}
V Parcel::fuse(float t)const{
 float h=height(),r=width();
 if(wand())return pt(.056f*(1-t),h-.024f*(1-t),-.055f*(1-t));
 if(paper())return lerp(pt(.344f,.036f,-.532f),roll(0),t)+Y*(.067f*sinf(pi*t));
 float start=.157f+r*.787f;
 if(tall())start=.249f;
 V first=pt(start,h*.63f,-r-.109f);
 V elbow=pt(r*1.12f,h*1.09f,-r-.087f);
 V corner=pt(r*.53f,h*1.13f,-r*.887f);
 V last=pt(0,h+.022f,0);
 float s=1-t;
 return first*(s*s*s)+elbow*(3*t*s*s)+corner*(3*t*t*s)+last*(t*t*t);
}
V Parcel::roll(int j)const{
 float u=j/52.f;
 float angle=-.956f+(id==E_roll?3.56f:2.56f)*tau*u;
 float r=.391f-.314f*u;
 if(id==E_dragon){angle=-1.18f+5.52f*u;r=.223f;}
 return pt(r*cosf(angle),.087f,r*sinf(angle));
}
void Parcel::model(Frame& frame,double now,bool selected)const{
 using namespace parcelArt;
 auto& g=frame.actors;float w=width(),h=height();
 float age=fired()?float(now-started):0;
 float f=lit()?sat(float(now-ignited)/fuseTime):0;
 V right=yawed(X,yaw),dir=yawed(Z,yaw);
 const Surface dyed=id==E_liuyang||id==E_meteor||id==E_azure||look.hue==4?blue:cloth;
 auto band=[&](float y,float r,float size,Surface m){hoop(g,pt(0,y,0),r,size,m,40);};
 if(paper()){
    band(.016f,.466f,.032f,paperRed);band(.033f,.463f,.007f,gilded);band(.039f,.452f,.01f,cloth);
    labelQuad(g,pt(0,.046f,0),right*.29f,dir*.29f,id,1.52f);
    for(int i=0;i<53;i++){
       if(fired()&&age>=beatTime(i))continue;
       int j=beatIndex(i);
       V p=roll(j),d=norm(p-at-Y*.087f);V u=p-d*.045f,v=p+d*.045f;
       if(j<52)g.pole(p,roll(j+1),.0071f,cord,5);
       g.pole(u,v,.0168f,j%3?paperRed:cloth,9);
       g.pole(u,u+d*.007f,.0171f,gilded,10);
       g.pole(v-d*.008f,v,.0172f,gilded,10);
       g.pole(v,v+d*.0015f,.014f,parchment,9);
    }
 }else if(fountain()||tall()||wand()){
    auto c=[&](float u){return pt(0,u,0);};
    band(.016f,w,.032f,handle);band(.033f,w*.98f,.012f,gilded);
    float body=wand()?.076f:tall()?.218f:h-.015f;
    g.pole(c(.037f),c(body),w*.88f,dyed,32);
    graphic(g,c(.044f),yaw,w*.891f,body-.049f,id);
    for(float a:{.042f,.052f,body-.018f,body-.003f})band(a,w*.898f,.008f,gilded);
    band(body+.006f,w*.89f,.011f,dyed);
    if(tall()){
       bool visible=!(fired()&&(id==E_step||id==E_rocket));
       band(body+.057f,.109f,.102f,handle);band(body+.116f,.118f,.019f,gilded);
       if(visible){
          g.pole(c(body+.111f),c(h-.091f),.084f,paperRed,20);
          graphic(g,c(body+.122f),yaw,.087f,h-body-.217f,id);
          band(h-.088f,.104f,.017f,gilded);
          if(id==E_step||id==E_rocket){
             g.pole(c(h-.087f),c(h+.015f),.106f,paperRed,24,.007f);
             for(int i=0;i<3;i++){
                auto p=polar(i*tau/3.f+yaw);
                g.tri(c(.472f)+p*.074f,c(.346f)+p*.176f,c(.346f)+p*.079f,dyed);
             }
          }else{
             g.pole(c(h-.088f),c(h),.079f,dyed,24);
             band(h-.005f,.081f,.009f,gilded);
          }
       }
    }
    if(wand()&&!fired()){
       g.pole(c(.041f),c(.34f),.0052f,handle,9);
       g.pole(c(.28f),c(h),.0098f,parchment,9);
    }
    if(fountain()){
       band(h-.002f,.098f,.018f,gilded);
       band(h+.009f,.082f,.009f,fired()?black:parchment);
       band(h+.016f,.041f,.013f,fired()?black:dyed);
    }
 }else{
    g.box(pt(0,h*.491f,0),{2*w,h*.96f,2*w},dyed,yaw);
    for(float y:{.016f,.038f,h-.024f,h-.009f})g.box(pt(0,y,0),{2*w+.006f,.009f,2*w+.006f},gilded,yaw);
    for(int j=0;j<4;j++){
       V across=yawed(X,yaw+j*pi*.5f);
       V front=yawed(-Z,yaw+j*pi*.5f);
       labelQuad(g,pt(0,h*.501f,0)+front*(w+.0023f),across*(w-.011f),Y*(h*.5f-.03f),id,fired()?.69f:1.43f);
       g.timber(pt(0,.015f,0)+front*w+across*w,pt(0,h-.008f,0)+front*w+across*w,.012f,.011f,gilded);
    }
    g.box(pt(0,h-.013f,0),{w*2,.022f,w*2},dyed,yaw);
    labelQuad(g,pt(0,h+.001f,0),right*(w-.019f),dir*(w-.019f),id,fired()?.385f:1.45f);
    for(float s:{-1.f,1.f})for(int d=0;d<2;d++){
       V v=d?right:dir,u=d?dir:right;
       V p=pt(0,h+.004f,0)+u*(w*.772f*s);
       g.timber(p-v*w,p+v*w,.019f,.005f,dyed);
       g.timber(p-v*w+Y*.003f,p+v*w+Y*.003f,.005f,.0019f,gilded);
    }
    band(h+.006f,.048f,.013f,gilded);band(h+.014f,.037f,.008f,fired()?black:paperRed);
 }
 if(!fired()){
    for(int i=0;i<36;i++){
       float u=i/36.f,v=(i+1)/36.f;
       if(v<=f)continue;
       g.pole(fuse(max(u,f)),fuse(v),.0079f,v<=f+.035f&&lit()?black:i%4?cord:parchment,7);
    }
    if(!lit()){
       V tip=fuse(0);
       g.pearl(tip,{.011f,.011f,.011f},parchment,8,5);
       if(selected){float pulse=.58f+.34f*sinf(float(now)*4.1f);
          frame.star(tip,.024f,Straw,pulse*1.54f);frame.star(tip,.164f,Gold,.128f*pulse,2);}
    }
 }
 if(fired()&&!paper()&&!wand()){
    V c=origin()+Y*.006f;
    for(int i=0;i<19;i++){
       auto p=c+polar(tau*i/19.f)*(.012f+.069f*unit(1+i));
       V d=polar(i*6.32f)*.019f;
       g.tri(p-d,p+Y*(.011f+.029f*unit(i)),p+d,i%4?black:cloth.tint(.51f));
    }
 }
}

