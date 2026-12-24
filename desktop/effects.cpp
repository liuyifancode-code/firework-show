#include "effects.h"
#include <thread>
#include <exception>
namespace fx {
#include "variation.inl"
V Star::position(float t,float wind)const{
 if(t>=landed){
    float u=t-landed;
    V tangent{speed.x,0,speed.z};
    float loss=expf(-drag*landed);
    float impact=max(.0f,(1-loss)*fall/drag-speed.y*loss);
    float bounce=min(1.56f,impact*(.125f+.126f*unit(seed+29)));
    float height=max(.0f,u*(bounce-4.905f*u));
    float slide=loss*(.032f+.033f*unit(seed+63))*(1-expf(-u*9.39f));
    return ground+tangent*slide+Y*height;
 }
 float q=(1-expf(-drag*t))/drag;
 float phase=unit(seed)*tau;
 if(path==Launch||path==Spiral||path==Step){
    float age=sat(t/life);
    float k=1-powf(1-age,path==Step?1.34f:1.71f);
    V loc=p+speed*k;
    float envelope=sinf(pi*age);
    float wobble=age*13.1f+phase;
    if(path==Step){
       loc.y+=sinf(age*pi)*amp*2.71f;
       envelope=powf(max(0.f,envelope),.32f);wobble=spin*age*tau;
    } else if(path==Spiral)wobble=age*spin*tau;
    else loc.x+=wind*.26f*envelope;
    return loc+polar(wobble)*(amp*envelope*(path==Launch?.41f:1));
 }
 if(path==Shape){
    float settle=1-expf(-t*drag);
    float drop=max(0.f,t-life*.644f);
    return p+speed*settle+V{drop*wind*.46f+.082f*sinf(t*4+phase),-.5f*fall*drop*drop+.045f*cosf(t*3+phase),0};
 }
 float slow=t-q;
 V loc=p+speed*q+V{wind*slow,-fall*slow/drag,0};
 if(path==Curl||path==Honey){
    float a=spin*t+phase;
    float w=smooth(0,path==Curl?.56f:.173f,t)*amp;
    loc+=V{sinf(a)+.19f*sinf(2.7f*a),path==Curl?0:cosf(a*1.12f+phase)*.84f,cosf(a)*.74f}*w;
 }else if(path==Shimmer){
    float a=t*spin+phase;
    loc+=V{sinf(a),sinf(a*.72f)*.28f,cosf(a)}*(amp*sat(t));
 }
 return loc;
}
void Star::paint(Frame& f,float age,float wind,float day,int quality)const{
 if(age>landed+.345f)return;
 const float t=min(age,life),q=sat(age/life);
 const V pos=position(t,wind);
 const float fade=1-smooth(.54f,1.f,q);
 const float phase=unit(seed)*tau;
 const bool lift=path==Launch||path==Step||path==Spiral;
 float energy=brightness*(1+day*.95f);
 V glow=burn(q);
 if(age>=landed){
   float c=age-landed;
   glow=lerp(glow,Peach,smooth(.015f,.27f,c));
   energy*=expf(-c*10.46f);
   if(c<.107f)f.star(ground,.072f,lerp(Straw,glow,.68f),.779f*energy,2);
 }
 float flicker=1+noise*(.66f*sinf(phase*3+age*33)+.34f*sinf(age*72+phase));
 if(pos.y>0&&age<life){
   float a=energy*flicker*(lift?1:fade);
   if(strobe>0){float pulse=.5f+.5f*sinf(age*strobe+phase*3.3f+2.3f*sinf(phase+age*7.27f));a*=.134f+1.695f*pulse*pulse;}
   f.star(pos,radius,glow,a*9.6f,radius>.76f?.35f:0);
   if(radius>.295f){
     f.star(pos,radius*4.7f,glow,.147f*a,2);
     if(lift||radius>.78f)f.star(pos,radius*8.7f,glow,.071f*a,2);
   }
 }
 if(silverDust&&quality>0&&age<life&&fade>.012f){
    // Small, independently timed silver fragments split from the larger drops.
    // They keep drifting after the moving head has gone on to change colour.
    int count=quality==2?7:4;
    float tick=age*3.74f;
    for(int m=0;m<count;m++){
       float spinTime=tick+unit(seed+1553*m);
       u32 h=scramble(seed+191*m+709*int(spinTime));
       float fraction=spinTime-floorf(spinTime);
       float t0=.2674f*fraction;
       if(age<t0)continue;
       float dustSize=radius*(.265f+.391f*unit(h+6));
       V vel={unit(h+7)-.5f,unit(h+8)-.71f,unit(h+9)-.5f};
       V tip=pos+vel*(t0*radius*51.f)+Y*(t0*(4.117f*radius-3.54f*t0));
       float strength=smooth(.0f,.156f,fraction)*smooth(.99f,.35f,fraction)*(.44f+unit(h+1)*1.981f);
       V c=lerp(burn(sat((age-t0)/life)),Silver,.27f);
       f.star(tip,dustSize,c,6.94f*energy*strength*fade);
    }
 }
 if(length<=.001f)return;
 float end=max(0.f,age-length);
 if(end>=t)return;
 float dt=t-end;
 float tr=lift?.014f:path==Honey?.022f:path==Curl?.047f:.073f;
 int n=clamp(int(dt/tr)+2,2,quality==2?42:quality==0?14:28);
 V prev=pos;
 for(int j=0;j<n;j++){
    float x=t-dt*(j+1.f)/n;
    V point=position(x,wind);
    float a=sat(1-(age-(x+.5f*dt/n))/length);
    float e=(lift?1:1-smooth(.62f,1.f,x/life));
    float k=a*(.47f+.53f*a)*e;
    if(prev.y>0&&point.y>0&&k>.002f){
      auto color=change<1?lerp(tail,burn(x/life),.39f+.48f*a):lerp(tail,head,a*a*.33f);
      float heat=.71f+.29f*unit(seed+int(x*51));
      if(glitter>.39f&&!lift)heat*=.54f+.75f*unit(seed+int(x*37.12f));
      f.streak(prev,point,width*(.44f+.56f*a),color,energy*(lift?4.9f:2.57f)*k*heat);
    }
    prev=point;
 }
 if(glitter<.005f)return;
 // Shed persistent embers along a time-quantized track. No particle is respawned per display frame.
 float rate=(lift?114.f:38.f)*glitter*(quality==0?.61f:quality==2?1.31f:1);
 int k0=max(0,int(end*rate)),k1=int(t*rate);
 for(int k=k0;k<=k1;k++){
   u32 hash=scramble(seed+k*113);
   float moment=(k+unit(hash))/rate;
   if(moment>t)continue;
   float since=age-moment;
   float u=since/(length*(.5f+.64f*unit(hash+2)));
   if(u>=1)continue;
   float drop=.5f+unit(hash+16);
   V dust{(unit(hash+32)-.5f),unit(hash+24)-.5f,unit(hash+21)-.5f};
   V p0=position(moment,wind);
   float jitter=max(.06f,radius*(lift?1.93f:2.56f));
   V d=dust*(jitter*(.16f+since*1.74f))+V{wind*since*.39f,-since*since*drop*1.338f,0};
   V ember=p0+d;
   if(ember.y<.007f||(age>=landed&&ember.y<ground.y))continue;
   float amp=.54f+unit(hash+1)*1.5f;
   float glint=.56f+.44f*sinf(phase+k*2.17f+age*(14+22*unit(hash)));
   float power=(1-u)*(.235f+.765f*glint)*energy;
   V hot=change<1?lerp(tail,burn(moment/life),.49f):tail;
   V color=lerp(hot*V{1,.46f,.114f},hot,1-u);
   f.star(ember,max(width*.82f,radius*.33f)*amp,color,4.88f*power);
   if(amp>1.64f&&u<.83f)f.streak(ember,ember-d*.144f,width*.48f,color,1.445f*power);
 }
}
void Engine::sound(Sound kind,V p,float volume,float rate){if(audio&&!silent)audio({kind,p,volume,rate});}
void Engine::after(float dt,std::function<void()> cb,bool stream){
 if(future.size()>=6000)return;
 if(art.id<0){future.push({now+dt,events++,stream,art.fromBox,std::move(cb)});return;}
 // Delayed secondary bursts keep their own colours, even when the user fires a different pattern.
 future.push({now+dt,events++,stream,art.fromBox,[this,cue=art,f=std::move(cb)]{
    ScopedArt preserve(art,cue);f();
 }});
}
void Engine::clear(){
 stars.clear();puffs.clear();glows.clear();jets.clear();platforms.clear();trace.clear();future={};wandUntil=0;wandNext=0;wandTrace=0;
}
void Engine::stopRemoteSources(){
 std::erase_if(stars,[](const Star& s){return !s.local;});
 std::erase_if(puffs,[](const Haze& s){return !s.local;});
 std::erase_if(glows,[](const Glow& s){return !s.local;});
 std::erase_if(jets,[](const Jet& j){return !j.target.placed;});
 std::erase_if(platforms,[](const Platform& p){return !p.zone.placed;});
 auto pending=std::move(future);future={};
 while(!pending.empty()){auto p=pending.top();pending.pop();if(p.local)future.push(std::move(p));}
}
void Engine::stopSources(){
 jets.clear();wandUntil=0;
 for(auto& p:platforms)p.until=min(p.until,now+2.5);
 auto saved=std::move(future);future={};
 while(!saved.empty()){
   if(!saved.top().stream)future.push(saved.top());
   saved.pop();
 }
}
Star& Engine::star(V p,V speed,V color,float life,float length,float radius,float width){
 if(stars.size()>18000)return sink;
 // At eye level, trails from many ports can overlap at the one hand-lit
 // tube. Reduce only their cross-section, not the burst or flight length.
 if(art.fromBox&&p.y<art.base.y+.075f&&speed.y>5.f){
    radius*=.683f;width*=.46f;
 }
 auto& s=stars.emplace_back();s.p=p;s.speed=speed;s.head=color;s.tail=color;s.life=life;s.length=length;s.radius=radius;s.width=width;
 s.born=now;s.seed=rng.next();s.local=art.fromBox;lit++;
 if(art.custom())colorize(s);
 return s;
}
void Engine::puff(V p,V v,V c,float r,float life,float a,bool colored,int plume){
 // Keep a dense bank of lift charges from hiding the parcel in white fog.
 // Preserve high-altitude smoke, fire colour and wind drift.
 if(art.fromBox&&!colored){
    float close=smooth(5.2f,.63f,p.y-art.base.y);
    r*=1-.63f*close;
    a*=1-.69f*close;
    v+=Y*(close*1.34f);
 }
 if(colored&&art.custom()){
    float phase=dot(p-art.base,art.right)/max(art.scale,1.e-3f)*.048f;
    auto dye=lerp(art.primary,art.secondary,.5f+.5f*sinf(phase+float(now-art.start)*1.42f));
    if(art.hue&&art.hue!=8&&!art.accent)dye=art.primary;
    if(art.hue!=8||art.accent)c=lerp(c,dye,art.hue||art.accent?.94f:.53f);
 }
 if(puffs.size()<2300)puffs.push_back({now,p,v,c,r,life,a,rng.f()*31,colored,plume,art.fromBox});
}
void Engine::flare(V p,V c,float intensity,float duration,float size,bool blast){
 if(art.fromBox&&p.y<art.base.y+2.1f&&size>1){
    size*=.53f;
    intensity*=.62f;
 }
 if(glows.size()<2200)glows.push_back({now,p,c,intensity,duration,size,blast,art.fromBox});
}
V Engine::tone(const Shot& a,V base,int index)const{
 if(a.hue==0)return base;
 return Palette[a.hue==8?abs(index)%9:clamp(a.hue-1,0,6)];
}
void Engine::flashAt(const Shot& a,V c,float energy,bool smoke){
 bursts++;
 float k=a.k;
 auto tinted=lerp(c,Straw,.19f);
 flare(a.p,c,k*energy*.716f,2.443f,k*81);
 if(flash){
   flare(a.p,tinted,k*energy*1.54f,.335f,k*39,true);
   flare(a.p,White,k*energy*.59f,.144f,k*12,true);
 }
 if(smoke)for(int i=0;i<int(9+energy*3);i++){
   auto dir=rng.sphere();
   puff(a.p+dir*k*rng.range(0,7),dir*k*rng.range(5,22)+Y*2,lerp(White,c,.185f),k*rng.range(14,32),rng.range(4.35f,9.75f),rng.range(.146f,.315f)*min(1.f,energy));
 }
}
void Engine::step(double dt){
 double end=now+max(0.,dt);
 while(!future.empty()&&future.top().at<=end+1e-8){
   auto item=future.top();future.pop();now=item.at;item.doIt();
 }
 for(auto& j:jets)while(j.next<=end&&j.next<j.end){
    now=j.next;ScopedArt active(art,j.art);emitJet(j);j.next+=.033333333333;
 }
 if(!attachOnStep)scatterWand(end);
 now=end;
 std::erase_if(platforms,[&](auto& p){return p.until<=now;});
 std::erase_if(jets,[&](auto& j){return j.end<=now;});
 std::erase_if(stars,[&](auto& s){return now-s.born>=s.life+s.length;});
 std::erase_if(glows,[&](auto& g){return now-g.born>=g.duration;});
 std::erase_if(puffs,[&](auto& g){return now-g.born>=g.life;});
 std::erase_if(trace,[&](auto& p){return now-p.second>1.13;});
}
// With a moving hand resolve the tip after the current pose, including timeline launches.
void Engine::scatterWand(double end){
 if(wandUntil<=0||wandNext>=min(end,wandUntil))return;
 double resume=now;
 ScopedArt active(art,wandArt);
 bool inHand=attachOnStep&&len(wandTip-wandBase)<.65f;
 while(wandNext<min(end,wandUntil)){
    now=wandNext;
    for(int j=0;j<13;j++){
       auto d=rng.sphere()*rng.range(.49f,2.92f);
       if(art.style==1)d+=X*((j%2?1:-1)*1.03f)+Y*.73f;
       if(art.style==2)d=polar(13.7f*float(now-art.start)+j*2.09f)*2.04f+Y*d.y;
       if(art.style==3)d*=.74f+.7f*powf(.5f+.5f*sinf(16.1f*float(now-art.start)),3);
       float wire=inHand?.348f:1.f;
       if(inHand)d*=.79f;
       auto& s=star(wandTip,d,rng.f()>.32f?Straw:Gold,rng.range(.09f,.44f),rng.range(.015f,.063f),.0077f*wire,.0036f*wire);
       s.handheld=true;s.drag=rng.range(2.86f,6.16f);s.fall=5.4f;s.brightness=rng.range(.74f,1.51f);s.glitter=.53f;
    }
    flare(wandTip,Straw,.16f,.127f,inHand?.064f:.15f);
    if(inHand&&rng.f()<.37f)puff(wandTip,Y*.195f+rng.jitter()*.17f,Silver,.155f,.638f,.104f);
    if(rng.f()<.16f)sound(Sound::Tick,wandTip,.175f,rng.range(1.4f,2.3f));
    wandNext+=.023;
 }
 now=resume;
}
void Engine::aimWand(const Lens& cam,float u,float v){
 V target=cam.at(clamp(u,.08f,.92f),clamp(v,.04f,.88f),3.05f);
 wandAt(cam.at(u+.178f,1.16f,2.29f),target);
}
void Engine::wandAt(V base,V target){
 wandBase=base;
 float distance=len(wandTip-target);
 if(now<wandUntil&&distance>=.95f){
    trace.clear();
    std::erase_if(stars,[](const Star& s){return s.handheld;});
    std::erase_if(glows,[](const Glow& s){return s.radius<.151f&&!s.flash;});
 }
 if(now<wandUntil&&distance<.95f&&distance>.006f&&trace.size()<460){
   if(trace.empty())trace.push_back({wandTip,now});trace.push_back({target,now});
 }
 wandTip=target;
}
namespace {
// Independent fragments have no RNG or D3D access. Contiguous slices are merged in the original
 // order, so overflow, occlusion and postprocess behaviour stay independent of the worker count.
struct SparkJobs {
 struct Part {
    Frame output;
    const Star *begin=nullptr,*end=nullptr;
    float wind=0,sky=0;int quality=1;
    double now=0;
    PTP_WORK job=nullptr;
    std::exception_ptr fault;
    void paint(Frame& out){
       for(auto s=begin;s!=end;++s)s->paint(out,float(now-s->born),wind,sky,quality);
    }
    static void CALLBACK run(PTP_CALLBACK_INSTANCE,void* opaque,PTP_WORK){
       auto& p=*static_cast<Part*>(opaque);
       try{p.output.sparks.clear();p.paint(p.output);}catch(...){p.fault=std::current_exception();}
    }
 };
 std::array<Part,6> tasks;
 int lanes=1;
 SparkJobs(){
   int n=clamp(int(std::thread::hardware_concurrency())/2,1,int(tasks.size()));
   for(int j=1;j<n;j++){
      auto& p=tasks[j];p.job=CreateThreadpoolWork(Part::run,&p,nullptr);
      if(!p.job)break;
      lanes++;
   }
 }
 ~SparkJobs(){for(int i=1;i<lanes;i++)CloseThreadpoolWork(tasks[i].job);}
 void draw(Frame& f,const Engine& e,float sky,int quality){
    size_t size=e.stars.size();
    if(!size)return;
    int count=min(lanes,1+int(size/930));
    for(int j=0;j<count;j++){
       auto& p=tasks[j];p.fault={};p.sky=sky;p.wind=e.wind;p.quality=quality;p.now=e.now;
       p.begin=e.stars.data()+size*j/count;p.end=e.stars.data()+size*(j+1)/count;
       if(j>0)SubmitThreadpoolWork(p.job);
    }
    try{tasks[0].paint(f);}catch(...){tasks[0].fault=std::current_exception();}
    if(count==1&&!tasks[0].fault)return;
    size_t needed=f.sparks.size();
    for(int j=1;j<count;j++){
       WaitForThreadpoolWorkCallbacks(tasks[j].job,FALSE);
       needed+=tasks[j].output.sparks.size();
    }
    for(int j=0;j<count;j++)if(tasks[j].fault)std::rethrow_exception(tasks[j].fault);
    if(needed>f.sparks.capacity())f.sparks.reserve(needed+needed/3);
    for(int j=1;j<count;j++){
       auto& sparks=tasks[j].output.sparks;
       f.sparks.insert(f.sparks.end(),sparks.begin(),sparks.end());
    }
 }
};
}
void Engine::render(Frame& f,const Settings& cfg,const Lens& lens)const{
 float day=daylight(cfg.minute/60.f);
 for(const auto& b:platforms)platform(b,f);
 // Radiance of burning stars continues to illuminate the air and water after the initial burst.
 struct Cloud{V position{},color{};float power=0;};
 Cloud clusters[9]{};
 static thread_local SparkJobs jobs;
 jobs.draw(f,*this,day,cfg.quality);
 for(const auto& s:stars){
    float age=(float)(now-s.born);
    if(age<s.life&&age>=0&&s.radius>.07f){
       V p=s.position(age,wind);
       if(p.y<.037f)continue;
       float intensity=s.radius*s.radius*s.brightness*(1-smooth(.47f,1.f,age/s.life));
       if(s.path==Launch||s.path==Step||s.path==Spiral)intensity*=2.13f;
       int slot=clamp(int(floorf((p.x+160.f)/106.667f)),0,2)+3*clamp(int(p.y/48),0,2);
       auto& c=clusters[slot];c.power+=intensity;c.position+=p*intensity;c.color+=s.burn(age/s.life)*intensity;
    }
 }
 for(const auto& cluster:clusters)if(cluster.power>.041f){
    auto p=cluster.position/cluster.power;
    float energy=(1-expf(-cluster.power*.0161f))*.227f;
    f.light(p,cluster.color/cluster.power,energy);
 }
 for(const auto& g:glows){
   float t=sat(float(now-g.born)/g.duration);
   float e=g.strength*(1-t)*(1-t);
   if(e<.00005f)continue;
   if(g.radius>2)f.light(g.p,g.col,e);
   float size=g.radius*(g.flash?.36f+1.28f*t:.412f+.81f*t);
   f.star(g.p,size,g.col,e*(g.flash?.86f:.071f),2);
   if(g.flash)f.star(g.p,size*.237f,lerp(g.col,White,.39f),e*11.73f,.36f);
 }
 for(const auto& p:puffs){
    if(!cfg.smoke&&!p.colored)continue;
    float age=float(now-p.born),t=age/p.life;
    V point=p.p+p.velocity*((1-expf(-1.27f*age))/1.27f)+V{wind*age,age*.48f,0};
    if(p.plume){
       float phase=p.seed+1.192f*age;
       float wave=.111f*p.size*smooth(.01f,.4f,t);
       point+=V{cosf(phase*.77f),sinf(phase*.561f)+t*2.11f,sinf(phase)}*wave;
    }
    float sz=p.size*(.21f+.79f*sqrtf(t));
    float alpha=p.density*(1-smooth(.22f,1.f,t))*smooth(0,.083f,age);
    if(alpha>.002f)f.puff(point,p.col,sz,alpha,p.seed,t*2.7f,p.colored?1.f:-float(p.plume));
 }
 bool handheld=attachOnStep&&len(wandTip-wandBase)<.65f;
 float wireScale=handheld?.354f:1.f;
 if(now<wandUntil){
   if(!handheld||(cfg.third&&!cfg.view)){
      f.actors.pole(wandBase,wandTip,.0056f,Surface{{.26f,.24f,.21f},0,.56f,.53f},7,.0044f);
      f.streak(wandTip,wandBase,.0057f,{.21f,.232f,.247f},.76f);
   }
   f.streak(wandTip,lerp(wandTip,wandBase,.047f),.009f*wireScale,Peach,2.1f,1);
   V wandLight=(wandArt.style||wandArt.accent)?lerp(wandArt.primary,wandArt.secondary,.5f+.5f*sinf(float(now-wandArt.start)*3)):wandArt.hue?tone(Shot{.hue=wandArt.hue},Gold):Gold;
   f.star(wandTip,.057f*wireScale,lerp(wandLight,Straw,.41f),8,.4f);f.star(wandTip,.31f*wireScale,wandLight,.32f,2);
   if(handheld){
      float pulse=.257f+.053f*sinf(float(now)*113)+.065f*cosf(float(now)*59);
      f.closeLight(wandTip,lerp(wandLight,Straw,.335f),pulse);
   }else f.light(wandTip,wandLight,.142f);
 }
 for(size_t j=1;j<trace.size();j++){
   auto& a=trace[j-1];auto& b=trace[j];float k=1-sat((float)(now-a.second)/1.135f);
   if(len(b.first-a.first)<.91f)f.streak(a.first,b.first,.0091f*wireScale,(wandArt.style||wandArt.accent)?lerp(wandArt.primary,wandArt.secondary,k):wandArt.hue?wandArt.primary:Straw,1.76f*k*k);
 }
 V dir=lens.dir();std::stable_sort(f.smoke.begin(),f.smoke.end(),[&](const auto& a,const auto& b){return dot(a.pos.xyz(),dir)>dot(b.pos.xyz(),dir);});
}
void Engine::whip(const Shot& a,V target,V c,float time,float brightness,float tail){
 auto& line=star(a.base,target-a.base,c,time,tail,a.k*.72f,a.k*.227f);
 line.path=Launch;line.brightness=brightness;line.glitter=1.46f;line.tail=lerp(c,Gold,.46f);line.noise=.268f;
}
void Engine::rise(Shot a,int id,float time,bool spiral){
 auto c=tone(a,Straw);
 float k=a.k;
 auto& line=star(a.base,a.p-a.base,c,time,.71f,k*.788f,k*.22f);
 line.path=spiral?Spiral:Launch;line.glitter=1.45f;line.amp=spiral?4.57f*k:1.03f*k;line.spin=4.26f;line.tail=Gold;line.noise=.29f;
 for(int j=0;j<21;j++){
    auto f=float(j)/21.f;V p=line.position(f*time,wind);
    after(f*time,[=,this]{puff(p,rng.jitter()*1.3f,White,5.65f*k,4.5f,.223f*(1-.7f*f));});
 }
 sound(spiral?Sound::Flute:Sound::Lift,a.base,.674f*k,rng.range(.81f,1.18f));
 flare(a.base+Y*.74f,Gold,.25f*k,.324f,7.8f*k,true);
 after(time,[=,this]{burst(id,a);});
}
void Engine::bouquet(V p,V col,int count,float velocity,float scale,float life,bool tail){
 for(int j=0;j<count;j++){
   auto c=lerp(col,Straw,rng.f()*.31f);
   auto& one=star(p,rng.sphere()*velocity*scale*rng.range(.52f,1.18f),c,life*rng.range(.71f,1.24f),tail?life*.431f:0,.37f*scale,.097f*scale);
   one.glitter=.45f;one.brightness=1.13f;one.drag=1.62f;one.noise=.44f;
 }
}
void Engine::shell(Shot a,int id,V c,int count,float radius,float life,float length,float glitter){
 bool cascade=id==E_titan||id==E_willow||id==E_crown;
 bool plume=id==E_palm;
 float initial=rng.f()*tau,k=a.k;
 int n=max(10,int(count*density));
 for(int i=0;i<n;i++){
   float y=(i+rng.range(.08f,.92f))*2/n-1;
   if(id==E_crown)y=.05f+.95f*(y*.5f+.5f);
   if(plume)y=.18f+.76f*(y*.5f+.5f);
   float ang=initial+i*2.39996323f+rng.range(-.049f,.049f);
   V dir=polar(ang)*sqrtf(sat(1-y*y))+Y*y;
   if(art.style&&count>=65){
      float theta=atan2f(y,dot(dir,a.right));
      if(art.style==1){
        float sign=dot(dir,a.right)<0?-1.f:1.f;
        dir=dir*.82f+a.right*(sign*.177f)+Y*(.065f*sign);
      }else if(art.style==2){
        float arc=theta+sin(ang*3)*.156f+art.phase;
        float petal=.874f+.153f*cosf((5+art.id%4)*arc);
        dir*=petal;
        if(i%6==3)dir=(a.right*cosf(theta)+Y*sinf(theta))*.748f+a.front*(y*.11f);
      }else if(i%3){
        dir*=.91f+.09f*cosf(theta*7+1.26f);
      }
   }
   float depth=powf(rng.f(),5.18f);
   float variation=1+(rng.f()-.5f)*(cascade?.23f:id==E_peony?.091f:.137f)-depth*(cascade?.25f:id==E_peony?.073f:.132f);
   float speed=radius*variation*k;
   float drag=cascade?1.081f:1.395f;
   if(plume)drag=.885f;
   V velocity=dir*(speed*drag);
   velocity.y+=k*(cascade?15.1f:5.66f);
   if(id==E_willow||id==E_titan)velocity.y=velocity.y*.91f+6.38f*k;
   float duration=life*rng.range(cascade?.714f:.793f,1.164f);
   float width=k*rng.range(.096f,.178f),tip=k*rng.range(.399f,.671f);
   if(id==E_peony)tip*=1.23f;
   if(plume){width*=2.45f;tip*=1.76f;}
   V head=tone(a,c,i);
   if(id==E_titan)head=lerp(head,Silver,.41f);
   if(id==E_chrys&&i%9==2)head=lerp(head,Straw,.29f);
   auto& one=star(a.p,velocity,head,duration,length*rng.range(.7f,1.14f),tip,width);
   one.tail=id==E_titan?tone(a,Gold,i):lerp(head,Gold,id==E_willow?.587f:.11f);
   one.glitter=glitter*rng.range(.56f,1.23f);
   one.drag=drag*rng.range(.931f,1.075f);one.fall=(cascade?12.74f:9.81f)*min(1.f,k+.18f);
   one.brightness=rng.range(.617f,1.43f);
   one.noise=cascade?.57f:.24f;
   if(art.style==2&&id!=E_peony){
     one.path=Curl;one.amp=k*rng.range(.23f,1.36f);one.spin=rng.range(3,6);
     one.length*=1.18f;
   }
   if(art.style==3&&i%5==2)one.strobe=23+unit(one.seed)*18;
   if(!cascade&&!plume&&id!=E_peony&&i%4==2){one.path=Shimmer;one.spin=rng.range(2.1f,5.8f);one.amp=k*rng.range(.14f,.478f);}
   if(id==E_titan||id==E_willow){one.path=Shimmer;one.spin=rng.range(3.2f,6.4f);one.amp=rng.range(.046f,.48f)*k;}
   if(plume){
      auto leader=one;
      for(int p=0;p<11;p++){
        auto& s=star(leader.p,velocity+rng.jitter()*(k*11.8f),lerp(leader.head,Gold,.6f),duration*rng.range(.71f,1.01f),.647f,tip*.44f,width*.326f);
        s.glitter=1.35f;s.drag=leader.drag;s.brightness=.59f;s.fall=leader.fall;
      }
   }
   if(length>0&&i%7==3&&!plume){
      auto path=one;float at=rng.range(.15f,.85f);
      V p=path.position(at,wind);
      after(at,[=,this]{puff(p,path.speed*.074f,White,k*rng.range(4,12),rng.range(3.3f,6.71f),rng.range(.074f,.137f));});
   }
 }
}
#include "pontoon.inl"
#include "festival.inl"
#include "spectacle.inl"
#include "patterns.inl"
#include "program.inl"
}


