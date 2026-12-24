// Per-shell colour compositions. All values are radiance in linear RGB.
V Star::burn(float u)const{
 if(u<change)return head;
 auto c=lerp(head,second,smooth(change,change+.093f,u));
 return u<finish?c:lerp(c,third,smooth(finish,finish+.113f,u));
}
Art Engine::choose(int id,int hue){
 unsigned round=rounds[id];
 int style=design;
 if(style==4){
    constexpr int sequence[]={3,1,2,0,2,3,0,1};
    style=sequence[(round+(id==E_liuyang||id==E_chrys?0:id*3))%8];
    rounds[id]++;
 }
 style=clamp(style,0,3);
 lastStyle[id]=style;
 Art c;c.id=id;c.hue=hue;c.accent=accent;c.style=style;c.start=now;
 constexpr V ruby{1,.013f,.059f},cobalt{.036f,.133f,1},orchid{.748f,.051f,.661f},
   cyan{.047f,.693f,1},emerald{.041f,1,.318f},lemon{1,.695f,.069f},
   porcelain{1,.832f,.576f},apricot{1,.173f,.018f},lilac{.321f,.048f,1};
 struct Pair{V a,b,c;};
 constexpr Pair combinations[]={
   {ruby,lemon,porcelain},{cyan,lilac,Silver},{Rose,cobalt,Gold},{emerald,lemon,Ice},
   {cobalt,Gold,Silver},{ruby,Silver,apricot},{orchid,cyan,porcelain},{Gold,ruby,Silver},
   {lilac,lemon,Rose},{apricot,emerald,porcelain},{Rose,Silver,orchid},{Ice,emerald,Gold}};
 int season=style+(design==4?int(round/4)*5:0);
 int n=(id*7+season*5)%int(std::size(combinations));
 Pair family=combinations[n];
 if(id==E_liuyang)family=style==1?Pair{Gold,Silver,ruby}:style==2?Pair{cyan,orchid,Silver}:Pair{porcelain,Silver,Gold};
 if(id==E_meteor||id==E_azure||id==E_peacock||id==E_fish)family=style==1?Pair{Ice,cyan,Silver}:style==2?Pair{cobalt,lilac,cyan}:Pair{cobalt,cyan,Gold};
 if(id==E_milan||id==E_wish||id==E_titan||id==E_goldfan||id==E_peak)family=style==1?Pair{Gold,Silver,apricot}:style==2?Pair{Gold,ruby,lemon}:Pair{porcelain,Gold,cobalt};
 if(id==E_heart||id==E_orbit||id==E_rose)family=style==1?Pair{Rose,ruby,porcelain}:style==2?Pair{orchid,Ice,Rose}:Pair{ruby,Gold,Silver};
 if(id==E_wand)family=style==1?Pair{Gold,ruby,Silver}:style==2?Pair{Ice,orchid,Silver}:Pair{Gold,porcelain,Silver};
 c.primary=hue>0&&hue<8?Palette[hue-1]:family.a;
 c.secondary=accent>0&&accent<8?Palette[accent-1]:family.b;
 c.spark=family.c;c.phase=unit(99361u+31*round+399*id)*tau;
 if(!accent&&hue&&dot(c.primary-c.secondary,c.primary-c.secondary)<.13f)c.secondary=family.c;
 return c;
}
void Engine::colorize(Star& s){
 float seed=unit(s.seed+75);
 V p=s.p-art.base;
 float x=dot(p,art.right)/max(.01f,art.scale),y=p.y/max(.01f,art.scale);
 float dx=dot(s.speed,art.right);
 float t=float(s.born-art.start);
 float phi=atan2f(s.speed.y,dx+.0001f);
 float plane=x*.072f+dx*.031f+s.speed.y*.015f;
 bool blueHalf=(x+dx*.486f+(s.speed.y*.179f))<0;
 int zone=abs(int((phi+pi)*1.31f+t*.96f+fabsf(x)*.02f))%8;
 V A=art.hue==8?Palette[zone]:art.primary,B=art.accent==8?Palette[(zone+2)%8]:art.secondary,C=art.spark;
 V base=s.head;
 // Keep the trunk, silver glitter and upper canopy optically distinct in the river festival.
 if(art.id==E_liuyang&&!art.hue&&!art.accent&&art.style==3){
    s.head=base;s.tail=base;
    if(s.radius<.39f*art.scale){
       s.second=lerp(base,seed<.48f?Straw:Silver,.41f);s.change=.35f+.28f*seed;
       if(seed<.37f)s.strobe=21+29*unit(s.seed+11);
    }
    return;
 }
 if(art.style==0){
   if(art.hue){
      s.head=lerp(A,base,.087f);
      s.tail=lerp(A,base,.223f);
   }
   if(art.accent){s.second=B;s.third=B;s.change=.28f+.21f*seed;}
   return;
 }
 if(art.style==1){
    s.head=blueHalf?B:A;
    s.second=blueHalf?A:B;
    s.change=.54f+.21f*seed;
    s.tail=lerp(base,s.head,.81f);
 }else if(art.style==2){
    float sweep=.5f+.5f*sinf(plane+t*2.81f+art.phase);
    s.head=sweep<.54f?A:B;
    s.second=sweep<.54f?B:A;
    s.third=art.accent?B:C;
    s.change=.113f+.31f*sweep;
    s.finish=.538f+.116f*seed;
    s.tail=lerp(s.head,base,.31f);
 }else{
    bool first=cosf((4+art.id%3)*phi+art.phase+(.065f*x+.019f*y))>.02f;
    V pool=first?A:B;
    if(art.id==E_thousand||art.id==E_jelly5||art.id==E_symphony||art.id==E_tri||art.id==E_halo||art.id==E_love||art.id==E_cloud){
       if(!art.hue&&!art.accent)pool=base;
    }
    s.head=seed>.91f&&!art.hue?C:pool;
    s.second=first?B:A;s.third=art.accent?B:C;
    s.change=.269f+.117f*seed;s.finish=.596f+.103f*seed;
    s.tail=lerp(s.head,C,art.accent?.08f:.271f);
    if(seed<.286f)s.strobe=19.f+unit(s.seed+133)*22;
 }
}
void Engine::ornament(int id,Shot a,V col){
 const int style=art.style;
 if(!style)return;
 bool clean=id==E_peony;
 float k=a.k;
 if(id==E_thousand||id==E_bee||id==E_leaves||id==E_cross||id==E_palm){
    int arms=style==1?2:style==2?5:8;
    float r=id==E_thousand?54:39;
    for(int i=0;i<arms;i++){
       float phi=i*tau/arms+(style>1?art.phase:0);
       auto b=a.offset(cosf(phi)*r,sinf(phi)*r*.72f,9*sinf(2*phi),style==1?.46f:.29f);
       float time=.7f+.053f*i;
       auto& link=star(a.p,(b.p-a.p)*1.65f,art.primary,time,.413f,.574f*k,.178f*k);
       link.path=Launch;link.speed=b.p-a.p;link.glitter=1.11f;
       after(time,[=,this]{
          if(id==E_bee||id==E_leaves)leaves(b,id);
          else shell(b,id==E_palm?E_palm:E_chrys,art.spark,id==E_palm?8:67,41,1.73f,.546f,.48f);
          flashAt(b,art.secondary,.47f,false);
          if(i%2==0)sound(Sound::Tick,b.p,.296f,1.06f);
       });
    }
    return;
 }
 if(id==E_willow||id==E_crown||id==E_titan){
    for(int i=0;i<(style==1?2:style==2?4:6);i++){
       float q=i/float(style==1?1:style==2?3:5)*2-1;
       auto b=a.offset(q*47,style==2?14*cosf(q*4.1f)-6:7-21*fabsf(q),13*cosf(q*2.17f),style==1?.547f:.359f);
       after(.79f+.46f*(q+1),[=,this]{
          flashAt(b,art.primary,.284f);shell(b,E_crown,art.secondary,71,51,3.682f,1.36f,.749f);
          sound(Sound::Crackle,b.p,.193f,1.31f);
       });
    }
    return;
 }
 if(id==E_jelly||id==E_rose||id==E_jelly5||id==E_ballet){
    int count=id==E_jelly?style==3?3:2:1;
    for(int i=0;i<count;i++){
       float t=count==1?.5f:float(i)/(count-1);
       auto b=a.offset((t-.5f)*95,10*sinf(t*pi)-11+12*cosf(t*4+art.phase),i%2?19:-21,count==1?.38f:.445f);
       after(.531f+t*.64f,[=,this]{jelly(b,art.secondary);sound(Sound::Tick,b.p,.134f);});
    }
    return;
 }
 if(items[id].group==1||id==E_love||id==E_moon){
    if(style==1){
       for(int side:{-1,1}){
         auto b=a.offset(side*64,8*side,side*13,.377f);
         after(.4f+.12f*side,[=,this]{pattern(b,id==E_moon?E_star:id,col);sound(Sound::Tick,b.p,.148f);});
       }
    }else{
       int n=style==2?268:367;
       for(int j=0;j<n;j++){
          float t=tau*j/n;
          float r=style==2?62:64+6*cosf(t*(id==E_star?5:9));
          auto dx=a.figure(r*cosf(t),r*sinf(t)*(style==2?.471f:.844f)+cosf(t)*14,21*sinf(t));
          auto& s=star(a.p,dx,art.secondary,2.69f+.31f*cosf(t*3),.049f,.481f*k,.061f*k);
          s.path=Shape;s.drag=style==2?1.77f+.54f*sinf(t*2):2.61f;s.glitter=.5f;
          if(style==3&&j%18==1)after(.723f+.219f*sinf(3*t),[=,this]{
              bouquet(a.p+dx,art.spark,17,11,k,.79f);
          });
       }
    }
    return;
 }
 if(id==E_tree||id==E_wish){
    for(int j=0;j<(style==1?2:4);j++){
       auto b=a.offset((j%2?1:-1)*(style==1?49.f:36.f+j*5),-9.f+(j/2)*23,12,.434f);
       b.base=a.port(j%2?6:-6);
       after(.47f*j,[=,this]{
          whip(b,b.p,art.primary,1.24f,.7f,1.52f);
          after(1.22f,[=,this]{shell(b,E_willow,col,95,41,3.75f,1.16f,.68f);});
       });
    }
    return;
 }
 if(style==1){
    shell(a,E_peony,art.secondary,143,34,2.22f,0,0);
    shell(a,E_peony,art.spark,83,16,1.43f,0,0);
 }else if(style==2){
    for(int j=0;j<218;j++){
       float phi=tau*j/218;
       auto d=a.figure(48*cosf(phi),48*sinf(phi),13*cosf(3*phi));
       auto& s=star(a.p,d,art.primary,2.786f,clean?0:.217f,.64f*k,.117f*k);
       s.path=Shape;s.drag=1.71f+.84f*sinf(phi*2);s.glitter=clean?0:.544f;
    }
 }else{
    // Small subsidiary shells share the trajectory and arrival time of an outgoing petal.
    for(int j=0;j<12;j++){
       float angle=j*tau/12+art.phase;
       auto b=a.offset(54*cosf(angle),47*sinf(angle),sinf(3*angle)*21,.29f);
       after(.833f+.17f*cosf(3*angle),[=,this]{
          shell(b,clean?E_peony:E_chrys,art.secondary,44,36.1f,1.79f,clean?0:.417f,clean?0:.32f);
          flashAt(b,art.secondary,.21f,false);
          if(j%3==0)sound(Sound::Tick,b.p,.18f,.91f);
       });
    }
    shell(a,E_peony,art.spark,121,31,2.53f,0,0);
 }
}

