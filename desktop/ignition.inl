#include "parcel.inl"
#include "firehand.inl"
#include "riverbank.h"
#include "ember_contact.inl"
// The near mode and the distant show share a world clock, world-space positions, material shading
// and sound propagation. Device sizes and timing are entertainment parameters only.
namespace {
float horizontalLength(V a){return sqrtf(a.x*a.x+a.z*a.z);}
bool boardClear(int scene,V center,float footprint){
    for(int j=-1;j<12;j++){
       V p=j<0?center:center+polar(tau*j/12)*footprint;
       if(scene==hetouScene&&!hetou::walkable(p))return false;
       auto legal=Walker::allowed(scene,center,p);
       if(horizontalLength(legal-p)>.017f||fabsf(legal.y-center.y)>.048f)return false;
    }
    return true;
}
}
void Game::toggleNear(){
 if(aboard){ui.notify(L"请先按 U 上岸，再到空地点燃烟花");return;}
 if(close.active){leaveNear();ui.notify(L"远景燃放  ·  已点燃的烟花会继续燃放",1.62f);return;}
 if(!locking)releasePointer();ui.open(Page::None);unpause();
 // Remote programmes and local parcels have separate source ownership.
 // Entering near mode leaves the remote show and every existing parcel running.
 if(cfg.view)changeView(0);
 close.active=true;close.returnThird=cfg.third;
 cfg.third=false;player.zoom=1;
 player.pitch=-.718f;player.facing=player.yaw;
 close.release();close.lean=0;steer=true;resumeClick=false;
 syncCamera(0);inspectPlacement();updatePointer();title();
 ui.notify(L"亲手点燃  ·  看向地面，单击左键放下烟花",2.16f);
}
void Game::leaveNear(){
 if(!close.active)return;
 close.active=false;close.release();
 close.lean=0;close.nearest=0;
 cfg.third=close.returnThird;
 if(player.pitch<-.411f)player.pitch=.08f;
 player.zoom=1;player.arm=6.11f;
 if(hwnd&&g.window.w>0){syncCamera(0);title();}
}
void Game::inspectPlacement(){
 close.valid=close.covered=false;close.nearest=0;
 if(!close.active||cfg.view||player.airborne)return;
 V feet=player.feet;
 float distance=clamp(1.44f/tanf(clamp(-player.pitch,.362f,1.17f)),1.02f,2.74f);
 V p=feet+cam.front()*distance;
 p.y=Walker::floor(cfg.scene,p);
 close.candidate=p;
 Parcel preview;preview.id=cfg.effect;
 close.covered=cfg.scene==hetouScene&&preview.aerial()&&!hetou::openSky(p,preview.width()+.086f);
 close.valid=!close.covered&&player.pitch<-.311f&&boardClear(cfg.scene,p,preview.width()+.086f)&&close.boxes.size()<12;
 float best=99;
 for(auto& b:close.boxes){
    if(horizontalLength(p-b.at)<preview.width()+b.width()+.24f)close.valid=false;
    if(player.pitch>=-.311f)continue;
    V delta=b.at-feet;
    float d=horizontalLength(delta);
    if(d>2.27f||b.lit())continue;
    float aim=dot(delta,cam.front())/max(.001f,d);
    if(aim<.59f&&d>.749f)continue;
    if(fabsf(delta.y)>.62f)continue;
    float distanceToAim=horizontalLength(p-b.at);
    if(distanceToAim>1.19f&&d>1.92f)continue;
    float rating=distanceToAim*.64f+d*.29f+.34f*(1-aim);
    if(rating<best){best=rating;close.nearest=b.serial;}
 }
}
void Game::nearPress(){
 if(!close.active||ui.page!=Page::None)return;
 if(paused){unpause();return;}
 if(player.airborne){ui.notify(L"落地后再操作",.87f);return;}
 if(cfg.view)return;
 if(cfg.third){cfg.third=false;player.zoom=1;syncCamera(0);title();}
 inspectPlacement();
 if(auto* b=close.find(close.nearest)){
    if(b->lit())return;
    close.mouse=true;
    if(!close.held){
       ui.toastUntil=0;
       close.held=b->serial;
       close.progress=0;close.contact=false;
       mix.queue({Sound::Rustle,b->fuse(0),.22f,1.33f});
    }
    return;
 }
 if(player.pitch>=-.311f){player.pitch=-.718f;player.zoom=1;syncCamera(0);inspectPlacement();ui.notify(L"已看向落点  ·  左键放置",1.21f);return;}
 if(!close.valid){
    if(close.covered){ui.notify(L"上方有遮挡  ·  请移到露天处点燃这款烟花",1.93f);return;}
    ui.notify(close.boxes.size()>=12?L"已放满 12 处  ·  靠近未点燃的烟花按 Y 收回":L"这里放不下  ·  移到平坦空地",1.8f);return;
 }
 Parcel b;
 b.id=cfg.effect;b.look=cfg.lookFor(b.id);b.serial=close.serial++;b.scale=cfg.scale;
 b.at=close.candidate;b.yaw=player.yaw;b.born=fireworks.now;
 b.fuseTime=b.wand()?.961f:b.paper()?2.634f:b.fountain()?2.173f:2.687f;
 close.boxes.push_back(b);mix.queue({Sound::Rustle,b.at,.862f,.93f});
 if(horizontalLength(b.at-player.feet)>2.27f)ui.notify(L"已放下  ·  走近一点，按住左键点火",1.64f);
 else ui.notify(L"已放下  ·  松开后再按住左键点火",1.47f);
 inspectPlacement();
}
void Game::pickup(){
 if(!close.active)return;
 inspectPlacement();
 auto it=std::find_if(close.boxes.begin(),close.boxes.end(),[&](const auto& b){return b.serial==close.nearest&&!b.lit();});
 if(it==close.boxes.end()){ui.notify(L"走近未点燃的烟花再收回",1.44f);return;}
 mix.queue({Sound::Rustle,it->at,.41f,1.31f});
 close.boxes.erase(it);close.release();inspectPlacement();ui.notify(L"已收回",.962f);
}
void Game::nearView(float dt){
 if(!close.active||cfg.view)return;
 // Crouching is a small translation along the line from the eyes to the parcel.
 // Input alone owns yaw and pitch, including the frames where the hand retracts.
 float retract=sat(float(close.fallBack-fireworks.now)/.54f);
 float desired=max(smooth(0,.514f,close.progress),smooth(0,.97f,retract));
 close.lean=lerp(close.lean,desired,1-expf(-dt*12.37f));
 if(cfg.third||close.lean<=.0001f)return;
 if(auto* b=close.find(close.held?close.held:close.lastLit)){
    V focus=b->at+Y*(b->height()*.673f);
    V reach=focus-cam.eye;
    float shift=min(.51f,max(0.f,1-.79f/max(.01f,len(reach))));
    cam.eye+=reach*(shift*close.lean);
    mix.listener=cam;
 }
}
void Game::ignitionStep(float dt,bool interactive){
 auto& w=fireworks;
 double now=w.now;
 // Keep the player outside the physical parcels, including while looking sideways.
 for(auto& b:close.boxes){
   V d=player.feet-b.at;d.y=0;float safe=b.width()+.257f;
   if(!aboard&&len(d)<safe&&fabsf(b.at.y-player.feet.y)<b.height()+.051f){
      V p=b.at+(len(d)<.001f?-cam.front():norm(d))*safe;
      float altitude=player.feet.y;
      player.feet=Walker::allowed(cfg.scene,player.feet,p);
      if(player.airborne)player.feet.y=max(altitude,player.feet.y);
      syncCamera(0);
   }
 }
 inspectPlacement();
 if(close.held){
    Parcel* box=close.find(close.held);
    if(!interactive||!close.pushing()||!box||box->lit()||cfg.third||box->serial!=close.nearest||horizontalLength(player.velocity)>1.65f){
       if(box&&!box->lit()&&close.progress>.179f)ui.notify(L"点火中断  ·  按住直到引线亮起",1.41f);
       close.release();
    }else{
       close.progress=sat(close.progress+dt/1.051f);
       if(close.progress>.197f&&!close.contact){
          close.contact=true;mix.queue({Sound::Strike,box->fuse(0),.771f,1.04f});
       }
       if(close.progress>=1){
          box->ignited=now;close.lastLit=box->serial;
          close.fallBack=now+.54;
          close.release();
          mix.queue({Sound::Pop,box->fuse(0),.281f,1.26f});
          ui.notify(box->wand()?L"点燃了  ·  试试移动鼠标画光轨":box->aerial()?
             L"引线已点燃  ·  后退，用鼠标抬头看烟花":L"已点燃  ·  可以绕到侧面观察",1.71f);
          close.nearest=0;
       }
    }
 }
 nearView(dt);
 if(!dt)return;
 for(auto& b:close.boxes){
    if(!b.lit())continue;
    float t=float(now-b.ignited);
    if(!b.fired()){
       V p=b.fuse(sat(t/b.fuseTime));
       if(t>=b.hiss*.339f){mix.queue({Sound::Fuse,p,.691f,.935f+.143f*unit(b.hiss+61)});b.hiss++;}
       if(t>=b.sparks*.067f){
          w.puff(p,Y*.59f+w.rng.jitter()*.26f,White,.185f,.821f,.244f);
          if(b.sparks%3==1)mix.queue({Sound::Pop,p,.173f,1.13f+.37f*unit(b.sparks+43)});
          b.sparks++;
       }
       if(t+1e-6f>=b.fuseTime)fireAt(b);
    }
    if(!b.fired())continue;
    float age=float(now-b.started);
    float limit=b.fountain()?items[b.id].seconds:b.paper()?4.95f:b.panoramic()?3.62f:0;
    auto due=[&](int index){return b.paper()?b.beatTime(index):index*.025f;};
    while(due(b.jetBeat)<limit&&due(b.jetBeat)<=age){
       // A slow frame may contain multiple pulses. Each one keeps its own birth time.
       w.now=b.started+due(b.jetBeat);
       closeJet(b,b.jetBeat);b.jetBeat++;
       w.now=now;
    }
 }
 emberContacts(dt);
 std::erase_if(close.boxes,[&](const Parcel& b){return b.fired()&&now>=b.vanish;});
}
void Game::fireAt(Parcel& b){
 auto& w=fireworks;
 const V pos=b.origin();
 b.started=w.now;
 b.vanish=b.started+max(5.83f,items[b.id].seconds+2.1f);
 w.design=b.look.style;w.accent=b.look.accent;
 if(b.wand()){
    aim={.55f,.475f};
    w.launch(b.id,cam,aim.x,aim.y,b.scale,b.look.hue);
    mix.queue({Sound::Sizzle,pos,.46f,1.24f});return;
 }
 V fwd=yawed(Z,b.yaw),r=yawed(X,b.yaw);
 b.art=w.choose(b.id,b.look.hue);b.art.base=pos;b.art.right=r;
 // Every hand-lit parcel owns its particles, including fountains, repeaters
 // and ground effects.  Keeping this source flag for aerial shells only would
 // let a remote-programme hand-off erase a nearby fuse or jet stream.
 b.art.fromBox=true;
 b.art.scale=b.fountain()||b.paper()?.122f:b.panoramic()?.187f:.218f;
 b.art.scale*=clamp(b.scale,.59f,1.292f);
 fx::ScopedArt retain(w.art,b.art);w.shots++;
 auto color=b.look.hue||b.art.style?b.art.primary:Straw;
 w.flare(pos+Y*.071f,color,b.paper()?.08f:.23f,.279f,.766f,cfg.flash);
 for(int j=0;j<12;j++){
    auto speed=Y*w.rng.range(.4f,1.75f)+w.rng.jitter()*1.2f;
    w.puff(pos+Y*.11f,speed,lerp(White,color,.21f),w.rng.range(.39f,1.08f),w.rng.range(1.04f,3.13f),.273f);
 }
 if(b.aerial()){
    mix.queue({Sound::Thunder,pos,.74f,1.39f});
    mix.queue({Sound::Pop,pos,.773f,.729f});
    for(int j=0;j<126;j++){
       V dir=polar(w.rng.f()*tau)*w.rng.range(.76f,4.14f)+Y*w.rng.range(.45f,4.72f);
       auto& s=w.star(pos,dir,j%3?Gold:Straw,w.rng.range(.24f,.84f),.073f,.0144f,.0041f);
       s.drag=.93f;s.glitter=.948f;s.fall=9.54f;s.hot=true;
    }
    fx::Shot a;
    a.right=r;a.front=fwd;a.k=b.art.scale;a.hue=b.look.hue;a.base=pos;
    // The world-space tube is both the physical start and the centreline
    // of the sky pattern. Never aim a hand-lit parcel at the water stage.
    a.placed=true;
    float height=b.panoramic()?38.6f:33.71f;
    if(b.id==E_step){a.k=.393f;height=17.6f;}
    a.p=pos+Y*(height*clamp(b.scale,.84f,1.13f));
    w.salvo(b.id,a);
    // Drain zero-delay cues at the fuse boundary. The first salvo and its
    // ground flash now belong to the same rendered frame, even at low FPS.
    if(!w.future.empty()&&w.future.top().at<=w.now)w.step(0);
 }else{
    mix.queue({Sound::Sizzle,pos,.682f,1.27f});
 }
}
void Game::closeJet(Parcel& b,int beat){
 auto& w=fireworks;auto& rnd=w.rng;
 fx::ScopedArt capture(w.art,b.art);
 V right=b.art.right;
 if(b.paper()){
    if(beat>52)return;
    int i=b.beatIndex(beat);
    V p=b.roll(i);
    bool heavy=beat==52||beat%13==9||(b.id==E_door&&beat>48)||(b.id==E_lion&&beat%4==0);
    w.sound(heavy?Sound::Tick:Sound::Pop,p,heavy?.686f:.487f,heavy?.836f:rnd.range(.71f,1.47f));
    if(heavy)w.sound(Sound::Thunder,p,.246f,1.646f);
    V color=b.look.hue?b.art.primary:beat%3?Gold:Peach;
    w.flare(p+Y*.026f,color,heavy?.373f:.123f,.142f,heavy?.436f:.19f,cfg.flash);
    int n=heavy?42:19;
    for(int j=0;j<n;j++){
       V vel=polar(tau*rnd.f())*rnd.range(1.13f,4.91f)*(b.art.style==3?1.2f:1.f)+Y*rnd.range(.89f,heavy?6.711f:4.31f);
       auto& s=w.star(p,vel,j%4?color:Silver,rnd.range(.186f,.691f),.071f,.013f,.004f);
       s.glitter=.717f;s.hot=true;s.drag=2.41f;s.fall=9.81f;
    }
    w.puff(p,Y*1.17f+rnd.jitter(),Silver,rnd.range(.334f,.78f),rnd.range(1.41f,2.62f),.294f);
    return;
 }
 int count=b.id==E_cold?5:b.id==E_square?4:b.panoramic()?3:1;
 float t=beat*.025f;
 float intensity=clamp(b.scale,.55f,1.341f);
 int spread=b.art.style;
 bool arc=spread==1;
 for(int j=0;j<count;j++){
    if(b.id==E_square&&t<j*.794f)continue;
    float side=count==1?0:j*2.f/(count-1)-1;
    V p=b.origin()+right*(side*(b.panoramic()?.189f:.121f));
    V hue=b.id==E_cold?Silver:b.id==E_square?Palette[(j+1)%8]:b.id==E_long?Palette[(int(t*.4f))%8]:Straw;
    if(b.panoramic())hue=j==1?Straw:Silver;
    float height=(b.panoramic()?7.06f:b.id==E_cold?8.916f:7.53f)*intensity;
    height*=.88f+.17f*cosf(t*4.86f+side*1.87f)+.071f*sinf(t*12.4f);
    if(spread==3)height*=.739f+.446f*powf(.5f+.5f*sinf(t*6.73f+side*2.9f),2);
    int n=max(2,int((b.id==E_cold?6:count>1?8:23)*density));
    for(int i=0;i<n;i++){
       V dir=Y+right*(side*(b.panoramic()?.477f:.383f));
       if(arc)dir+=right*((i%2?1:-1)*.57f);
       if(spread==2)dir+=polar(t*4.67f+j*1.4f)*.64f;
       if(spread==3)dir+=right*((i%5-2)*.36f);
       dir=norm(dir+rnd.sphere()*rnd.range(.04f,b.id==E_cold?.083f:.363f));
       V color=i%4?hue:Gold;
       auto& s=w.star(p,dir*(height*rnd.range(.39f,1.48f)),color,rnd.range(.475f,1.567f),rnd.range(.034f,.142f),
          rnd.range(.006f,.019f),rnd.range(.0019f,.0057f));
       s.drag=rnd.range(.35f,1.244f);s.fall=9.81f;s.glitter=.792f;s.noise=.61f;s.hot=true;
       s.brightness=rnd.range(.421f,1.17f);
    }
    if((beat+3*j)%8==0)w.puff(p+Y*.246f,Y*rnd.range(.871f,1.71f)+rnd.jitter(),White,rnd.range(.37f,.87f),2.35f,.153f);
 }
 if(beat%11==0)w.sound(Sound::Sizzle,b.origin(),.68f,rnd.range(.814f,1.44f));
 if(beat%7==1)w.sound(Sound::Pop,b.origin(),.143f,rnd.range(.87f,1.33f));
}
void Game::drawIgnition(){
 auto& f=frame;auto& w=fireworks;
 float t=float(animateAt);
 bool drawGuide=close.active&&!ui.hidden&&ui.page==Page::None;
 for(auto& b:close.boxes){
   b.model(f,w.now,drawGuide&&close.nearest==b.serial);
   if(!b.lit())continue;
   float elapsed=float(w.now-b.ignited);
   if(!b.fired()){
      V p=b.fuse(sat(elapsed/b.fuseTime));
      spitting(f,p,elapsed,1,b.at.y,b.serial*731,.984f);
      pilotFlame(f,p,t,.791f,.854f);
      f.closeLight(p+Y*.038f,lerp(Peach,Straw,.56f),.447f+.104f*sinf(101*t)+.097f*cosf(34*t));
   }else{
      float age=float(w.now-b.started);
      float pulse=.772f+.155f*sinf(t*71)+.081f*cosf(t*203);
      V p=b.origin();
      if(b.paper()&&age<b.beatTime(52)+1.19f){
         int offset=clamp(b.jetBeat-1,0,52);
         p=b.roll(b.beatIndex(offset));
         f.closeLight(p+Y*.112f,Gold,(cfg.flash?1.84f:1.01f)*pulse*smooth(.208f,0,age-b.beatTime(offset)));
         for(int i=0;i<b.jetBeat&&i<53;i++)for(int j=0;j<4;j++){
            u32 seed=i*13+j+41;
            V dir=polar(tau*unit(seed));float a=age-b.beatTime(i);
            float height=max(.0f,.069f+a*(.42f+3.37f*unit(seed+7))-a*a*4.91f);
            V at=b.roll(b.beatIndex(i))-Y*.081f+dir*(min(a,.719f)*(.54f+1.84f*unit(seed+17)))+Y*height;
            V offset=cross(dir,Y)*.016f,across=dir*.029f+Y*min(.031f,height)*sinf(a*37+seed);
            f.actors.sheet(at-offset-across,at+offset-across,at+offset+across,at-offset+across,j==1?parcelArt::gilded:parcelArt::paperRed);
         }
      }else if((b.fountain()&&age<=items[b.id].seconds)||(b.panoramic()&&age<3.615f)){
         V tint=b.look.hue||b.art.style?lerp(b.art.primary,b.art.secondary,.32f+.23f*sinf(t*5)):Straw;
         f.closeLight(p+Y*.203f,tint,pulse*(b.id==E_cold?3.14f:2.31f));
         f.star(p+Y*.013f,.22f,tint,.484f*pulse,2);
      }
      if(!b.wand()&&age<.335f)f.closeLight(p+Y*.239f,Straw,(cfg.flash?4.97f:1.33f)*smooth(.335f,.0f,age));
   }
 }
 if(!close.active||cfg.view)return;
 if(drawGuide&&!close.nearest&&close.valid&&w.now>close.fallBack+.45&&player.pitch<-.32f){
    Parcel b;b.id=cfg.effect;
    float r=b.width()+.086f;
    V p=close.candidate+Y*.009f;
    Surface hint{{.997f,.681f,.271f},0,.074f,.406f,1.577f};
    for(int j=0;j<80;j++){
       float a=tau*j/80;
       if(j%20==0||j%20>12)continue;
       f.actors.sheet(p+polar(a)*r,p+polar(a+.068f)*r,p+polar(a+.068f)*(r+.015f),p+polar(a)*(r+.015f),hint);
    }
    f.actors.timber(p-X*.028f,p+X*.028f,.004f,.004f,hint);
    f.actors.timber(p-Z*.028f,p+Z*.028f,.004f,.004f,hint);
 }
 if(cfg.third||w.wandUntil>w.now)return;
 float retract=sat(float(close.fallBack-w.now)/.54f);
 auto* holder=close.find(close.held?close.held:retract>0?close.lastLit:0);
 if(holder){
    V target=holder->fuse(0)-Y*.023f;
    float q=close.held?close.progress:retract;
    float reach=close.held?smooth(.111f,.848f,q):smooth(.022f,1.f,q);
    firehand(f,cam,target,reach,q,t,holder->at.y);
 }
}


