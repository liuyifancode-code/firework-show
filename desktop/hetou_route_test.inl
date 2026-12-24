
// Walk for a full loop and cross four bridges using the production locomotion.
// Integrate the longer walk in isolation instead of re-rendering 14,000 frames.
void Audit::tourRoute(){
 using namespace hetou;
 auto& c=app.cfg;auto& p=app.player;auto& w=app.fireworks;auto& local=app.close;
 app.leaveNear();app.ui.open(Page::None);c={};c.scene=hetouScene;c.sync=false;c.visitors=false;
 app.steer=app.active=true;app.reset(false);app.animateAt=0;redraw();
 auto trial=[&](V start,float yaw,float distance,V goal,const string& name){
    Walker hero;hero.reset(c.scene);hero.feet=start;hero.yaw=yaw;
    bool ok=true;int count=int(lroundf(distance*60/4.85f));float high=0;
    for(int j=0;j<count+49;j++){
       V before=hero.feet;
       hero.move(c,1.f/60.f,j<count?1.f:0,0,true);
       ok&=walkable(hero.feet)&&fabsf(hero.feet.y-floorAt(hero.feet))<.003f&&fabsf(hero.feet.y-before.y)<.093f;
       ++probes;high=max(high,hero.feet.y);
    }
    report<<"Walk "<<name<<" destination "<<hero.feet.x<<", "<<hero.feet.y<<", "<<hero.feet.z<<" high "<<high<<"\n";
    checkThat(ok&&len(hero.feet-goal)<.172f&&hero.steps>0&&hero.landings==0,"Walk, no clipped steps: "+name);
 };
 for(float k:{-1.f,1.f}){
    trial({k*25.54f,paving,6},0,475,{k*25.54f,paving,481},k<0?"West market to lake":"East market to lake");
    trial({k*25.54f,paving,481},pi,475,{k*25.54f,paving,6},k<0?"West return":"East return");
    trial({0,paving,6},k*pi*.5f,25.54f,{k*25.54f,paving,6},"Entry to bank");
    for(float z:bridges)trial({-k*25.54f,paving,z},k*pi*.5f,51.08f,{k*25.54f,paving,z},"Bridge at "+std::to_string(int(z)));
 }
 trial({0,paving,-34},0,40,{0,paving,6},"South gate to overlook");
 for(float z:quays)trial({-25,paving,z},pi*.5f,8.5f,{-16.5f,paving,z},"Pier at "+std::to_string(int(z)));
 for(int i=0;i<4;i++){
    float z=bridges[i];Walker m;m.reset(c.scene);m.feet={0,deck(i,0),z};m.jump();
    for(int k=0;k<150;k++)m.move(c,.01666667f,1,0,true);
    checkThat(!m.airborne&&m.landings==1&&walkable(m.feet)&&m.feet.z>z+2&&m.feet.z<z+bridgeWidth(i)-.5f,
       "Jump cannot cross the parapet of bridge "+std::to_string(i+1));
 }
 for(int start=0;start<3;start++){
    float clearance=100,speed=0;int pass=0;
    Boat previous=tour(start,0,0);
    for(int i=1;i<5601;i++){
       float sec=i/30.f;
       auto b=tour(start,sec,sec);
       speed=max(speed,len(b.p-previous.p)*30);
       if(crossing(b.p.z,-4.1f)>=0){
          int k=crossing(b.p.z,-4.1f);
          float x=fabsf(b.p.x)+1.64f;
          float under=min(deck(k,x)-.637f,(k==2?5.82f:6.232f)*sqrtf(sat(1-x*x/(15.9f*15.9f))));
          clearance=min(clearance,under-(b.p.y+3.46f));pass|=1<<k;
       }
       probes++;previous=b;
    }
    report<<"Dock "<<start<<" min clearance "<<clearance<<" speed "<<speed<<" m/s\n";
    checkThat(clearance>.16f&&pass==15&&speed<6.8f,"Every boat route clears all four arches at cabin height");
 }
 auto wait=[&](int n){for(int j=0;j<n;j++)app.step(1.f/30,wallTime());};
 // These points include both banks, a free-standing bridge, south plaza, and the lake.
 struct Aim {V p;float yaw;const char* name;};
 for(const auto& v:std::array<Aim,6>{{
    {{0,paving,2.83f},0,"Entry"},
    {{-24,paving,76},.19f,"West"},
    {{0,deck(0,0),bridges[0]},0,"Red bridge"},
    {{24.46f,paving,202},-.39f,"East"},
    {{0,deck(2,0),bridges[2]},pi,"Third bridge"},
    {{-24,paving,474},.43f,"Lake"}
 }}){
    for(int style:{0,3}){
       app.leaveNear();app.stop(true);app.arrive(v.p,v.yaw,.132f);
       c.select(style?E_liuyang:E_chrys);c.style=style;press('N');wait(2);
       interact();wait(4);
       auto tag=string(v.name)+(style?" / Liuyang":" / Chrysanthemum");
       checkThat(local.boxes.size()==1&&local.nearest,"Place by left mouse at "+tag);
       if(!local.any())continue;
       auto& b=local.boxes[0];V tube=b.origin();
       float heading=app.cam.yaw,down=app.cam.pitch;double delta=0;
       primary(true);wait(34);primary(false);
       for(int k=0;k<86;k++){wait(1);delta=max(delta,double(fabsf(app.cam.pitch-down)+fabsf(app.cam.yaw-heading)));}
       float offset=0;int roots=0;
       for(auto& s:w.stars)if(!s.hot&&s.path==fx::Launch&&s.speed.y>5){
          roots++;offset=max(offset,len(s.p-tube));
       }
       checkThat(b.fired()&&roots>0&&offset<.002f&&delta<.00001&&!app.paused&&w.platforms.empty()&&!app.show.running,
                 "Tube flash and lift with zero camera override: "+tag);
       mousePitch(app,1.513f);wait(61);
       int bursts=0,visible=0;V focus{};
       for(auto& glow:w.glows)if(glow.p.y>tube.y+12){bursts++;focus+=glow.p;}
       if(bursts)focus=focus/float(bursts);
       for(auto& s:w.stars)if(!s.hot&&s.p.y>tube.y+12&&dot(app.cam.dir(),norm(s.p-app.cam.eye))>.878f)visible++;
       report<<tag<<" tube ("<<tube.x<<","<<tube.y<<","<<tube.z<<") lift offset "<<offset
          <<" high centre ("<<focus.x<<","<<focus.y<<","<<focus.z<<") horizontal "<<groundDistance(focus,tube)
          <<" height "<<focus.y-tube.y<<" visible "<<visible<<"\n";
       checkThat(visible>80&&bursts>0&&focus.y-tube.y>23&&groundDistance(focus,tube)<(style?13.f:.01f)&&
          app.cam.pitch>1.5f&&len(app.player.feet-v.p)<.01f,"High centre remains above the local launch: "+tag);
    }
 }
 // Sheltered walking surfaces must not turn a local firework into a
 // distant fallback. Verify the actual primary button and the hint together.
 for(auto v:std::array<V,4>{{{0,deck(3,0),bridges[3]-1.64f},{0,paving,gateZ-1.64f},
       {0,paving,-12.2f},{-17.31f,paving,quays[0]-1.64f}}}){
    app.leaveNear();app.stop(true);app.arrive(v,0,.103f);c.select(E_chrys);press('N');wait(2);
    auto shots=w.shots;interact();wait(3);
    checkThat(local.covered&&!local.valid&&!local.any()&&w.shots==shots&&w.future.empty()&&w.platforms.empty()&&
       !app.show.running&&!app.show.scheduled,"Roof prevents an aerial parcel without triggering a distant launch z="+std::to_string(v.z));
    if(v.z>400){
       redraw();capture(L"under-roof",true);c.select(E_fountain);wait(2);interact();wait(1);
       checkThat(local.any()&&!local.covered&&local.boxes.front().id==E_fountain,"A level covered deck still accepts a ground fountain");
    }
 }
 app.leaveNear();app.stop(true);
 checkThat(!openSky({.1f,paving,-21.f},.32f)&&!openSky({20.6f,paving,18},.34f)&&
    !openSky({33.6f,paving,330},.3f)&&!openSky({-28,paving,treeZ},.33f)&&
    openSky({0,paving,4.4f},.4f)&&openSky({24,paving,305},.4f),"Roofs, tower overhang, branches, open square and promenade");
 checkThat(walkable({-30.65f,paving,towerZ(17)})&&walkable({-30.65f,paving,towerZ(18)}),
    "Removed phantom tree pots at both empty bays of the wishing tree");
 app.leaveNear();app.stop(true);c.third=true;c.visitors=true;app.visit(2);
 redraw(false);auto count=app.frame.actors.indices.size();
 auto old=app.frame.feet;wait(27);auto moved=app.frame.feet;
 bool moving=false;
 for(int i=1;i<6;i++)if(old[i].w>0&&moved[i].w>0&&len(old[i].xyz()-moved[i].xyz())>.07f)moving=true;
 c.visitors=false;redraw(false);
 checkThat(moving&&app.frame.actors.indices.size()+1200<count&&app.frame.feet[1].w==0,"Walking visitors animate and can be hidden");
 c.visitors=true;app.stop(true);app.visit(2);c.select(E_liuyang);press('N');wait(4);interact();wait(1);
 bool present=local.boxes.size()==1;
 if(present){
    auto& b=local.boxes.front();auto tube=b.at;float gap=999;int nearby=0;
    for(int j=0;j<110;j++){
       if(j==3)primary(true);
       if(j==41)primary(false);
       wait(1);
       for(int a=1;a<6;a++)if(app.frame.feet[a].w>0){
          auto diff=app.frame.feet[a].xyz()-tube;diff.y=0;
          gap=min(gap,len(diff));nearby++;
       }
    }
    report<<"Nearest guests to tube "<<gap<<" inspected "<<nearby<<"\n";
    checkThat(b.lit()&&nearby>110&&gap>b.width()+.455f,"Visitors clear a new box while the player lights its fuse");
 }else checkThat(false,"Bridge parcel for crowd inspection");
 app.leaveNear();app.stop(true);
 c.visitors=true;app.visit(1);app.changeView(1);redraw(false);
 auto reference=app.g.pixels();c.reflect=false;redraw(false);
 double delta=difference(reference,app.g.pixels(),app.g.hdr.w,app.g.hdr.h,.58f,.95f);
 report<<"Reflective water delta "<<delta<<"\n";
 checkThat(delta>3,"Lantern and boat reflections reach the water");
 c.reflect=true;app.changeView(0);app.setTime(913);redraw(false);reference=app.g.pixels();c.shadow=false;redraw(false);
 delta=difference(reference,app.g.pixels(),app.g.hdr.w,app.g.hdr.h,.48f,.99f);
 report<<"Daytime shadow delta "<<delta<<"\n";
 checkThat(delta>.18,"Directional shadow affects walking surfaces and buildings");
 c.shadow=true;app.setTime(1260);app.visit(1);app.stop(true);
 for(int view:{0,1,2}){
    app.changeView(view);redraw(false);app.g.waitGPU();
    auto before=seconds();constexpr int frames=59;
    for(int j=0;j<frames;j++){wait(1);app.draw(false,false);}
    app.g.waitGPU();report<<"Render view "<<view<<" at "<<c.res<<" fps "<<frames/(seconds()-before)<<"\n";
 }
 checkThat(SUCCEEDED(app.g.device->GetDeviceRemovedReason()),"Complete walking and rendering tests without a device fault");
}

