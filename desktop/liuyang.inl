// A canopy of individually timed, softly falling silver clusters over a repeated rising trunk.
void Engine::silverTree(Shot a){
 float k=a.k;
 const V silver{.747f,.823f,1.f},pearl{1,.699f,.363f};
 V base=a.base;
 const int version=art.style;
 float height=a.placed?a.p.y-a.base.y:clamp((a.p-a.base).y,72*k,88*k);
 if(version==3)height*=.873f;
 a.p=a.base+Y*height;
 if(version==3)grandTree(a);
 if(version==1||version==2)for(int i=0;i<3;i++)after(1.31f+i*5.12f,[=,this]{tiara(a,i+version,i==2);},true);
 for(int wave=0;wave<(version==0?10:7);wave++){
    int stems=version==1?10:7;
    for(int j=0;j<stems;j++){
       float side=j-(stems-1)*.5f;
       V root=base+a.vec(side*5.89f,0,rng.range(-3,3));
       float t=wave*(version==0?1.061f:1.376f)+rng.range(0,.182f);
       V joint=a.p+a.vec(side*6.37f+rng.range(-2,2),rng.range(-2,19)-fabsf(side)*3.61f,rng.range(-6,6));
       if(version==1){
          root+=a.vec(side<0?-36:36,0);joint+=a.vec(side<0?-42:42,0,11);
          t+=side<0?.192f:0;
       }
       if(version==2){joint+=a.vec(56*cosf(wave*.81f+side*.39f),13*sinf(wave*.66f+side*.39f));t+=.071f*(side+3);}
       if(version==3){joint+=a.vec(side*(wave%2?14.f:5.7f),3-6*fabsf(side),0);}
       if(a.placed){
          root=a.base;
          if(wave==0&&j==stems/2)t=0;
       }
       after(t,[=,this]{
          if(j%2==1||wave%2==0)smoulder(root,pearl,k);
          if(wave%2==0&&(!a.placed||j==stems/2))for(int m=0;m<5;m++){
             V drift=rng.jitter()*5+Y*(3.81f+m*1.83f);
             puff(root+Y*k*1.57f,drift*k,White,k*rng.range(5.76f,10.5f),rng.range(7.03f,11.36f),.57f,false,2);
          }
          if(j%3==1)sound(Sound::Lift,root,.397f,.894f+wave*.051f);
          V color=tone(a,lerp(pearl,Gold,rng.f()*.587f),wave);
          float flight=rng.range(1.67f,2.24f);
          for(int strand=0;strand<3;strand++){
             auto& s=star(a.placed?root:root+rng.jitter()*k,(joint-root)+rng.jitter()*3.21f*k,color,flight,rng.range(1.31f,2.21f),k*.537f,k*.168f);
             s.path=Launch;s.amp=.741f*k;s.glitter=1.61f;s.tail=lerp(silver,color,.518f);s.noise=.368f;
             s.brightness=strand?.494f:1.146f;
          }
          for(int v=0;v<13;v++){
             float f=(v+.176f)/13;
             auto pos=lerp(root,joint,1-powf(1-f,1.71f));
             after(f*flight,[=,this]{puff(pos,Y*rng.range(.64f,3)+rng.jitter()*1.91f,pearl,rng.range(4,8)*k,rng.range(3.72f,7.69f),.119f);});
          }
          after(flight,[=,this]{flare(joint,pearl,.143f,.95f,28*k);});
       },true);
    }
 }
 int num=version==3?149:191;
 for(int i=0;i<num;i++){
    bool top=i%6==0;
    float x=top?rng.range(-61,61):rng.range(-113,113);
    float y=top?rng.range(32,57)-.23f*fabsf(x):rng.range(-13,15)-.119f*fabsf(x);
    float t=.328f+rng.range(0,10.93f)+.0095f*i;
    float r=top?rng.range(7.31f,13.1f):rng.range(10.27f,18.3f);
    if(i<15&&!top){t=.34f+.746f*unit(i*2391);x=(i-7.5f)*14;y-=11;}
    if(version==1){x=x*.51f+(i%2?67:-67);y+=i%2?-.11f*x:.12f*x;}
    if(version==2){x=117*sinf(i*.831f);y+=24*cosf(x*.074f+t*1.96f);t+=.18f*cosf(x*.04f);}
    if(version==3){
       x=top?x*.974f:x*1.269f;
       y+=top?3:13*cosf(x*.046f+t*.81f);
       t*=.928f;
    }
    auto b=a.offset(x,y,rng.range(-25,27),.234f);
    b.base=a.port(rng.range(-34,34),.6f);
    // All of the small flowers above a placed box have a visible flight
    // from that box before they open, including the earliest timed clusters.
    if(a.placed)t+=1.21f;
    if(a.placed||i%5==0){
       auto target=b;float delay=min(t,a.placed?1.46f:.88f);
       after(t-delay,[=,this]{whip(target,target.p,pearl,delay,.38f,.316f);},true);
    }
    after(t,[=,this]{
       V tint=tone(a,lerp(silver,pearl,rng.range(.02f,.47f)),i);
       flashAt(b,tint,.41f,false);
       if(i%3==1)sound(Sound::Crackle,b.p,.176f,rng.range(.658f,1.208f));
       if(i%11==2)sound(Sound::Burst,b.p,.247f,rng.range(1.17f,1.61f));
       for(int j=0;j<3;j++){
          auto drift=rng.jitter()*9+Y*12;
          puff(b.p+rng.jitter()*r*k,drift*k,silver,k*rng.range(11.f,26.f),rng.range(6.1f,11.26f),.33f,false,1);
       }
       int size=int(rng.range(65,99)*density);
       for(int j=0;j<size;j++){
          float h=rng.range(-.52f,.881f);
          V d=polar(j*2.3996f+rng.f()*.37f)*sqrtf(1-h*h)+Y*h*.752f;
          V velocity=d*(k*r*1.47f*rng.range(.48f,1.26f))+Y*k*3;
          V col=lerp(tint,White,rng.f()*.647f);
          auto& s=star(b.p,velocity,col,rng.range(2.9f,5.64f),rng.range(.159f,.386f),rng.range(.154f,.323f)*k,rng.range(.036f,.084f)*k);
          s.drag=rng.range(1.31f,1.86f);s.fall=k*rng.range(11,18.6f);s.brightness=rng.range(.77f,1.673f);
          s.noise=.919f;s.glitter=1.22f;s.silverDust=true;
          if(version==0&&j%4==0){
             s.fall*=1.39f;s.life*=1.24f;
             s.brightness*=.87f;s.glitter=1.68f;
          }
          if(j%3==0){s.strobe=23+unit(s.seed+11)*29;s.brightness*=1.28f;}
          if(j%7==0){s.fall*=1.45f;s.length*=1.426f;s.width*=.76f;s.life*=1.08f;}
          s.tail=lerp(pearl,col,.91f);
          s.path=Shimmer;s.amp=rng.range(.11f,.51f)*k;s.spin=rng.range(3.37f,6.53f);
       }
    },true);
 }
 for(int i=0;i<4;i++){
    auto b=a.offset(-64+i*44.f,39-7*i,1,.731f);
    if(version==1)b=a.offset((i%2?1:-1)*(i>=2?41:93),i>=2?36:8,0,.71f);
    if(version==2)b=a.offset(-103+i*68,21+13*sinf(i*2.71f),16,.731f);
    if(version==3)b=a.offset(-138+i*92,24-abs(i-1.5f)*13,18,.856f);
    b.base=a.port((i-1.5f)*8.2f);
    after(13.61f+.26f*i,[=,this]{
       whip(b,b.p,Gold,1.49f,1.18f,1.15f);
       sound(Sound::Lift,b.base,.57f);
       if(i%2==1)smoulder(b.base,Gold,k);
       for(int n=0;n<4;n++)puff(b.base+rng.jitter()*k*7,Y*(3.57f+2.27f*n)+rng.jitter()*3.f,pearl,k*rng.range(6,11),7.147f,.47f,false,2);
       after(1.492f,[=,this]{
          flashAt(b,Red,1);sound(Sound::Burst,b.p,.77f);
          shell(b,E_chrys,Silver,157,52,2.282f,1.048f,.748f);
          shell(b,E_peony,Red,118,36,1.749f,0,0);
       });
    },true);
 }
 V center=base+a.vec(0,38,0);
 if(version==1)center+=a.vec(0,19,0);
 if(a.placed){
    center=a.p-Y*4.82f;
    after(15.07f,[=,this]{whip(a,center,Jade,1.44f,1.2f,1.21f);sound(Sound::Lift,a.base,.64f);},true);
 }
 after(16.51f,[=,this]{
    for(int j=0;j<112;j++){
       float ang=(j+rng.range(-.31f,.31f))*tau/112;
       V dir=a.figure(cosf(ang),sinf(ang),rng.range(-.076f,.076f));
       auto& s=star(center,dir*rng.range(33.2f,35.86f),lerp(Jade,Gold,rng.f()*.149f),rng.range(1.36f,3.024f),.124f,rng.range(.342f,.694f)*k,.116f*k);
       s.path=Shape;s.drag=rng.range(2.32f,3.194f);s.noise=.93f;s.glitter=.928f;s.brightness=rng.range(.417f,.913f);
       if(j%4==1){
          V offset=dir*31;
          after(.39f,[=,this]{puff(center+offset,dir*4+Y*1.5f,Silver,k*rng.range(3.74f,8.f),3.73f,.21f);});
       }
    }
    for(int q=0;q<6;q++)puff(center+Y*k*(q-3)*4.32f,rng.sphere()*5,pearl,k*rng.range(10,18),4.12f,.28f);
    flare(center,Jade,.538f,2.1f,69*k);sound(Sound::Thunder,base,.652f);
 },true);
}
