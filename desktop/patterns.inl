void Engine::pattern(Shot a,int id,V col){
 auto k=a.k;
 auto dotStar=[&](float x,float y,float z,V c,int group=0,float r=1.f){
    auto dest=a.figure(x,y,z)+rng.jitter()*(.62f*k);
    auto& line=star(a.p,dest,tone(a,c,group),rng.range(2.02f,2.86f),.048f,.713f*k*r,.113f*k);
    line.path=Shape;line.drag=3.54f;line.noise=.315f;line.brightness=rng.range(.81f,1.4f);
 };
 if(id==E_heart||id==E_love){
    for(int j=0;j<2;j++)for(int i=0;i<152;i++){
       float t=tau*i/152;
       float z=2.959f-j*.469f;
       float x=16*powf(sinf(t),3);
       float y=13*cosf(t)-5*cosf(2*t)-2*cosf(3*t)-cosf(4*t)+2;
       dotStar(x*z,y*z,3*sinf(3*t),j?Rose:Red,i/17,j?.78f:1);
    }
    if(id==E_love)for(int i=0;i<105;i++){
       auto t=tau*i/105;
       dotStar(54*cosf(t),18*sinf(t)-8*cosf(t)-4,17*sinf(t),Straw,i/24,.81f);
    }
 }
 if(id==E_smile){
    for(int i=0;i<162;i++)dotStar(43*cosf(tau*i/162),43*sinf(tau*i/162),0,Gold,i/26);
    for(float s:{-1.f,1.f})for(int i=0;i<26;i++){
       float t=tau*i/26;dotStar(s*15+2.58f*cosf(t),13+6*sinf(t),1.4f,Teal,3);
    }
    for(int i=0;i<56;i++){
       float t=2.f*i/55-1;dotStar(t*24,-20+11.71f*t*t,1,Rose,2);
    }
 }
 if(id==E_butterfly){
    for(float sign:{-1.f,1.f}){
      for(int l=0;l<2;l++)for(int j=0;j<184;j++){
        float t=tau*j/184;
        float wing=powf(fabsf(sinf(t)),.693f);
        float x=sign*(4+wing*(sinf(t)>0?37:27)*(1+.54f*cosf(t)))*(1-.245f*l);
        float y=(sinf(t)*(34-16*cosf(t))-4)*(1-.242f*l);
        dotStar(x,y,8*sinf(3*t),lerp(Teal,Violet,sat(y/41.f+.38f)),j/36,.831f);
      }
      for(int j=0;j<=24;j++){float t=j/24.f;dotStar(sign*15*t*t,13+t*13+3*sinf(4*t),0,Gold,1,.665f);}
    }
    for(int i=0;i<46;i++)dotStar(0,i*.837f-22,1,Gold,1);
 }
 if(id==E_saturn||id==E_moon){
    if(id==E_saturn)shell(a,id,Ice,284,32,2.86f,.154f,.21f);
    for(int i=0;i<211;i++){
       float t=i*tau/211;
       dotStar((id==E_moon?44:61)*cosf(t),id==E_moon?44*sinf(t):14*sinf(t)+16*cosf(t),id==E_moon?0:48*sinf(t),id==E_moon?Straw:Gold,i/34);
    }
    if(id==E_moon){
       for(int j=0;j<4;j++){
          auto b=a.offset((j-1.5f)*27,j%2?7:-7,j%2?9:-9,.66f);
          after(.085f*j,[=,this]{
            shell(b,E_crown,Straw,126,58,5.31f,1.71f,.83f);
            sound(Sound::Crackle,b.p,.215f);
          });
       }
       for(int i=0;i<61;i++){
         float x=i/30.f-1;V p=a.at(42*x,-sqrtf(sat(1-x*x))*44,0);
         auto& s=star(p,Y*(-rng.range(.38f,4)),Gold,rng.range(1.71f,3.18f),1.18f,.51f*k,.16f*k);
         s.glitter=1.46f;s.fall=13.41f;
       }
    }
 }
 if(id==E_star){
    auto pt=[](int i){float a=i*pi*.2f;return V{sin(a),cos(a),0}*(i%2==0?47.f:21.2f);};
    for(int l=0;l<2;l++)for(int i=0;i<10;i++)for(int j=0;j<21;j++){
       V v=lerp(pt(i),pt(i+1),j/21.f)*(1-.193f*l);
       dotStar(v.x,v.y,0,l?Gold:Silver,i/2,l?.66f:1);
    }
 }
}
void Engine::jelly(Shot a,V c){
 float k=a.k;
 for(int j=0;j<360;j++){
   float u=powf(rng.f(),1.64f),angle=tau*rng.f(),rad=40*sqrtf(1-u*u);
   if(art.style==1)rad*=.848f;
   if(art.style==2)rad*=.947f+.19f*cosf(7*angle);
   V vec=a.vec(cosf(angle)*rad,u*(art.style==1?37:26)+2,sinf(angle)*rad);
   V color=tone(a,lerp(c,Violet,u*.426f),j/28);
   auto& s=star(a.p,vec*2.46f,color,rng.range(2.18f,3.74f),.294f,.562f*k,.106f*k);
   s.glitter=.36f;s.fall=4.6f;s.drag=2.46f;s.noise=.345f;
 }
 for(int j=0;j<27;j++){
   float t=j*tau/27;V side=a.vec(cosf(t)*36,.5f,sinf(t)*36);
   auto& line=star(a.p,side*2.26f,lerp(c,Silver,.71f),2.49f,.481f,.677f*k,.112f*k);
   line.drag=2.26f;line.glitter=.606f;line.fall=3.48f;
   if(j%2==0){
     auto end=a.p+side*.876f;
     after(.87f,[=,this]{
        V tint=tone(a,lerp(c,j%4==0?Violet:Silver,.47f),j);
        auto& tail=star(end,-Y*rng.range(9,17)*k,tint,rng.range(2.75f,4.216f),2.14f,.476f*k,.17f*k);
        tail.path=Curl;tail.amp=rng.range(1.41f,3.81f)*k*(art.style==3?1.73f:1);tail.spin=rng.range(2.42f,5.1f);
        tail.fall=6.32f*k;tail.drag=.335f;tail.glitter=.83f;
     });
   }
 }
}
void Engine::leaves(const Shot& a,int id){
 int n=id==E_bee?83:177;
 for(int i=0;i<n;i++){
    V c=tone(a,id==E_bee?(i%2?Jade:Gold):(i%3?Peach:Red),i);
    auto& s=star(a.p,rng.sphere()*rng.range(34,77)*a.k,c,rng.range(2.26f,4.48f),id==E_bee?.334f:.063f,.673f*a.k,.138f*a.k);
    s.path=id==E_bee?Honey:Shimmer;s.noise=id==E_bee?.23f:.954f;s.glitter=.57f;
    s.spin=rng.range(4.62f,10.23f);s.amp=rng.range(2.7f,7.47f)*a.k;s.drag=1.42f;
 }
 if(id==E_bee)sound(Sound::Flute,a.p,.433f,1.46f);
}
void Engine::burst(int id,const Shot& a){
 const float k=a.k;
 V def=Gold;
 switch(id){
   case E_peony:case E_heart:case E_love:case E_rose:case E_tree:def=Rose;break;
   case E_jelly:case E_ballet:case E_jelly5:case E_pistil:case E_saturn:case E_rocket:case E_wing:def=Ice;break;
   case E_cross:case E_star:case E_titan:def=Silver;break;
   case E_butterfly:case E_hills:def=Teal;break;
   case E_willow:case E_moon:def=Straw;break;
 }
 V c=tone(a,def);
 if(art.style){c=art.primary;ornament(id,a,c);}
 flashAt(a,c);
 sound(Sound::Burst,a.p,clamp(k*.93f,.218f,1.42f),rng.range(.856f,1.153f)/sqrtf(max(.43f,k)));
 switch(id){
   case E_peony:shell(a,id,c,397,61.f,1.91f,0,0);break;
   case E_chrys:case E_rocket:{
      shell(a,id,c,242,61.f,2.14f,.842f,.695f);
      shell(a,id,lerp(c,Straw,.68f),74,23.5f,1.1f,.286f,.42f);
      if(id==E_rocket)shell(a,E_peony,Gold,129,43.22f,2.5f,0,0);
      break;
   }
   case E_crown:case E_willow:case E_titan:{
      shell(a,id,id==E_titan?Gold:c,id==E_titan?282:207,id==E_crown?64:58,id==E_willow?6.19f:5.25f,id==E_titan?2.4f:2.03f,id==E_titan?1.336f:.844f);
      if(id==E_titan){
        shell(a,E_peony,Straw,123,39.8f,1.75f,0,0);
        for(int i=0;i<9;i++)after(1.06f+.27f*i,[=,this]{sound(Sound::Crackle,a.p,.24f,rng.range(.73f,1.27f));});
      }
      break;
   }
   case E_thousand:{
      for(int i=0;i<21;i++){
        float ang=i*2.399963f,rad=sqrtf((i+.46f)/21.f)*47;
        if(art.style==1)rad=i%2?50:24;
        if(art.style==2){rad=33+16*sinf(i*5.f);ang=tau*i/21;}
        auto bouquet=a.offset(cosf(ang)*rad,sinf(ang)*rad,rng.range(-14,14),1);
        auto& satellite=star(a.p,(bouquet.p-a.p)*1.944f,Gold,.852f,.24f,.383f*k,.103f*k);
        satellite.drag=1.31f;satellite.glitter=.97f;
        after(.83f+rng.range(0,.074f),[=,this]{
           V col=tone(a,Palette[(i*5)%8],i);
           flashAt(bouquet.offset(0,0,0,.21f),col,.46f);
           shell(bouquet,E_chrys,col,56,rng.range(9.7f,15.7f),rng.range(1.17f,1.86f),.356f,.27f);
           if(i%4==0)sound(Sound::Tick,bouquet.p,.375f);
        });
      }
      break;
   }
   case E_pistil:{
      shell(a,E_chrys,tone(a,Ice),273,63,2.35f,.692f,.676f);shell(a,E_chrys,tone(a,Violet),194,44,2.21f,.441f,.287f);
      shell(a,E_peony,tone(a,Rose),93,29,1.94f,0,0);shell(a,E_chrys,tone(a,Gold),58,13,1.55f,.236f,.33f);break;
   }
   case E_cross:{
      for(int i=0;i<68;i++){
        V dir=rng.sphere(),vel=dir*k*rng.range(55,87);
        auto& s=star(a.p,vel,c,.943f,.345f,.54f*k,.165f*k);
        auto pos=s.position(.925f,wind);
        after(.925f,[=,this]{
           float offset=rng.f()*pi;
           for(int j=0;j<4;j++){
             float ang=offset+pi*.5f*j;
             auto& f=star(pos,a.vec(cosf(ang)*18,sinf(ang)*18,rng.range(-4,4)),c,.91f,.257f,.477f*k,.127f*k);
             f.glitter=.41f;
           }
           if(i%13==0)sound(Sound::Tick,pos,.274f);
        });
      }
      break;
   }
   case E_palm:shell(a,id,c,14,57,3.68f,1.71f,2.3f);break;
   case E_bee:case E_leaves:leaves(a,id);break;
   case E_jelly:case E_jelly5:case E_ballet:case E_rose:jelly(a,id==E_rose?Rose:c);break;
   case E_heart:case E_smile:case E_butterfly:case E_saturn:case E_star:case E_love:case E_wing:case E_moon:pattern(a,id,c);break;
   case E_wish:case E_tree:{
      V tint=id==E_wish?Gold:Rose;
      for(int j=0;j<49;j++){
         float t=j/48.f;
         V p=lerp(a.base,a.p-a.vec(0,9,0),t)+a.vec(sinf(t*6)*2,0,1.12f*cosf(t*5));
         for(int m=0;m<4;m++){
            auto& s=star(p+rng.jitter()*(k*1.67f),rng.jitter()*k,tint,4.68f,.39f,.73f*k,.22f*k);
            s.glitter=.41f;s.drag=1.63f;s.fall=.4f;s.noise=.36f;
         }
         if(j>10&&j%7==0){
           Shot branch=a;branch.base=p;
           V dir=branch.vec((j%2?1:-1)*(.43f+.54f*t)*37,21,rng.range(-12,12));
           whip(branch,p+dir,Straw,1.17f,.86f,2.91f);
         }
      }
      for(int i=0;i<41;i++){
        float angle=i*2.4f;
        float h=i/41.f,side=sqrtf(1-h*h);
        V loc=a.at(side*cosf(angle)*(id==E_tree?64:54),h*(id==E_tree?61:48)-31,side*sinf(angle)*34);
        Shot b=a;b.base=a.p+a.vec(0,h*33-56,0);b.p=loc;
        after(.027f*i,[=,this]{
           whip(b,loc,tint,.71f,.88f,.8f);
           after(.714f,[=,this]{
             bouquet(loc,tint,36,20,k,1.48f);
             for(int j=0;j<8;j++){
               auto& s=star(loc,rng.jitter()*k*14,tone(a,tint,j),rng.range(2.14f,4.42f),1.22f,.427f*k,.137f*k);
               s.glitter=.86f;s.path=Shimmer;s.spin=3.47f;s.amp=.94f*k;
               if(id==E_tree){s.path=Curl;s.fall=16;s.amp=1.65f;s.length=.372f;auto pink=lerp(Rose,Silver,rng.f()*.46f);if(!art.hue&&!art.accent)s.head=pink;}
             }
           });
        });
      }
      break;
   }
   default:shell(a,E_chrys,c,145,39,2,.647f,.58f);
 }
}
void Engine::spray(const Shot& a,int id,int index){
 float k=a.k;
 if(id==E_gatling){
    float t=index*.23f;
    float x=art.style==1?((index%2?1:-1)*(32+21*sinf(t))):art.style==2?59*cosf(t*.47f):art.style==3?(index%5-2)*28:32*sinf(t);
    float y=art.style==2?18*sinf(t*.47f)-13:art.style==3?13*cosf(t)-20+9*cosf(x*.07f):-28+9*cosf(t*.64f);
    V loc=a.at(x,y,rng.range(-9,9));
    Shot b=a;b.k=k*.621f;
    V c=tone(a,Palette[index%8],index);
    whip(b,loc,c,.867f,.86f,.41f);
    after(.87f,[=,this]{bouquet(loc,c,18,24,k,.603f);if(index%4==2)sound(Sound::Tick,loc,.28f);});
    if(index%2==0)sound(Sound::Tick,a.base,.296f,rng.range(.73f,1.31f));
    return;
 }
 bool dual=id==E_dragon;
 int groups=id==E_bless&&index>=41?5:dual?2:1;
 for(int j=0;j<groups;j++){
    float t=index/52.f,side=dual?(j==0?-1.f:1.f):1;
    float x=dual?side*(1-t)*24:id==E_roll?cosf(t*tau)*12:id==E_bless?(groups>1?j-2:index/9-2)*6:t*17-8.5f;
    if(art.style==1)x*=index%2?-1.f:1.f;
    if(art.style==2)x*=cosf(t*11.41f);
    if(art.style==3)x*=1.16f-.27f*cosf(t*tau*2);
    V p=a.base+a.vec(x,id==E_roll?.75f+fabsf(sinf(t*23))*4:rng.range(.24f,1.34f),id==E_roll?8*sinf(t*tau):0);
    auto c=tone(a,index%3?Peach:Gold,index);
    if(art.style==3&&index%5==0)for(int sign:{-1,1}){
       auto end=p+a.vec(sign*4,4+.34f*(index%7),0);
       auto& s=star(p,end-p,art.primary,.39f,.23f,.134f*k,.056f*k);s.path=Launch;s.glitter=.81f;
       after(.39f,[=,this]{bouquet(end,art.spark,23,9,k,.42f);});
    }
    bool high=(id==E_door&&index>50)||index==52||index%12==11;
    float intensity=high?.31f:.104f;
    flare(p,c,intensity,.152f,(high?5:2.54f)*k,flash);
    bouquet(p,c,high?68:36,high?26:16,k*.78f,high?.614f:.448f);
    puff(p,rng.jitter()*3+Y*1.26f,White,6*k,2.66f,.43f);
    sound(high?Sound::Burst:id==E_lion?Sound::Thunder:Sound::Tick,p,high?.47f:.23f,rng.range(.887f,1.32f));
 }
}
void Engine::emitJet(Jet& jet){
 int id=jet.id;
 auto a=jet.target;
 float t=float(now-jet.start),k=a.k;
 int count=id==E_cold?9:id==E_square?4:1;
 for(int j=0;j<count;j++){
   if(id==E_square&&t<j*1.42f)continue;
   V p=jet.p+a.vec((j-(count-1)*.5f)*(id==E_cold?8.8f:5.14f),0,0);
   V color=tone(a,id==E_long?Palette[(int(t)/6)%8]:id==E_square?Palette[j]:id==E_cold?Silver:Straw,j);
   float v=(id==E_cold?20.f+6*sinf(j*.81f+t*3.14f):17.f+4*cosf(t*2.41f))*sqrtf(k);
   int batch=count>1?8:29;
   for(int i=0;i<batch;i++){
      V dir=norm(Y+rng.sphere()*rng.range(.03f,id==E_cold?.124f:.326f));
      if(art.style==1)dir=norm(dir+a.right*((i%2?1:-1)*.421f));
      if(art.style==2)dir=norm(dir+polar(t*4.1f+j*.798f)*.43f);
      if(art.style==3)dir=norm(dir+a.right*((i%5-2)*(.19f+.17f*sinf(t*3.52f))));
      V col=(i%3||id==E_cold)?color:Gold;
      auto& line=star(p,dir*v*rng.range(.36f,1.42f),col,rng.range(.73f,1.884f),rng.range(.044f,.272f),k*.092f,k*.033f);
      line.drag=rng.range(.51f,1.4f);line.fall=10.84f;line.glitter=.671f;line.noise=.396f;
   }
   flare(p+Y*.71f,color,.142f,.24f,4.f*k);
   if(rng.f()<.22f)puff(p+Y*2,Y*2+rng.jitter(),White,7*k,3.57f,.14f);
 }
 if(int(t*30+.48f)%9==0)sound(Sound::Sizzle,jet.p,.26f,rng.range(.81f,1.23f));
}
void Engine::launch(int id,const Lens& cam,float u,float v,float size,int hue,float depth){
 if(id<0||id>=FX_COUNT)return;
 ScopedArt active(art,choose(id,hue));art.right=cam.right();art.base=cam.eye;
 if(id==E_wand){
    wandArt=art;
    aimWand(cam,u,v);if(wandUntil>now)return;
    wandUntil=now+10;wandNext=now;trace.clear();shots++;sound(Sound::Sizzle,wandTip,.43f);return;
 }
 bool nearby=items[id].group==3&&id!=E_candle;
 float z=(nearby?(id==E_cold?94:id==E_square?61:id>=E_cracker?57:39):id==E_step?91:228)*depth;
 Shot a;
 float portrait=min(1.f,cam.aspect*1.15f);
 a.k=size*portrait*depth*cam.tangent()/.516f;
 a.hue=hue;a.front=cam.front();a.right=cam.right();
 a.p=cam.at(u,v,z);
 if(cam.pitch>.416f&&!nearby&&id!=E_step){
    auto aim=norm(cam.ray(u,v));
    a.p=cam.eye+aim*z*1.031f;
 }
 a.p.y=max(a.p.y,max(21.f,23.f*a.k));
 a.base={a.p.x,.337f,a.p.z};
 if(nearby||id==E_step){
    V base=cam.at(u,.56f,z);a.base={base.x,.484f,base.z};
    if(cam.eye.y>15)a.base+=cam.front()*(cam.eye.y*2.15f);
 }
 if((items[id].group==3||id==E_curtain)&&id!=E_wand&&platforms.size()<18){
    auto existing=std::find_if(platforms.begin(),platforms.end(),[&](const Platform& b){return id==b.family&&len(a.base-b.zone.base)<.53f;});
    if(existing==platforms.end())platforms.push_back({now+items[id].seconds+1.86,a,id});
    else existing->until=now+items[id].seconds+1.86;
 }
 shots++;
 art.scale=a.k;art.base=a.base;
 salvo(id,a);
}
void Engine::salvo(int id,Shot a){
 if(spectacle(id,a))return;
 float k=a.k;
 if(items[id].group==3&&id!=E_candle){
   if(id==E_fountain||id==E_square||id==E_cold||id==E_long){
     if(id==E_long&&std::any_of(jets.begin(),jets.end(),[](auto& j){return j.id==E_long;}))return;
     if(jets.size()<17)jets.push_back({now,now+items[id].seconds,now,id,a,a.base,art});
   }else{
     for(int i=0;i<53;i++){
        float t=i*.061f;
        if(id==E_bless)t=.825f*(i/11)+.029f*(i%11);
        if(id==E_lion)t=(i/4)*.275f+(i%4)*.037f;
        if(id==E_door&&i>=50)t=3.2f+(i-50)*.413f;
        after(t,[=,this]{spray(a,id,i);},true);
     }
   }
   return;
 }
 switch(id){
   case E_meteor:{
      if(a.placed){
         // Lift each cluster before releasing the diagonal rain overhead.
         for(int group=0;group<16;group++){
            float phase=group*tau/16.f;
            float side=(group*7%16-7.5f)/7.5f;
            float sign=art.style==1?-1.f:art.style==3&&group%2?-1.f:1.f;
            V target=a.at(side*93,46+21*cosf(phase*2),rng.range(-19,22));
            if(art.style==2)target=a.at(29*cosf(phase),26*sinf(phase),11);
            float flight=rng.range(1.24f,1.57f);
            after(.198f*group,[=,this]{
               whip(a,target,Ice,flight,.61f,.56f);
               if(group%3==0)sound(Sound::Lift,a.base,.32f);
               after(flight,[=,this]{
                  auto c=tone(a,group%3?Ice:Teal,group);
                  flare(target,c,.14f,1.26f,27*k);
                  if(group%2==1)sound(Sound::Flute,target,.23f,rng.range(.68f,1.4f));
                  for(int j=0;j<(group<12?8:7);j++){
                     V speed=a.figure(-sign*rng.range(25,43),-rng.range(41,61),-8);
                     if(art.style==2)speed=a.figure(61*cosf(phase),53*sinf(phase),-12);
                     auto& s=star(target+rng.jitter()*(k*5.1f),speed+rng.jitter()*(k*14.f),
                          lerp(c,Silver,.375f),rng.range(1.44f,2.687f),.77f,.874f*k,.162f*k);
                     s.drag=.078f;s.fall=4.71f;s.tail=c;s.glitter=1.56f;s.brightness=1.66f;
                  }
               });
            },true);
         }
         break;
      }
      for(int j=0;j<124;j++){
        float t=rng.f()*3.15f;
        after(t,[=,this]{
           V p=a.at(rng.range(-136,166),rng.range(36,86),rng.range(-46,47));
           V speed=a.vec(-rng.range(27,42),-rng.range(48,71),rng.range(-3,9));
           if(art.style==1)speed.x*=-1;
           if(art.style==2){p=a.at(44*cosf(t*6.72f),67+17*sinf(t*6.72f),0);speed=a.vec(66*cosf(j*2.4f),-54,rng.range(-8,11));}
           if(art.style==3){p=a.at((j%2?-1:1)*rng.range(0,155),rng.range(25,83),j%2?27:-21);speed.x*=j%2?-1.f:1.f;}
           V col=tone(a,j%3?Ice:Teal,j);
           auto& s=star(p,speed,lerp(col,Silver,.375f),rng.range(1.44f,2.687f),.77f,.874f*k,.162f*k);
           s.drag=.078f;s.tail=col;s.glitter=1.56f;s.brightness=1.66f;
           if(j%18==0){sound(Sound::Flute,p,.213f,rng.range(.68f,1.4f));flare(p,col,.295f,1.77f,47.f*k);}
        },true);
      }
      break;
   }
   case E_jelly5:case E_ballet:case E_rose:{
      constexpr int colors[]={2,1,4,5,6};
      int total=id==E_ballet?9:5;
      for(int i=0;i<total;i++){
        float x=i-(total-1)*.5f;
        Shot b=a.offset(x*(total==5?44.f:28.f),id==E_ballet?cosf(x*1.87f)*31:14*cosf(x*1.5f),i%2?8:-7,total==5?.51f:.397f);
        if(art.style==1)b.p=a.at(x*31,31*sinf(x*1.31f),i%2?15:-18);
         if(art.style==2)b.p=a.at(75*cosf(tau*i/total),32*sinf(tau*i/total),sinf(3*x)*21);
         if(art.style==3)b.p.y+=k*(19-6*fabsf(x));
         b.base=a.port(x*18);
        b.hue=a.hue?a.hue:(id==E_rose?3:colors[i%5]);
        after(id==E_jelly5?.052f*i:id==E_rose?.513f*i:.235f*i,[=,this]{
          if(id==E_rose)sound(Sound::Bell,b.base,.58f,powf(2.f,(i*3)/12.f));
          rise(b,id,1.49f,id==E_ballet);
        },true);
      }
      break;
   }
   case E_step:{
      V last=a.base;
      for(int i=0;i<3;i++){
         V target=a.base+a.vec(i==1?-6:3,i==0?11:i==1?23:43,3*i);
         if(art.style==1)target+=a.vec((i==1?13:-6),i*4.f,0);
         if(art.style==2)target+=a.vec(-9+i*9,4+i*3.f,i*4.f);
         if(art.style==3)target+=a.vec(i==2?4:-2,i*6,1);
         after(i*1.71f,[=,this]{
           V c=tone(a,i==0?Rose:i==1?Jade:Gold,i);
           auto& arc=star(last,target-last,c,1.697f,.731f,.347f*k,.12f*k);
           arc.path=Step;arc.amp=(2.63f+.83f*i)*k;arc.spin=art.style==1?-3.21f:art.style==2?5.49f:art.style==3?7.2f:4.11f;arc.glitter=1.84f;
           sound(Sound::Flute,last,.517f,.85f+i*.21f);
           after(1.68f,[=,this]{bouquet(target,c,94,23,k,1.27f);flare(target,c,.216f,.75f,12);sound(Sound::Tick,target,.48f);});
         },true);
         last=target;
      }
      break;
   }
   case E_gatling:for(int i=0;i<71;i++)after(i*.061f,[=,this]{spray(a,id,i);},true);break;
   case E_candle:for(int j=0;j<9;j++)after(j*.734f,[=,this]{
       Shot b=a.offset(rng.range(-17,17),rng.range(-31,12),0,.42f);
       if(art.style==1)b.p=a.at((j%2?1:-1)*(13+5*j),j*4.f-23,0);
       if(art.style==2)b.p=a.at(45*cosf(tau*j/9),27*sinf(tau*j/9),17*sinf(j*.4f));
       if(art.style==3)b.p=a.at((j%3-1)*46,15*(j/3)-19,(j%3)*9);
       if(!b.hue)b.hue=j%7+1;
       rise(b,E_peony,1.16f,art.style==2);
   },true);break;
   case E_cake:{
       int stages=art.style==3?4:3;
       for(int j=0;j<stages;j++)for(int i=0;i<5;i++){
          int m=2;
          float s=float(i-m)/m;
          Shot b=a.offset(s*111,21*s*s-38+j*15,i%2?23:0,j==stages-1?.67f:.39f);
          if(art.style==1)b.p=a.at(s*91,25*cosf(s*pi)+j*14-14,8*j);
          if(art.style==2)b.p=a.at(s*88*(j%2?-1:1),27*s-12+14*j,11*j);
          b.base=a.port(s*36);if(!b.hue)b.hue=1+((i+2*j)%7);
          after(j*1.58f+(j==stages-1?0:i*.183f),[=,this]{rise(b,j==stages-1?E_chrys:j%2?E_cross:E_peony,1.4f);},true);
       }
       break;
   }
   case E_hills:{
       for(int j=0;j<9;j++){
         auto b=a.offset((j-4)*18,9*cosf(2.f*j),-7,.361f);
         b.base=a.port((j-4)*6);
         after(.46f*j,[=,this]{
           whip(b,b.p,j%3?Gold:Red,1.25f,1.41f,1.17f);
           after(1.26f,[=,this]{bouquet(b.p,Straw,100,42,k*.67f,1.43f);sound(Sound::Tick,b.p,.47f);});
         },true);
       }
       int n=42;
       for(int layer=0;layer<2;layer++)for(int i=0;i<n;i++){
          float u=2.f*i/(n-1)-1;
          float h=58+21*cosf(u*7+art.style*.6f)+11*sinf(u*12)+9*sinf(u*17)+art.style*5*cosf(u*3+layer);
          V p=a.placed?a.at(u*127,h+26*layer-77,layer*16):
             a.base+a.vec(u*127,h+26*layer,layer*16)+a.vec(0,15,0);
          V c=tone(a,lerp(Jade,Ice,(u+1)*.5f),i);
          after(layer*1.19f+i*.052f,[=,this]{
             Shot b=a;b.base=a.port(u*117);
             whip(b,p,c,1.73f,1.35f,1.39f);
             if(i%6==0)sound(Sound::Lift,b.base,.326f);
             after(1.74f,[=,this]{
               bouquet(p,c,25,19,k,1.38f);
               if(i%5==0)flare(p,c,.265f,1.29f,32*k);
             });
          },true);
       }
       break;
   }
   case E_moon:{
      int n=9;
      for(int i=0;i<n;i++){
        auto b=a;b.base=a.port((2.f*i/(n-1)-1)*88);
        V tip=a.placed?a.at(9*cosf(i*tau/n),9*sinf(i*tau/n)):a.p;
        whip(b,tip,Gold,1.97f,1,1.18f);
      }
      sound(Sound::Lift,a.base,.83f);
      after(1.97f,[=,this]{burst(id,a);});break;
   }
   case E_wish:case E_tree:{
      whip(a,a.p,id==E_wish?Gold:Rose,1.32f,1.46f,2.16f);
      after(1.31f,[=,this]{burst(id,a);});break;
   }
   case E_day:{
         for(int l=0;l<2;l++) for(int j=0;j<9;j++){
            auto c=tone(a,Palette[(j+l*3)%8],j);
            Shot b=a;b.base=a.base+a.vec((j-4)*3.14f,0,0);
            float angle=(j-4.f)*.246f;
            if(art.style==1)angle=angle*.54f+(l?1:-1)*.49f;
            if(art.style==2){angle+=l?-.214f:.214f;b.base+=a.vec((4-j)*19,0,0);}
            if(art.style==3)b.base+=a.vec((l?1:-1)*46.f,0,l*11);
            auto target=b.base+a.vec(sinf(angle)*(111-23*l),cosf(angle)*(112-25*l),l*8);
            if(a.placed){
               float spread=dot(b.base-a.base,a.right)/k;
               b.base=a.base;
               target=a.at(sinf(angle)*(99-21*l)+spread*.42f,cosf(angle)*(99-21*l)-66,l*8);
            }
            after(.77f*l+.049f*j,[=,this]{
               whip(b,target,Silver,1.71f); if(j%3==1)sound(Sound::Lift,b.base,.47f);
               for(int i=0;i<35;i++){
                 float f=i/35.f; V p=lerp(b.base,target,1-powf(1-f,1.71f));
                 after(1.71f*f,[=,this]{puff(p,rng.jitter()*1.6f,c,(4.1f+f*3.11f)*k,rng.range(4.17f,6.91f),.89f,true);});
               }
               after(1.71f,[=,this]{
                 for(int m=0;m<11;m++)puff(target+rng.jitter()*6,rng.sphere()*14+Y*1.52f,c,10.2f*k,6.87f,.73f,true);
                 if(j%2==0)sound(Sound::Tick,target,.56f);bouquet(target,Silver,96,19,k,1.84f);
               });
            },true);
         }
         break;
   }
   default:rise(a,id,clamp(1.48f+(.0021f*(a.p.y-79)),1.31f,1.88f),id==E_rocket);
 }
}



