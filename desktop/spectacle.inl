// Original scores from observation of aerial shells, fans, smoke plumes and waterfalls.
// Stars and smoke are emitted at world-space coordinates and live independently of the camera.
void Engine::smoulder(V p,V tint,float k){
 if(art.fromBox){
    puff(p+Y*.12f,Y*1.17f+rng.jitter()*.49f,lerp(White,tint,.3f),4.2f*k,2.35f,.42f);
    flare(p+Y*.16f,tint,.093f,.243f,.39f,flash);
    return;
 }
 for(int m=0;m<6;m++){
    auto dir=rng.jitter();
    puff(p+dir*4*k,(dir*4+Y*5)*k,lerp(White,tint,.21f),rng.range(9,16)*k,rng.range(4,8),.38f);
 }
 flare(p+Y*1.4f,tint,.25f*k,.46f,11*k,flash);
}
void Engine::curlCloud(const Shot& a,bool halo){
 const float k=a.k;
 const V palette[]={Red,Violet,Peach,Gold,Jade,Teal,Rose,Ice,Straw};
 const int n=halo?35:57;
 for(int i=0;i<n;i++){
    float t=halo?i*tau/n:rng.f()*tau;
    float x=halo?51*sinf(t):rng.range(-101,101);
    float h=halo?41*cosf(t):rng.range(-22.f,32.f);
    float direction=halo?sinf(t):rng.range(-1,1);
    if(art.style==1){x=x*.548f+(i%2?1:-1)*48;h+=i%2?14:-7;}
    if(art.style==2){x=89*cosf(t);h=41*sinf(t)*cosf(t)+(halo?0:21);direction=sinf(2*t);}
    if(art.style==3){h+=21*cosf(t*5);x*=1.143f;direction+=cosf(t)*.318f;}
    auto b=a.offset(x,h,rng.range(-25,19),halo?.57f:.68f);
    b.base=a.port(halo?0:x*.8f);
    V color=tone(a,palette[(i*5+2)%9],i*3);
    float when=halo?1.036f+.075f*i:1.09f+rng.range(0,2.91f);
    float launch=rng.range(.99f,1.21f);
    after(max(0.f,when-launch),[=,this]{
       whip(b,b.p,lerp(color,White,.477f),launch,.937f,.745f);
       if(i%6==1){sound(Sound::Lift,b.base,.32f);smoulder(b.base,color,k);}
       after(launch,[=,this]{
          if(i%4==0){flare(b.p,lerp(color,Silver,.442f),.235f*k,.57f,19*k,flash);sound(Sound::Crackle,b.p,.192f);}
          auto d=b.vec(27*direction+(direction<0?-3:3),halo?12*cosf(t)+7:14,rng.range(-8,8));
          float high=halo?4:8;
          // A curved, expanding fringe of hot sparks outlines each plume.
          for(int p=0;p<29;p++){
             auto v=d+rng.jitter()*k*7.2f;
             auto& s=star(b.p,v,lerp(color,Straw,rng.range(.05f,.76f)),rng.range(1.6f,3.3f),.913f,.34f*k,.101f*k);
             s.drag=.674f;s.fall=rng.range(13,21)*k;s.noise=.42f;s.glitter=.561f;s.brightness=.89f;
             s.tail=color;
          }
          for(int j=0;j<14;j++){
            float l=j/13.f;
            auto target=b.p+d*(l*1.34f)-Y*k*(l*l*(halo?9:22));
            after(l*1.19f,[=,this]{
              V p=target+rng.jitter()*k*2.36f;
              puff(p,(d*.123f+Y*(3-7*l)*k)+rng.jitter()*1.92f,color,(high+3.62f*l)*k,rng.range(3.9f,6.35f),halo?.473f:.868f,true);
              if(j%5==1)flare(p,color,.074f,.78f,12*k);
            });
          }
       });
    },true);
 }
}
void Engine::feathers(const Shot& a,int id,int layer){
 bool blue=id==E_peacock||id==E_peak,fan=id==E_fan||id==E_goldfan;
 bool wing=id==E_wing,king=id==E_king;
 float k=a.k;
 int count=fan?96:wing?47:king?29:31;
 for(int i=0;i<count;i++){
    float u=float(i)/(count-1)*2-1;
    float s=layer%2?-u:u;
    float angle=s*(fan?1.18f:wing?1.03f:king?.72f:.694f);
    float spread=wing?fabsf(s):1;
    if(wing)angle=(std::signbit(s)?-1.f:1.f)*(.185f+.943f*spread);
    float extent=(fan?115.f:wing?98.f:king?112.f:100.f)*rng.range(.91f,1.064f);
    if(wing&&layer==0)extent*=.585f;
    if(blue)extent+=8*cosf(7*angle);
    if(fan)extent+=layer*6;
    if(art.style==1){angle*=.67f;extent*=.846f;}
    if(art.style==2){extent*=.88f+.15f*cosf(7*angle+1.7f*layer);angle+=.133f*cosf(layer*1.48f);}
    if(art.style==3)extent*=.94f+.11f*cosf((wing?11:6)*angle)+.073f*(layer%2);
    V dx=a.vec(sinf(angle)*extent,cosf(angle)*extent, rng.range(-10,9));
    float offset=wing?copysignf(6.1f,s):fan?s*2.57f:0;
    if(art.style==1)offset+=(i%2?1:-1)*48;
    if(art.style==2)offset+=sin(3*s+layer)*26;
    if(art.style==3)offset+=s*(layer%2?17:-29);
    V start=a.port(offset,.58f);
    if(a.placed){
       // Fan from the tube, preserving the span, tiers and wing profiles above it.
       dx=a.at(sinf(angle)*extent+.47f*offset,cosf(angle)*extent-73+layer*6,
               dot(dx,a.front)/k)-start;
    }
    float when=fan?.018f*layer+.0046f*i:blue?.038f*i+.001f:wing?.009f*i:king?.057f*i:0.f;
    after(when,[=,this]{
      V tip=blue?V{.065f,.271f,1}:king?V{.071f,.391f,1}:wing&&layer==0?Red:id==E_goldfan?Straw:Silver;
      V tail=blue?V{1,.369f,.054f}:king?V{.036f,.197f,1}:wing?(layer==0?Red:Gold):id==E_goldfan?Gold:Silver;
      tip=tone(a,tip,i);tail=tone(a,tail,i);
      float period=fan?2.13f:blue?3.37f:wing?2.42f:3.12f;
      float drag=fan?.618f:.429f;
      float fall=fan?12.6f:king?25.74f:22.6f;
      float peak=period*.716f;
      float delta=(1-expf(-drag*peak))/drag;
      V velocity=(dx+Y*(fall*k*(peak-delta)/drag))/delta;
      if(king)velocity+=a.vec(rng.range(-13,13),rng.range(-6,11),rng.range(-17,17));
      int rays=fan?3:king?2:wing?2:1;
      V atPeak=start+dx;
      for(int j=0;j<rays;j++){
         bool spark=j==0;
         auto& s=star(start,velocity+rng.jitter()*(k*(fan?1.96f:2.84f)),tip,
             period*rng.range(.811f,1.151f),fan?1.88f:blue?2.61f:2.06f,(spark?(blue||king?1.19f:.648f):.316f)*k,(fan?.188f:blue?.246f:.16f)*k);
         s.drag=drag;s.fall=fall*k;s.tail=tail;s.glitter=(fan?.817f:blue?1.18f:king?.31f:1.12f);s.noise=.26f;
         s.brightness=spark?(blue||king?1.36f:.977f):.44f;
         if(blue&&spark){
            Star blueDot=s;
            auto& thread=star(start,blueDot.speed,tip,period*rng.range(1.05f,1.28f),.74f,.89f*k,.105f*k);
            thread.drag=drag;thread.fall=fall*k;thread.brightness=1.09f;
         }
      }
      if(i%7==0){flare(start,tail,.095f,.399f,5.8f*k);sound(Sound::Lift,start,.197f,rng.range(.88f,1.31f));}
      if(i==0||i==13)smoulder(start,tail,k);
      if(wing&&layer>0&&i%3==0||id==E_peak&&i%4==3||fan&&i%4==0){
         after(peak,[=,this]{
            bouquet(atPeak,id==E_peak?Gold:tip,id==E_peak?83:fan?31:46,id==E_peak?32:11,k,id==E_peak?1.92f:1.05f);
            if(i%5==0||id==E_peak){sound(Sound::Tick,atPeak,.22f);flare(atPeak,tail,.191f,.44f,15*k);}
         });
      }
    },true);
 }
}
void Engine::plumage(Shot a,int id){
 int layers=id==E_fan?2:id==E_goldfan?2:id==E_king?5:id==E_wing?3:id==E_peak?3:5;
 float gap=id==E_goldfan?1.66f:id==E_fan?.98f:id==E_wing?.581f:id==E_peacock?1.495f:1.135f;
 if(art.style==3){layers++;gap*=.883f;}
 for(int j=0;j<layers;j++)after(gap*j,[=,this]{feathers(a,id,j);},true);
}
void Engine::drape(Shot a,int id){
 const float k=a.k;
 if(id==E_encore){
    for(int i=0;i<9;i++){
       V pos=a.at((i-4)*19.f,-3.46f*cosf(i*1.42f),i%2?9:0);
       if(art.style==1)pos.y+=k*13*(i%2?1:-1);
       if(art.style==2)pos.y+=k*21*sinf(i*.783f);
       if(art.style==3)pos.y+=k*(27-11*fabsf(i-4));
       auto b=a;b.k=.539f*k;b.p=pos;
       after(.047f*i,[=,this]{
          whip(b,pos,Rose,1.279f,1.41f,.657f);
          if(i%3==0)sound(Sound::Lift,a.base,.52f);
          after(1.28f,[=,this]{
             flashAt(b,i%2?Violet:Rose,.557f);
             sound(Sound::Burst,b.p,.31f,1.27f);
             shell(b,E_crown,Silver,105,61.f,5.82f,2.68f,1.02f);
             for(int j=0;j<27;j++){
                auto v=b.vec(rng.range(-21,21),rng.range(6,15),rng.range(-9,9));
                auto& s=star(b.p,v,Silver,rng.range(3.61f,5.73f),2.4f,.37f*k,.161f*k);
                s.fall=15.73f*k;s.drag=.647f;s.glitter=.84f;s.tail=lerp(Silver,Straw,rng.f()*.29f);
             }
          });
       },true);
    }
    return;
 }
 if(id==E_rain||id==E_milan||id==E_fish){
    int n=id==E_milan?4:id==E_fish?17:43;
    for(int i=0;i<n;i++){
       auto pos=a.offset(id==E_milan?(i==0?0:rng.range(-48,48)):rng.range(-87,87),rng.range(-26,29),rng.range(-21,29),1);
       if(id==E_fish)pos.p=a.at((i%9-4)*16,18-1.87f*abs(i%9-4),0);
       if(art.style==1)pos.p=a.at((i%2?1:-1)*(32+(i%7)*8),rng.range(-22,27),i%2?13:-13);
       if(art.style==2)pos.p=a.at(81*cosf(tau*i/n),41*sinf(tau*i/n),13*cosf(2*tau*i/n));
       if(art.style==3)pos.p.y+=k*(23-abs(dot(pos.p-a.p,a.right))*.33f);
       pos.base=a.placed?a.base:a.base+(pos.p-a.p)*V{.109f,0,.109f};
       float t=id==E_milan?i*1.67f:id==E_fish?.29f*i:i*.089f;
       after(t,[=,this]{
          V color=id==E_fish?Ice:id==E_milan?(i==1?Red:i==2?Violet:i==3?Rose:Gold):Straw;
          whip(pos,pos.p,color,1.43f,id==E_rain?.44f:.93f,.674f);
          if(i%3==0)sound(Sound::Lift,pos.base,.34f);
          after(1.43f,[=,this]{
            V c=tone(a,color,i);
            if(id==E_milan){
               flashAt(pos,c,.94f);sound(Sound::Burst,pos.p,.67f);
               shell(pos,E_chrys,Gold,201,55,2.64f,1.21f,.68f);
               shell(pos,E_peony,c,109,44,2.68f,0,.08f);
               for(int m=0;m<7;m++){
                  auto q=pos.offset(rng.range(-34,34),rng.range(-23,29),rng.range(-17,17),.253f);
                  after(rng.range(.57f,1.33f),[=,this]{bouquet(q.p,c,51,64,q.k,1.36f);sound(Sound::Tick,q.p,.196f);});
               }
            }else if(id==E_fish){
               flashAt(pos.offset(0,0,0,.37f),Ice,.53f);sound(Sound::Crackle,pos.p,.31f);
               shell(pos,E_peony,c,65,17,1.52f,0,0);
               for(int j=0;j<39;j++){
                  auto& s=star(pos.p,rng.sphere()*k*rng.range(14,34),tone(a,Silver,i),rng.range(.68f,2.17f),.35f,k*.433f,k*.154f);
                  s.path=Honey;s.spin=rng.range(3,9);s.amp=rng.range(.93f,3.22f)*k;s.glitter=.62f;s.noise=.562f;
               }
            }else{
               auto b=pos.offset(0,0,0,rng.range(.126f,.285f));
               flashAt(b,c,.43f);if(i%4==0)sound(Sound::Crackle,b.p,.187f);
               for(int j=0;j<61;j++){
                 V col=lerp(c,Gold,rng.f()*.983f);
                 auto& s=star(b.p,rng.sphere()*rng.range(54,95)*b.k,col,rng.range(1.4f,3.789f),.206f,.424f*k,.091f*k);
                 s.glitter=.49f;s.noise=.95f;s.fall=6.2f*k;s.drag=1.51f;
               }
            }
          });
       },true);
    }
    return;
 }
 if(id==E_giant||id==E_falls||id==E_azure||id==E_medusa){
    auto b=a;
    b.p.y=max(b.p.y,(id==E_giant?89:74)*k);
    whip(b,b.p,Straw,1.96f,1.2f,1.17f);
    sound(Sound::Lift,b.base,.867f);smoulder(b.base,Gold,k);
    after(1.96f,[=,this]{
        auto color=tone(a,id==E_azure?V{.029f,.28f,1}:id==E_giant?Silver:Straw);
        flashAt(b,color,1.5f);sound(Sound::Burst,b.p,1.15f,id==E_giant?.687f:.888f);
        if(art.style){
           int n=art.style==1?2:art.style==2?7:11;
           for(int j=0;j<n;j++){
              float v=j/float(n-1);
              auto q=b.offset((v-.5f)*162,art.style==2?25*sinf(tau*v):14-abs(v-.5f)*47,j%2?10:-19,art.style==1?.62f:.31f);
              after(.47f+.81f*v,[=,this]{
                 shell(q,id==E_azure?E_chrys:E_crown,art.secondary,83,39,2.826f,.943f,.604f);
                 if(j%2==0)sound(Sound::Crackle,q.p,.168f);
              });
           }
        }
        if(id==E_azure){
           shell(b,E_chrys,color,468,72,3.36f,1.725f,.61f);
           shell(b,E_chrys,lerp(color,Teal,.81f),321,43,2.42f,1.46f,.275f);
           flare(b.p,Ice,.63f,2.6f,91*k);
        }else if(id==E_giant){
           shell(b,E_willow,color,644,75,6.17f,2.46f,.839f);
           shell(b,E_chrys,Straw,201,47,2.38f,1.267f,.457f);
           after(.489f,[=,this]{sound(Sound::Thunder,b.p,.475f,.724f);});
        }else if(id==E_medusa){
           shell(b,E_crown,Gold,109,48,3.75f,1.81f,.696f);
           for(int j=0;j<41;j++){
             auto d=polar(tau*j/41.f);
             auto& s=star(b.p,d*(53.f*k)+Y*9*k,tone(b,Red,j),3.67f,.69f,.877f*k,.144f*k);
             s.tail=Gold;s.drag=1.15f;
           }
           auto q=b.offset(0,-16,0,.76f);
           after(.36f,[=,this]{
              flashAt(q,Silver,.71f);shell(q,E_crown,Straw,97,19,3.2f,1.59f,.557f);
              for(int i=0;i<49;i++){
                V pos=q.p+polar(tau*i/49)*k*rng.range(3,13);
                auto& s=star(pos,Y*rng.range(-6,-15)*k,Gold,rng.range(2.623f,4.36f),2.49f,.43f*k,.158f*k);
                s.path=Curl;s.spin=1.9f;s.amp=1.388f*k;s.tail=Silver;s.drag=.193f;s.fall=6.91f*k;s.glitter=.713f;
              }
           });
        }else{
           shell(b,E_crown,color,176,67,4.37f,1.14f,.467f);
           for(int i=0;i<453;i++){
              V d=rng.sphere();d.y*=.517f;
              auto& s=star(b.p,d*(rng.range(37,72)*k)+Y*11*k,i%3?color:Silver,rng.range(3.36f,6.26f),2.15f,.455f*k,.118f*k);
              s.glitter=1.02f;s.drag=1.15f;s.fall=17.37f*k;s.tail=lerp(color,Gold,.47f);s.noise=.643f;
           }
        }
    });
 }
}
void Engine::fountainWall(Shot a,int id){
 bool curtain=id==E_curtain;
 float k=a.k;
 if(a.placed){
    // A mobile box has no suspended rig. Launch the curtain and the coloured
    // smoke carriers from the same tube, then open them into a hanging row.
    const int volleys=curtain?13:11,columns=curtain?17:13;
    for(int wave=0;wave<volleys;wave++)for(int j=0;j<columns;j++){
       float u=2.f*j/(columns-1)-1,theta=pi*u;
       float shift=art.style==1?(j%2?13:-13):art.style==2?19*sinf(2*theta+wave*.76f):
                   art.style==3?22*cosf(3*theta+wave*.39f):0;
       V target=a.at(u*(curtain?78:92),shift+6.5f*cosf(theta),rng.range(-6,9));
       V color=tone(a,curtain?(j%4?Silver:Straw):Palette[(j/2+wave/3)%7],j);
       float flight=1.49f+.127f*fabsf(u);
       after(wave*(curtain?.541f:.334f)+.011f*j,[=,this]{
          whip(a,target,color,flight,curtain?.46f:.92f,.781f);
          if(j==columns/2)sound(Sound::Lift,a.base,.431f);
          after(flight,[=,this]{
             if(j==columns/2)sound(Sound::Sizzle,target,.37f);
             flare(target,color,.127f,.47f,9*k);
             if(curtain){
                for(int m=0;m<29;m++){
                   auto& s=star(target,rng.jitter()*.932f-Y*rng.range(.3f,3.72f),color,
                      rng.range(1.98f,3.39f),.79f,.325f*k,.101f*k);
                   s.drag=.183f;s.fall=5.38f;s.glitter=.926f;s.noise=.68f;
                   s.speed+=a.right*rng.range(-1.12f,1.12f);
                }
                if(j%3==0)puff(target,Y*.973f,Silver,9*k,3.11f,.114f);
             }else{
                for(int m=0;m<7;m++){
                   float f=m/7.f;
                   V p=lerp(target,a.base,.61f*f);
                   puff(p+rng.jitter()*3.1f*k,a.vec(u*6,12+11*f,shift*.422f),color,
                      k*rng.range(9.17f,16.78f),rng.range(3.9f,7.12f),.648f,true);
                }
             }
          });
       },true);
    }
    return;
 }
 int batches=curtain?184:44;
 for(int i=0;i<batches;i++){
    after(i*(curtain?.042f:.094f),[=,this]{
       const V inks[]={Peach,Gold,Jade,Teal,Violet,Rose,Red};
       for(int m=0;m<(curtain?38:21);m++){
           float t=(m+rng.f())/(curtain?38:21);
           V pos=a.base+a.vec((t-.5f)*(curtain?128:164),curtain?54+1.9f*sinf(t*pi):0,rng.range(-2,2));
           float drift=art.style==1?(m%2?1:-1)*4.3f:art.style==2?8*sinf(12*t+i*.086f):art.style==3?9*cosf(19*t):0;
           pos+=a.vec(0,drift*(curtain?1.f:.12f),drift*.46f);
           if(curtain){
              auto& s=star(pos,rng.jitter()*1.85f*k-Y*rng.range(1,6)*k,tone(a,m%4?Silver:Straw,m),rng.range(1.36f,2.71f),.299f,k*.273f,k*.089f);
              s.speed+=a.right*drift*.39f;
              s.drag=.138f;s.fall=14.89f*k;s.glitter=.567f;s.noise=.711f;
              if(m%5==0)flare(pos,Straw,.033f,.217f,6*k);
              if(i%18==2&&m%3==2)puff(pos,Y*1.361f,White,13*k,4.685f,.156f);
           }else{
              V c=tone(a,inks[m/3],m/3);
              V d=a.vec(rng.range(-2,2),rng.range(30,39),rng.range(-1,1));
              d+=a.vec(drift,drift*.87f,0);
              float h=i/44.f;
              V p=pos+d*(2.32f*(1-h))+rng.jitter()*5.3f*k;
              puff(p,d*.309f,c,k*rng.range(12.61f,21.6f),rng.range(3.9f,8.17f),.818f,true);
              if(i%6==3)puff(pos,d*.113f,White,14*k,6.08f,.437f);
              if(i==0||i==20)whip(Shot{.p=pos,.base=pos,.k=k},pos+d*2.f,c,1.7f,.787f);
           }
       }
       if(i%(curtain?9:6)==1)sound(Sound::Sizzle,a.base,curtain?.32f:.16f);
    },true);
 }
}
void Engine::constellation(Shot a,int id){
 const V colors[]={Red,Gold,Jade,Ice,Violet,Rose,Teal};
 int layers=id==E_tri?3:5;
 int n=id==E_tri?5:14;
 for(int j=0;j<layers;j++)for(int i=0;i<n;i++){
   float u=(i*2.f/(n-1)-1);
   Shot q=a.offset(u*(id==E_tri?77.f:112.f),rng.range(-29.f,24.f),rng.range(-13,23),id==E_tri?.541f:.372f);
   if(art.style==1)q.p=a.at(u*113,30*fabsf(u)-21,j*12);
   if(art.style==2)q.p=a.at(u*99,31*sinf(u*pi+j),j*11);
   if(art.style==3)q.p=a.at(u*123,31*cosf(3*u)+11*j-19,j*7);
   q.base=a.port(u*(id==E_tri?62:104));
   float t=j*(id==E_tri?1.26f:1.f)+i*(id==E_tri?.082f:.063f);
   V c=tone(a,id==E_tri?(j==0?Gold:j==1?Rose:Ice):colors[i/2],i);
   after(t,[=,this]{
      for(int m=0;m<(id==E_tri?6:3);m++){
         V end=q.p+rng.jitter()*(a.k*14);
         auto& s=star(q.base,end-q.base,c,rng.range(1.29f,1.96f),1.48f,.663f*a.k,.217f*a.k);
         s.path=Launch;s.amp=4.72f*a.k;s.glitter=.84f;s.tail=m%2?Straw:c;
      }
      if(i%3==0)sound(Sound::Lift,q.base,.31f);
      if(i%2==0)smoulder(q.base,c,a.k);
      for(int k=0;k<15;k++){
        float r=k/15.f;
        after(r*1.6f,[=,this]{puff(lerp(q.base,q.p,1-powf(1-r,1.71f)),rng.jitter()*3,c,a.k*(id==E_tri?8.6f:6.f),3.17f,.27f,true);});
      }
      after(1.57f,[=,this]{
         if(id==E_tri){flashAt(q,c,.54f);shell(q,E_chrys,c,64,41,1.43f,.416f,.496f);}
         else bouquet(q.p,Silver,21,23,q.k,.741f);
         if(i%3==1)sound(Sound::Tick,q.p,.36f);
      });
   },true);
 }
}
#include "liuyang.inl"
bool Engine::spectacle(int id,Shot a){
 if(id==E_liuyang){silverTree(a);return true;}
 switch(id){
  case E_wall:case E_curtain:fountainWall(a,id);break;
  case E_milan:case E_falls:case E_rain:case E_giant:case E_fish:case E_azure:case E_medusa:case E_encore:drape(a,id);break;
  case E_peacock:case E_peak:case E_king:case E_goldfan:case E_fan:case E_wing:plumage(a,id);break;
  case E_symphony:case E_tri:constellation(a,id);break;
  case E_halo:case E_cloud:curlCloud(a,id==E_halo);break;
  case E_orbit:{
     for(float s:{-1.f,1.f}){
        auto b=a;b.base=a.port(s*87);
        whip(b,a.placed?a.at(s*6,0):a.p,Rose,1.85f,1,1.14f);
     }
     sound(Sound::Lift,a.base,.72f);
     after(1.85f,[=,this]{burst(E_love,a);});break;
  }
  case E_love:{
     curlCloud(a,true);
     after(4.18f,[=,this]{rise(a,E_chrys,1.63f);},true);
     after(6.65f,[=,this]{feathers(a,E_peacock,0);},true);
     after(8.64f,[=,this]{rise(a,E_wish,1.31f);},true);
     after(12.54f,[=,this]{drape(a,E_encore);},true);break;
  }
  default:return false;
 }
 return true;
}

