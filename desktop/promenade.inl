// Architecture on the land side of the four promenades. All measurements are in world metres.
namespace {
void bench(Geo& g,V root){
 auto p=[&](float x,float y,float z){return root+V{x,y,z};};
 for(float s:{-1.f,1.f}){
   for(float d:{-1.f,1.f}){
     V foot=p(s*1.04f,.01f,d*.259f);
     g.timber(foot,p(s*1.04f,.43f,d*.187f),.072f,.075f,iron);
     g.box(foot,{.15f,.034f,.146f},iron);
   }
   g.timber(p(s*1.04f,.408f,-.33f),p(s*1.04f,.408f,.33f),.085f,.084f,iron);
   g.timber(p(s*1.04f,.412f,-.223f),p(s*1.04f,.946f,-.352f),.061f,.078f,iron);
   g.timber(p(s*1.04f,.699f,-.32f),p(s*1.04f,.659f,.239f),.077f,.042f,brass);
   g.pole(p(s*1.04f,.423f,.194f),p(s*1.04f,.664f,.194f),.025f,iron);
 }
 for(int i=0;i<7;i++)g.box(p(0,.471f,.271f-.089f*i),{2.61f,.058f,.077f},polewood.tint(.95f+.11f*(i%2)));
 for(int i=0;i<4;i++)g.box(p(0,.588f+.101f*i,-.228f-.026f*i),{2.61f,.082f,.059f},polewood);
}
void oldBank(Scene& sc,V origin,int number,int levels,u32 seed,bool crown){
 Geo& g=sc.mesh;Rng rng{seed};
 float w=number*3.65f,h=5.74f+(levels-1)*3.81f;
 auto p=[&](float x,float y,float z=0){return origin+V{x,y,z};};
 auto wall=Surface{V{1.42f,1.147f,.807f}*rng.range(.54f,1.2f),3,.014f,.48f};
 auto mould=wall.tint(1.62f);
 auto beams=iron.tint(.69f);
 g.box(p(0,h*.5f,-7.01f),{w,h+1,14},wall,0,4.3f);
 for(int k=0;k<=levels;k++){
    float y=k?5.74f+(k-1)*3.81f:0;
    g.box(p(0,y+.09f,.09f),{w+.21f,.21f,.54f},mould,0,2);
    g.box(p(0,y+.214f,.119f),{w+.16f,.062f,.58f},lit(Amber,k==1||k==levels?1.32f:.19f));
    if(k==levels||k==1){
      g.box(p(0,y+.30f,.041f),{w+.412f,.187f,.98f},mould,0,2);
      g.box(p(0,y+.476f,0),{w+.52f,.171f,1.24f},mould);
      for(float x=-w/2+.35f;x<w/2;x+=.52f)g.box(p(x,y-.104f,.17f),{.227f,.316f,.317f},mould);
    }
 }
 for(int i=0;i<number;i++){
    float x=(i+.5f)*3.65f-w*.5f;
    V base=p(x,0,.035f);
    auto glow=lit(Pearl*rng.range(.44f,.94f),.74f);
    auto trim=brass.tint(.72f);
    g.box(base+Y*1.78f,{2.415f,3.19f,.066f},glow);
    for(int j=0;j<14;j++){
       auto at=[&](int t,float r){float a=t*pi/14;return base+V{cosf(a)*r,3.36f+sinf(a)*r,.015f};};
       auto a=at(j,1.215f),b=at(j+1,1.215f);
       g.tri(a,b,at(0,0),glow);g.timber(a,b,.254f,.146f,mould);
       if(j%2==0)g.pole(a+Z*.061f,at(0,0)+Z*.061f,.027f,beams,5);
       g.timber(at(j,1.44f),at(j+1,1.44f),.226f,.081f,wall);
    }
    for(int sign:{-1,1}){
       auto a=base+X*(1.195f*sign)+Z*.044f;
       g.box(a+Y*1.76f,{.136f,3.26f,.218f},mould);
       g.box(a+Y*3.34f,{.275f,.198f,.29f},mould);
    }
    for(int j=-2;j<=2;j++)g.box(base+Y*1.765f+Z*.061f+X*(j*.398f),{.052f,3.18f,.107f},beams);
    for(float y:{.56f,2.67f,3.35f})g.box(base+Y*y+Z*.087f,{2.363f,.105f,.088f},beams);
    for(int k=1;k<levels;k++){
       float y=5.81f+(k-1)*3.81f;
       auto q=p(x,y+1.838f,.051f);
       Surface glass=rng.f()<.27f?Surface{V{.007f,.025f,.045f},0,.38f,.15f}:lit(rng.f()<.82f?Pearl:Silver,rng.range(.09f,.96f));
       g.box(q,{1.842f,2.44f,.104f},glass);
       for(int j:{-1,1}){
          g.box(q+X*(j*.985f),{.153f,2.49f,.279f},mould);
          g.box(q+Y*(j*1.27f),{2.34f,.188f,.453f},mould);
       }
       g.box(q+Z*.107f,{.091f,2.44f,.105f},beams);
       g.box(q+Y*.571f+Z*.107f,{1.84f,.066f,.066f},beams);
       if((i+k)%4==0){
          g.box(q-Y*.928f+Z*.473f,{2.31f,.058f,.067f},trim);
          for(int b=-6;b<=6;b++)g.box(q-Y*1.11f+Z*.473f+X*(b*.18f),{.036f,.372f,.036f},iron);
       }
    }
 }
 for(int i=0;i<=number;i++){
    float x=i*3.65f-w*.5f;
    V a=p(x,0,.263f);
    g.box(a+Y*2.69f,{.614f,5.33f,.65f},wall);
    for(int k=1;k<11;k++)g.box(a+Y*(k*.474f),{.691f,.435f,.717f},mould);
    g.pole(a+Y*6.1f,a+Y*(h-.26f),.376f,mould,10,.317f);
    for(float y:{.26f,.59f,5.01f,5.324f,6.27f,h-.47f,h-.22f})g.box(a+Y*y,{.917f,.259f,.918f},mould);
    for(float y:{.65f,5.461f,6.49f,h-.67f})ring(g,a+Y*y,.43f,.062f,lit(Pearl,.987f));
 }
 if(crown){
    V start=p(0,h+.36f,-3);
    float rc=min(6.73f,w*.31f);
    g.pole(start,start+Y*2.1f,rc,mould,28);
    for(int i=0;i<15;i++){
       float a=i*pi/30,b=(i+1)*pi/30;
       g.pole(start+Y*(2.1f+rc*sinf(a)),start+Y*(2.1f+rc*sinf(b)),rc*cosf(a),roof,28,max(.061f,rc*cosf(b)));
       for(int k=0;k<18;k++){
         V d=polar(k*tau/18)*(rc+.06f);
         g.pole(start+d*cosf(a)+Y*(2.1f+rc*sinf(a)),start+d*cosf(b)+Y*(2.1f+rc*sinf(b)),.05f,lit(Amber,.7f),4);
       }
    }
    g.pole(start+Y*(rc+2),start+Y*(rc+5),.16f,brass,9,.05f);
    bulb(g,start+Y*(rc+5),.116f);
 }
}
void promenadeCity(Scene& sc){
 Geo& g=sc.mesh;
 auto asphalt=Surface{V{.177f,.186f,.204f},6,.021f,.265f};
 g.box({0,.82f,-28},{214,1.1f,26},asphalt,0,4);
 for(float z:{-14.44f,-25.94f})g.box({0,1.43f,z},{214,.31f,1.23f},granite);
 for(int i=0;i<51;i++)g.box({i*4.06f-102.f,1.38f,-20.71f},{1.87f,.036f,.117f},ivory);
 for(float s:{-1.f,1.f}){
   for(float a:{3.9f,11.f,17.f,25.f,29.f})bench(g,{s*a,1.45f,-7.18f});
   for(float a:{7.1f,20.1f,33.1f})lanternPost(sc,{s*a,1.45f,-6},true,true);
   for(int k=0;k<5;k++){
      V p{s*(5.46f+k*8.73f),1.45f,-13.88f};
      g.box(p+Y*.29f,{3.42f,.58f,1.46f},granite);
      g.box(p+Y*.55f,{3.62f,.129f,1.59f},granite.tint(1.44f));
      g.box(p+Y*.61f,{3.43f,.045f,1.42f},fir);
      tree(g,p+Y*.41f,5.46f+unit(k)*1.71f,k+10,false);
      for(int j=0;j<63;j++){
        float t=j/63.f;
        V q=p+Y*(1.45f+t*4.19f)+polar(t*41.61f+s)*((1-t)*1.336f+.12f);
        bulb(g,q,.029f,Amber,4.2f);
      }
   }
   railing(g,{s*37.65f,1.45f,-14},{s*37.65f,1.45f,9.37f},true);
   g.box({s*73,1.24f,-2.67f},{60,.34f,23.9f},asphalt);
   for(int k=0;k<4;k++)lanternPost(sc,{s*(45.f+k*9),1.45f,6},false,false);
 }
 Rng rnd{238};
 for(int k=-3;k<=3;k++){
    int number=k%2?7:8;
    auto base=V{k*28.53f,1.39f,-28.57f-rnd.f()*3.45f};
    oldBank(sc,base,number,4+rnd.pick(4),rnd.next(),k%2==0);
    lanternPost(sc,base+Z*3.98f,false,true);
 }
 for(int i=0;i<23;i++){
    g.box({(i-11)*3.55f,1.47f,-13.37f},{.11f,.11f,.11f},lit(Pearl,1.5f));
 }
}
}
void Scene::promenade(){
 if(id==0){promenadeCity(*this);return;}
 auto& g=mesh;
 // Other shores share a central inn with fully modelled pillars, sills, paper windows and porch.
 const bool oriental=id==1,winter=id==2;
 Surface wood=oriental?lacquer:polewood;
 float width=oriental?29.2f:15.8f;
 float z=oriental?-13.56f:-14.21f;
 float high=winter?6.78f:oriental?7.56f:3.68f;
 auto at=[&](float x,float y,float d=0){return V{x,1.45f+y,z+d};};
 Rng rng{191};
 g.box(at(0,-.48f,-7.6f),{94,1.61f,13.2f},winter?snow:granite,0,3);
 g.box(at(0,high*.5f,-4.1f),{width,high,8.2f},oriental?ivory:wood,0,2.72f);
 int n=oriental?10:6;
 for(int j=0;j<(high>4?2:1);j++){
   float y=j*high*.5f,b=(j+1)*high/(high>4?2:1);
   for(int i=0;i<=n;i++){
     float x=width*(float(i)/n-.5f);
     auto p=at(x,y,.132f);
     g.pole(p,at(x,b,.132f),.177f,wood,14);
     for(float h:{.25f,.64f,2.63f,2.84f})ring(g,p+Y*h,.191f,.064f,oriental?brass:iron);
     if(i==n)continue;
     float span=width/n-.416f;
     V w=p+X*(width/n*.5f)+Y*1.53f;
     g.box(w,{span,2.394f,.056f},lit(Pearl,rng.range(.34f,.72f)));
     for(int k=-1;k<=1;k++)g.box(w+X*(span*.265f*k)+Z*.083f,{.061f,2.405f,.073f},wood);
     for(float pos:{-1.16f,-.256f,.68f,1.192f})g.box(w+Y*pos+Z*.082f,{span,.099f,.099f},wood);
     if(!j){
       auto d=w-Y*.943f+Z*.123f;
       g.box(d,{span,.849f,.154f},wood);
       for(float s:{-1.f,1.f}){
         g.box(d+X*(s*.247f*span)+Z*.106f,{span*.387f,.68f,.091f},polewood);
         g.pole(w+X*(s*.122f)+Z*.128f-Y*.451f,w+X*(s*.122f)+Z*.128f-Y*.037f,.034f,brass,10);
       }
     }
     if(oriental){
       for(int k=-6;k<=6;k++)g.box(w+X*(span*k/13.3f)+Y*.957f+Z*.072f,{.029f,.425f,.05f},wood);
       for(float k:{-1.f,1.f})g.box(w+X*(span*.393f*k)+Z*.061f+Y*.181f,{.034f,.95f,.053f},wood);
     }
     auto hook=at(x+width/n*.5f,b-.139f,.962f);
     g.pole(hook,hook-Y*.49f,.017f,iron,5);
     if(oriental)silk(g,hook-Y*.73f,.246f,false);
     else{
        auto l=hook-Y*.54f;g.pole(l-Y*.131f,l+Y*.131f,.115f,lit(Amber,1.91f),10);g.pole(l+Y*.131f,l+Y*.21f,.164f,iron,10,.042f);
     }
     if(!j){
       lamps.push_back({hook-Y*.64f,oriental?Peach:Pearl,oriental?4.77f:5.46f});
       points.push_back({hook-Y*.64f,Amber,.58f});
     }
   }
   g.box(at(0,b-.24f,.474f),{width+.61f,.294f,1.46f},wood);
   g.box(at(0,b-.419f,.567f),{width+.62f,.081f,1.37f},brass);
   if(oriental){
      auto roofPt=[&](float x,float t){return at(x*(width*.55f),b+.411f*(1-t)*(1-t)+.48f*powf(fabsf(x),9.f)*t,1.77f*t);};
      for(int i=0;i<148;i++){
         float x=i/74.f-1;
         for(int k=0;k<5;k++){
            float t=k/5.f;
            V a=roofPt(x,t),b0=roofPt(x+1/74.f,t),c=roofPt(x+1/74.f,t+.2f),d=roofPt(x,t+.2f);
            g.sheet(a,b0,c,d,roof);g.pole(a,d,.067f,tile,7);
         }
         g.timber(roofPt(x,1),roofPt(x+1/74.f,1),.153f,.095f,wood);
      }
   }
 }
 if(oriental){
   for(float s:{-1.f,1.f}){
     g.box({s*18.f,.52f,-3.1f},{18.04f,1.851f,23.82f},plank,0,3.6f);
     railing(g,{s*8.9f,1.45f,-12.61f},{s*8.9f,1.45f,8.41f},false);
     for(int i=0;i<4;i++){
       V p{s*5.35f,1.45f,2.49f-i*4.37f};
       if(i>=2){
         g.pole(p,p+Y*4.21f,.166f,wood,16);
         g.box(p+Y*.25f,{.49f,.52f,.49f},granite);
         g.timber(p+Y*4.17f,p+Y*4.17f+Z*4.59f,.296f,.21f,wood);
       }
       V top=p+Y*4.125f;g.pole(top,top-Y*.45f,.016f,brass,6);
       if(i<2){silk(g,top-Y*.799f,.337f,true);points.push_back({top-Y*.799f,Peach,.57f});}
       pagoda(*this,{s*(13.75f+i*.56f),1.45f,3.44f-6.24f*i},3.13f,i%2+1,pi*.25f);
       if(i==1||i==2)tree(g,{s*11.17f,1.44f,5.f-7.82f*i},7.53f,i*10,false);
     }
     pagoda(*this,{s*18.6f,1.26f,-23.f},5.51f,5,pi*.25f);
   }
 }else{
   float h=high+.12f;
   float top=high+(winter?5.2f:2.8f);
   g.tri(at(-width*.5f,h),at(width*.5f,h),at(0,top),wood,{},5);
   for(float s:{-1.f,1.f}){
      V end=at(s*width*.56f,h-.39f,-3.716f),peak=at(0,top,-3.716f);
      g.timber(end,peak,10.32f,.36f,wood);
      if(winter)g.timber(end+Y*.347f,peak+Y*.347f,10.62f,.423f,snow);
      for(int j=0;j<23;j++)bulb(g,lerp(end,peak,j/23.f)+Z*5.232f,.052f,Pearl,3);
      g.timber(at(s*width*.452f,h-.13f,.203f),at(0,top-.54f,.203f),.168f,.178f,polewood);
      railing(g,{s*4.83f,1.46f,-13.62f},{s*4.83f,1.46f,-5.01f},false,true);
      lanternPost(*this,{s*4.96f,1.45f,-6.01f},false,false);
      mountain(g,{s*14,-1.5f,-15},{11.37f,4,22.64f},13,winter);
      g.box({s*17,1.02f,-23.4f},{24.63f,.79f,36},winter?snow:plank,0,3);
      for(int k=0;k<18;k++){
        auto p=V{s*rng.range(8.5f,34.8f),1.21f,rng.range(-32,-9)};
        if(winter)tree(g,p,rng.range(7,16.8f),90+k,true);
        else if(k<6)palmTree(g,p,rng.range(1.13f,1.91f),s*.99f,k+27);
      }
   }
   auto center=at(0,h+1.125f,.039f);g.pearl(center,{.69f,.69f,.063f},lit(Amber,1.64f));
   for(int j=0;j<32;j++){
      auto q=[&](int i){float t=i*tau/32;return center+V{.72f*cosf(t),.72f*sinf(t),.08f};};
      g.pole(q(j),q(j+1),.067f,wood,6);
   }
   g.box(center+Z*.141f,{1.46f,.066f,.06f},wood);g.box(center+Z*.141f,{.066f,1.46f,.06f},wood);
   if(!winter)for(int j=0;j<7;j++){
      V a=at(-4.77f,3.77f,.828f),b={4.98f,5.21f,-6.04f};
      if(j==0)g.rope(a,b,1.1f,.017f,iron,25);
      auto v=(j+.42f)/7;
      auto q=lerp(a,b,v)-Y*(4*v*(1-v)*1.1f);
      bulb(g,q,.064f,Amber,2.98f);points.push_back({q,Amber,.396f});
   }
 }
}
