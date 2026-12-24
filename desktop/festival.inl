// Ascending fan salvos and falling shells. The near bank is independently offset in depth.
void Engine::tiara(Shot a,int motif,bool finale){
 float k=a.k;
 int count=finale?11:9;
 int rays=finale?19:13;
 for(int i=0;i<count;i++){
    float u=(i*2.f/(count-1))-1;
    V base=a.port(127*u,.51f,-21+12*u*u);
    float offset=motif%3==0?.128f*i:motif%3==1?.92f*fabsf(u):.65f*(1-fabsf(u));
    V color=motif%4==0?Ice:motif%4==1?Rose:motif%4==2?Jade:Silver;
    if(motif==7)color=Palette[(i+2)%8];
    V tail=motif%3==1?Gold:motif%3==2?Straw:Silver;
    if(art.hue)color=art.hue==8?Palette[(i+motif)%8]:art.primary;
    if(art.accent)tail=art.accent==8?Palette[(i+motif+3)%8]:art.secondary;
    after(offset,[=,this]{
       float height=(finale?46:31)*(1.19f-.34f*fabsf(u))*(1+.213f*sinf(i*2.7f));
       for(int j=0;j<rays;j++){
          float v=j*2.f/(rays-1)-1;
          float angle=v*(finale?.76f:.547f)+(motif%3==0?.26f*u:motif%3==1?-.318f*u:.117f*u);
          V end=a.vec(height*sinf(angle),height*cosf(angle),rng.range(-5,6));
          if(a.placed)end+=Y*13.67f+a.vec(48*u,0,27*sinf(pi*u+v*1.12f));
          float time=1.35f+.39f*(1-fabsf(v));
          float drag=.786f;
          float q=(1-expf(-time*drag))/drag;
          V velocity=(end+Y*(k*19*(time-q)/drag))/q;
          auto& s=star(base,velocity+rng.jitter()*k*3.17f,j%3?color:tail,time*rng.range(1.17f,1.61f),
              time*.954f,rng.range(.466f,.767f)*k,.138f*k);
          s.glitter=1.73f;s.noise=.422f;s.tail=tail;s.drag=drag;s.fall=k*19;
          s.brightness=.815f;
          if(!art.hue&&!art.accent){s.second=j%3?color:Silver;s.change=.29f+.063f*unit(s.seed);}
          if(j%4==0&&finale)after(time,[=,this]{bouquet(base+end,color,21,10,k,.67f);});
       }
       flare(base,tail,.139f,.713f,k*9,flash);
       if(i%2==0)smoulder(base,color,k);
       sound(Sound::Lift,base,.238f,rng.range(1.1f,1.54f));
       if(i%3==1)sound(Sound::Tick,base,.244f,rng.range(.77f,1.03f));
    },true);
 }
}
// The festival variation adds multiple banks of colour-changing chrysanthemums to the silver forest.
// The towers of comets and low fans are timed to frame the canopy without obscuring the centre.
void Engine::grandTree(Shot a){
 auto gala=[&](float t,float x,float height,float scale,float z,V front,V second,V core,int style){
    auto b=a.offset(x,0,z,scale);
    b.p.y=a.placed?a.p.y+(height-88)*a.k:a.base.y+height*a.k;
    b.base=a.port(.68f*x,0,z*.91f);
    float time=1.48f+height*.0024f;
    after(t,[=,this]{
       whip(b,b.p,Gold,time,.977f,1.19f);sound(Sound::Lift,b.base,.412f,rng.range(.8f,1.1f));
       smoulder(b.base,front,b.k);
       after(time,[=,this]{
          V main=art.hue?art.primary:front,hue=art.accent?art.secondary:second;
          float k=b.k;
          sound(Sound::Burst,b.p,min(1.19f,.84f*k),.91f/sqrtf(k));
          flashAt(b,main,.826f);
          int n=int((style==2?388:267)*density);
          for(int j=0;j<n;j++){
             float h=(j+rng.range(.03f,.98f))/n*2-1;
             float phase=j*2.399963f+rng.range(-.052f,.052f);
             V axis=polar(phase)*sqrtf(sat(1-h*h))+Y*h;
             float phi=atan2f(h,dot(axis,a.right));
             float length=(style==2?74:58)*rng.range(.929f,1.033f);
             float drag=1.16f;
             float petals=.5f+.5f*cosf((style==1?7:12)*phi+.11f*x);
             bool tracer=petals>.73f;
             if(style==1)length*=.841f+.227f*petals;
             V speed=(axis*length*drag+Y*(style==2?13:9))*k;
             float lifespan=rng.range(2.3f,3.51f)*(style==2?1.29f:1);
             V col=tracer?core:main;
             auto& s=star(b.p,speed,col,lifespan,tracer?1.41f:style==2?1.34f:.627f,
                k*rng.range(.376f,.661f),k*rng.range(.084f,.157f));
             s.drag=drag*rng.range(.941f,1.067f);s.fall=k*(style==2?15.7f:10.f);
             s.tail=tracer?Straw:lerp(main,hue,.331f);
             s.head=col;s.second=tracer?hue:main;s.third=tracer?core:hue;
             s.change=.213f+.159f*petals;s.finish=.493f+.137f*sinf(phi*3);
             s.noise=.362f;s.glitter=tracer?1.21f:.58f;s.brightness=tracer?1.32f:.927f;
             if(j%5==3)s.strobe=31.1f+.77f*(j%19);
             if(j%17==2){
                float travel=.56f+.32f*rng.f();V point=s.position(travel,wind);
                after(travel,[=,this]{
                   puff(point,Y*3+rng.jitter()*4,lerp(core,White,.71f),k*rng.range(6,11),rng.range(3.64f,6.22f),.127f);
                   if(style==2)bouquet(point,hue,24,23,k*.662f,1.53f);
                });
             }
          }
          for(int j=0;j<147;j++){
             V d=rng.sphere()*k*rng.range(34,46);
             auto& s=star(b.p,d,core,rng.range(1.606f,2.524f),.234f,.656f*k,.099f*k);
             s.drag=1.47f;s.glitter=.414f;s.brightness=1.26f;
          }
          after(.43f,[=,this]{sound(Sound::Crackle,b.p,.36f,.817f);});
          if(style==2){
             after(.72f,[=,this]{sound(Sound::Thunder,b.p,.524f,.731f);});
             for(int j=0;j<20;j++){
                float phi=tau*j/20;
                auto q=b.offset(68*cosf(phi),61*sinf(phi),rng.range(-12,14),.288f);
                after(1.19f+.26f*cosf(5*phi),[=,this]{
                   bouquet(q.p,j%2?main:core,57,61,q.k,1.44f);
                   if(j%4==0)sound(Sound::Tick,q.p,.274f);
                });
             }
          }
       });
    },true);
 };
 after(.04f,[=,this]{tiara(a,1);},true);
 for(float side:{-1.f,1.f}){
    gala(.31f,side*134,98,.715f,39,side<0?Red:Ice,Silver,Gold,1);
    gala(2.69f,side*98,116,.789f,52,side<0?Violet:Rose,Ice,Straw,0);
 }
 gala(1.42f,0,127,.953f,68,Gold,Rose,Silver,1);
 after(3.77f,[=,this]{tiara(a,0);},true);
 for(float side:{-1.f,1.f})gala(5.827f,side*147,92,.763f,24,Ice,Jade,Silver,1);
 after(7.48f,[=,this]{tiara(a,2);},true);
 gala(7.138f,0,137,1.149f,77,Silver,Gold,Ice,2);
 for(float side:{-1.f,1.f})gala(9.61f,side*89,113,.93f,51,Rose,Ice,Straw,1);
 after(11.28f,[=,this]{tiara(a,7);},true);
 for(int j=0;j<5;j++){
    float x=j-2.f;
    gala(11.48f+.23f*j,x*69,114-16*fabsf(x),.54f,27,Palette[(j+1)%8],Gold,Silver,0);
 }
 for(float side:{-1.f,1.f})gala(13.814f,side*121,117,.91f,55,Red,Silver,Gold,0);
 gala(13.979f,0,121,1.281f,56,Gold,Silver,Red,2);
 after(14.21f,[=,this]{tiara(a,3,true);},true);
 after(15.55f,[=,this]{tiara(a,1);},true);
}