// This take starts on the red bridge, uses N and the two distinct mouse
// gestures, then follows the actual launch with mouse deltas. No cuts, camera
// keys, position overrides, or remote launches occur during the take.
void Audit::bridgeTake(bool large){
 auto& c=app.cfg;auto& w=app.fireworks;auto& g=app.g;auto& film=app.film;auto& p=app.player;
 app.leaveNear();app.ui.open(Page::None);c={};c.scene=hetouScene;c.sync=false;c.quality=2;
 c.res=large?3840:2560;c.filmSound=true;c.filmHUD=!large;c.autoQuality=false;
 c.select(large?E_liuyang:E_chrys);c.style=large?3:0;c.third=false;c.wind=.6f;
 app.active=app.steer=true;app.ui.hidden=false;app.animateAt=7.1;w.rng.seed=2027;
 app.reset(false);app.visit(2);redraw();g.waitGPU();
 auto key=[&](UINT vk,bool down){SendMessageW(app.hwnd,down?WM_KEYDOWN:WM_KEYUP,vk,0);};
 auto start=p.feet;
 press(VK_F9);
 int n=large?863:399,frames=0;
 bool okay=true;float initial=p.pitch;
 V tube{};float error=0,delta=0;int count=0,visible=0,events=0;
 double centre=0;
 for(int i=0;i<n;i++){
    if(!film.alive||film.stopping||!film.waitForSpace(g.moviePending)){okay=false;break;}
    if(i>=32&&i<=55)mousePitch(app,lerp(initial,-.718f,smooth(32,55,float(i))));
    if(i==56)press('N');
    if(i==71)interact();
    if(i==96)primary(true);
    if(i==131)primary(false);
    if(i==145)key('S',true);
    if(i==170)key('S',false);
    float low=-.371f;
    if(i>=145&&i<178)mousePitch(app,lerp(-.718f,low,smooth(145,175,float(i))));
    if(i>=206&&i<=241)mousePitch(app,lerp(low,1.489f,smooth(206,241,float(i))));
    if(i>241)mousePitch(app,1.489f+.059f*sinf((i-241)*.021f));
    float aim=p.pitch;
    app.frameTick(1./30,wallTime());frames++;
    delta=max(delta,fabsf(p.pitch-aim));
    okay&=app.locking&&!app.paused&&!app.show.running&&!app.show.scheduled&&!app.aboard&&
       w.platforms.empty()&&app.cam.eye.finite()&&c.scene==hetouScene&&fabsf(p.yaw)<.001f;
    auto& placed=app.close.boxes;
    if(i==81){
       if(placed.size()!=1){checkThat(false,"Live take places one parcel");break;}
       tube=placed[0].origin();
       checkThat(placed[0].id==c.effect&&groundDistance(tube,start)<1.8f&&tube.y>8,"A real box on the red bridge crest");
    }
    if(i==144)checkThat(!placed.empty()&&placed[0].lit()&&!placed[0].fired()&&w.stars.empty(),"The lighted fuse has not launched early");
    if(i==210){
       for(auto& star:w.stars)if(!star.hot&&star.path==fx::Launch&&star.speed.y>5){
          count++;error=max(error,len(star.p-tube));
       }
       checkThat(!placed.empty()&&placed[0].fired()&&count>0&&error<.002f&&len(placed[0].origin()-tube)<.001f,
                 "The first shells rise from the physical box, including its bridge elevation");
    }
    if(i>=241&&i%4==0){
       int stars=0;
       for(const auto& s:w.stars)if(!s.hot&&s.p.y-tube.y>12){
          V q=s.position(float(min(w.now-s.born,double(s.life))),w.wind);
          if(dot(norm(q-app.cam.eye),app.cam.dir())>.864f)stars++;
       }
       visible=max(visible,stars);
    }
    if(i==274){
       V sum={};
       for(auto& glow:w.glows)if(glow.p.y>tube.y+12){events++;sum+=glow.p;}
       if(events)sum=sum/float(events);
       centre=groundDistance(tube,sum);
       report<<"Tube "<<tube.x<<","<<tube.y<<","<<tube.z<<" high centre "<<sum.x<<","<<sum.y<<","<<sum.z
           <<" difference "<<centre<<" height "<<sum.y-tube.y<<" roots "<<count<<" lift error "<<error<<"\n";
       checkThat(events&&sum.y-tube.y>22&&centre<(large?13:.01),"Burst centre is over the same bridge");
    }
    if(i==21||i==87||i==120||i==143||i==203||i==207||i==219||i==225||i==233||i==250||i==274||i==294||i==319||i==336||
       large&&(i==398||i==482||i==656||i==790))capture(L"bridge-"+to_wstring(i));
 }
 press(VK_F9);app.finishMovie(true);g.waitGPU();
 report<<"MP4 "<<utf8(app.savedMovie.wstring())<<" count "<<film.queued<<" dropped "<<film.dropped<<" visible "<<visible<<" camera delta "<<delta<<"\n";
 checkThat(okay&&frames==n&&visible>100&&delta<.00001&&len(start-p.feet)>1&&len(start-p.feet)<2.34f,
       "Uncut take, mouse-only tilt and a short step back, no other launch");
 checkThat(!film.failed&&!film.dropped&&film.queued==n&&film.width==c.res&&film.height==c.res*9/16&&
       fs::exists(app.savedMovie)&&!g.moviePending,"Full recording at requested resolution with game audio");
}
