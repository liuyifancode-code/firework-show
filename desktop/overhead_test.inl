// End-to-end probes for a hand-lit box. All camera rotations in these
// captures use the normal relative mouse input, with no look-at controller.
namespace {
void mousePitch(Game& game,float angle){
 float perCount=.00264f*game.cfg.sensitivity/max(.66f,game.cam.zoom);
 int delta=int(std::lround((game.player.pitch-angle)/perCount));
 game.rawMotion(MOUSE_MOVE_RELATIVE,0,game.cfg.invert?-delta:delta);
}
float groundDistance(V a,V b){
 auto d=a-b;return sqrtf(d.x*d.x+d.z*d.z);
}
}
void Audit::overhead(){
 auto& c=app.cfg;auto& g=app.g;auto& w=app.fireworks;auto& local=app.close;
 auto& person=app.player;
 auto tick=[&](int n){for(int i=0;i<n;i++)app.step(1.f/30.f,wallTime());};
 auto snap=[&](wstring id,bool hud=false){app.draw(hud,false);capture(id,hud);};
 auto key=[&](UINT id,bool held){SendMessageW(app.hwnd,held?WM_KEYDOWN:WM_KEYUP,id,0);};
 auto change=[&](int id){key(VK_CONTROL,true);press('1'+id);key(VK_CONTROL,false);tick(2);};
 c={};c.quality=2;c.sync=false;c.autoQuality=false;c.visitors=false;
 app.ui.hidden=false;app.active=app.steer=true;app.ui.open(Page::None);
 w.rng.seed=2027;app.reset(true);tick(2);
 checkThat(app.show.opening&&w.stars.size()>0,"Opening show is present before the player takes control");
 press('N');tick(2);
 checkThat(local.active&&app.show.running&&app.show.opening&&!w.stars.empty(),
     "Hand lighting keeps the independent opening programme alive");
 for(int scene=0;scene<placeCount;scene++){
    change(scene);
    auto name=utf8(places[scene]);auto tag=to_wstring(scene+1);
    checkThat(c.scene==scene&&local.active&&!c.view&&!c.third&&app.locking,
        "Switch while placing keeps the near controller independent: "+name);
    for(int pass=0;pass<2;pass++){
       press(VK_DELETE);tick(2);
       int effect=pass?E_liuyang:E_chrys;
       c.select(effect);c.style=pass?3:0;
       c.invert=pass&&scene==2;
       if(pass)mousePitch(app,-.718f);
       app.rawMotion(MOUSE_MOVE_RELATIVE,pass?-53:32,0);tick(2);
       auto text=name+" / "+utf8(items[effect].name);
       auto keyframe=tag+(pass?L"-silver-":L"-chrys-");
       auto feet=person.feet;
       float tilt=app.cam.pitch,heading=app.cam.yaw;
       auto preIgnition=w.shots;
       interact();tick(5);
       checkThat(local.boxes.size()==1&&local.nearest&&local.boxes.front().id==effect,
           "Left click placed the selected item within arm's reach: "+text);
       if(local.boxes.empty())return;
       auto& box=local.boxes.front();
       V p=box.origin();
       double maxTurn=0;
       auto still=[&](int n){for(int m=0;m<n;m++){
          tick(1);
          maxTurn=max(maxTurn,double(fabsf(tilt-app.cam.pitch)+fabsf(heading-app.cam.yaw)));
       }};
       primary(true);still(26);
       if(pass)snap(keyframe+L"lighter",true);
       still(7);primary(false);still(23);
       if(pass)snap(keyframe+L"fuse",true);
       checkThat(box.lit()&&!box.fired()&&!app.paused&&w.shots==preIgnition&&w.stars.empty()&&w.future.empty(),
            "Fuse is visible and no shell is sent to the water: "+text);
       auto before=w.shots;still(61);
       int roots=0;float error=0;
       for(const auto& s:w.stars)if(!s.hot&&(s.path==fx::Launch||s.path==fx::Spiral)&&s.speed.y>5){
          ++roots;error=max(error,len(s.p-p));
       }
       if(pass)snap(keyframe+L"launch",true);
       checkThat(box.fired()&&w.shots==before+1&&roots>0&&error<.002f&&
           len(p-box.origin())<.0001f&&w.platforms.empty()&&!app.frame.nearby.empty()&&
           !app.show.running&&!app.paused&&app.locking,
           "Muzzle light, uninterrupted controls and actual flight at the same position: "+text);
       checkThat(maxTurn<.00001&&tilt<-.7f&&len(person.feet-feet)<.001f,
           "No rotation from bending down, releasing, fuse, lift or blast: "+text);
       int flight=0;
       for(int j=0;j<26;j++){
          mousePitch(app,lerp(tilt,1.515f,smooth(0,25,float(j))));
          tick(1);
          for(auto& s:w.stars){
             auto now=s.position(float(w.now-s.born),w.wind);
             if(s.path==fx::Launch&&now.y-p.y>6&&dot(norm(now-app.cam.eye),app.cam.dir())>.94f)flight++;
          }
          if(pass&&j==15)snap(keyframe+L"trail");
       }
       checkThat(flight>0&&app.cam.pitch>1.51f&&app.cam.pitch<1.52f&&fabsf(app.cam.yaw-heading)<1.e-5f,
                 "Physical mouse follows a rising trail and reaches the zenith: "+text);
       tick(pass?39:37);
       int sky=0;float highest=0;
       for(const auto& s:w.stars)if(!s.hot&&s.p.y>p.y+12){
          V pt=s.position(float(min(double(s.life),w.now-s.born)),w.wind);
          if(dot(norm(pt-app.cam.eye),app.cam.dir())>.87f)sky++;
          highest=max(highest,s.p.y-p.y);++probes;
       }
       int hits=0;V center{};
       for(auto& light:w.glows)if(light.p.y>p.y+12){
          center+=light.p;hits++;
       }
       if(hits)center=center/float(hits);
       report<<text<<"  tube "<<p.x<<","<<p.y<<","<<p.z<<"  lift count "<<roots<<"  launch error "<<error
             <<"  camera delta "<<maxTurn<<"  pitch "<<app.cam.pitch<<"  overhead stars "<<sky
             <<"  highest birth "<<highest<<"  horizontal centroid offset "<<groundDistance(center,p)
             <<"\n";
       checkThat(sky>70&&hits>0&&highest>23&&groundDistance(center,p)<(pass?13.f:.01f)
          &&!app.paused&&len(person.feet-feet)<.001f&&g.scene.id==scene,
          "Look up from beside the box and see the aerial canopy: "+text);
       snap(keyframe+L"sky");
       auto hold=app.cam.dir();
       // Step back only after capturing the centred canopy.
       if(pass){key('S',true);key(VK_SHIFT,true);}
       app.rawMotion(MOUSE_MOVE_RELATIVE,133,app.cfg.invert?-218:218);
       auto turned=app.cam.dir();tick(23);
       if(pass){key('S',false);key(VK_SHIFT,false);}
       checkThat(len(hold-turned)>.44f&&len(turned-app.cam.dir())<.0001f,
                  "No pull back after manual turn, including inverted vertical input: "+text);
       c.invert=false;
       if(pass){
          mousePitch(app,pi/2);tick(1);
          checkThat(app.cam.pitch>1.565f&&app.cam.dir().finite()&&app.cam.up().finite(),"Stable straight-up camera: "+name);
       }
    }
 }
 // With no mouse input the observer can stay looking at the tube through
 // the entire break and aftermath. Check the real burn, not only its timer.
 press(VK_DELETE);c.select(E_rocket);c.style=0;mousePitch(app,-.742f);tick(2);
 interact();primary(true);tick(34);primary(false);
 float pitch=app.cam.pitch,yaw=app.cam.yaw;auto bursts=w.bursts;float offset=0;
 for(int i=0;i<204;i++){
    tick(1);offset=max(offset,fabsf(app.cam.pitch-pitch)+fabsf(app.cam.yaw-yaw));
    if(i==83)snap(L"stayed-at-feet",true);
 }
 checkThat(offset<.00001f&&pitch<-.71f&&w.bursts>bursts&&!app.paused,
    "An entire fuse, launch and burst with no mouse motion cannot lift the player's gaze");
 press(VK_DELETE);
 // Two ignitions with different headings. Mix them, then walk away and
 // verify that each late volley remains on the correct original box.
 c.select(E_candle);c.style=3;
 interact();primary(true);tick(33);primary(false);
 app.rawMotion(MOUSE_MOVE_RELATIVE,506,0);tick(2);
 interact();primary(true);tick(33);primary(false);
 bool two=local.boxes.size()==2&&local.boxes[0].lit()&&local.boxes[1].lit();
 checkThat(two,"Two independent placed boxes can be lit in succession");
 if(two){
    auto p=local.boxes[0].origin(),q=local.boxes[1].origin();
    mousePitch(app,1.4f);app.rawMotion(MOUSE_MOVE_RELATIVE,631,0);
    key('W',true);key(VK_SHIFT,true);tick(32);key('W',false);key(VK_SHIFT,false);
    // A zero-delay event can be queued on the boundary of the previous tick.
    // Identify each launch once, and check the whole nine-beat schedule per tube.
    int counts[2]{},wrong=0;
    bool beats[2][9]{};
    std::map<u32,bool> seen;
    double previous=w.now;
    for(int i=0;i<289;i++){
       tick(1);
       for(const auto& s:w.stars){
          if(s.path!=fx::Launch||!seen.emplace(s.seed,true).second)continue;
          int tube=len(s.p-p)<.002f?0:len(s.p-q)<.002f?1:-1;
          if(tube<0){wrong++;continue;}
          double delta=s.born-local.boxes[tube].started;
          int beat=int(std::lround(delta/.734));
          report<<"Tube "<<tube+1<<" launch "<<beat+1<<" delay "<<delta
                <<" birth minus previous tick "<<s.born-previous<<" position "<<s.p.x<<","<<s.p.y<<","<<s.p.z<<"\n";
          if(beat<0||beat>=9||fabs(delta-.734*beat)>.001||beats[tube][beat]){wrong++;continue;}
          beats[tube][beat]=true;counts[tube]++;
       }
       previous=w.now;
    }
    report<<"Two boxes "<<counts[0]<<" + "<<counts[1]<<" foreign or out of sequence "<<wrong<<"\n";
    checkThat(counts[0]==9&&counts[1]==9&&wrong==0,"All 18 delayed launches stay with their own tube after moving and turning");
 }
 press(VK_DELETE);app.leaveNear();c={};app.reset(false);
}

// Exercise each full set of delayed cues, not just the initial flash.
// No renderer state or camera is needed to measure a particle's birth position.
void Audit::overheadOrigins(){
 auto& w=app.fireworks;
 app.leaveNear();app.close.clear();app.cfg={};
 w.silent=true;w.density=1;w.rng.seed=2027;
 int styles=0,lifts=0;float peakError=0;
 for(int scene=0;scene<placeCount;scene++){
   app.cfg.scene=scene;app.reset(false);
   V surface=app.player.feet+Z*1.64f;
   if(scene==parkScene)surface={gardens::bridge,0,gardens::bridgeZ(gardens::bridgeBays/2)};
   surface.y=Walker::floor(scene,surface);
   auto name=utf8(places[scene]);
   report<<"Scene "<<name<<" ground "<<surface.x<<","<<surface.y<<","<<surface.z<<"\n";
   checkThat(len(surface-Walker::allowed(scene,surface,surface))<.001f&&app.g.scene.id==scene,
      "Reference box is on the rendered scene's walkable surface: "+name);
   for(int id=0;id<FX_COUNT;id++){
    Parcel box;box.id=id;
    if(!box.aerial())continue;
    for(int version=0;version<4;version++){
       ++styles;w.clear();app.mix.reset();
       box={};box.id=id;box.at=surface;
       box.born=w.now-4;box.ignited=w.now-3;box.look={version,0,0};
       box.yaw=version*1.31f+.673f+scene*.317f;
       box.scale=version==1?.59f:version==3?1.292f:1.f;
       app.fireAt(box);
       V tube=box.origin();
       int n=0;float err=0,farBase=0,high=0,furthest=0;
       double last=box.started-1;
       bool finite=true;
       auto sample=[&]{
          for(const auto& s:w.stars)if(s.born>last&&!s.hot&&!s.handheld){
             probes++;
             finite&=s.p.finite()&&s.speed.finite();
             high=max(high,s.p.y-tube.y);
             furthest=max(furthest,groundDistance(s.p,tube));
             bool lift=s.path==fx::Launch||s.path==fx::Step||s.path==fx::Spiral;
             if(s.p.y<tube.y+.075f&&(lift||s.speed.y>5)){
                err=max(err,len(s.p-tube));n++;
                auto tip=s.position(s.life,w.wind);
                finite&=tip.finite();high=max(high,tip.y-tube.y);
             }
          }
          for(auto& light:w.glows)if(light.born>last&&fabsf(light.p.y-tube.y)<.25f)
             farBase=max(farBase,groundDistance(light.p,tube));
          last=w.now;
       };
       w.step(0);sample();
       int watch=0;
       while(!w.future.empty()&&watch++<380){w.step(.093);sample();}
       peakError=max(peakError,err);lifts+=n;
       bool passed=finite&&n>0&&err<.002f&&farBase<.02f&&high>10&&furthest<56&&
          w.future.empty()&&w.platforms.empty()&&w.lastStyle[box.id]==version;
       report<<utf8(items[id].name)<<" variant "<<version<<" lifts "<<n<<" muzzle deviation "<<err
          <<" ground flare offset "<<farBase<<" peak "<<high<<" furthest "<<furthest<<"\n";
       checkThat(passed,"Delayed launches come from the original box: "+name+" / "+utf8(items[id].name)+" / "+std::to_string(version));
    }
   }
 }
 report<<"Aerial styles "<<styles<<" roots "<<lifts<<" maximum start error "<<peakError<<"\n";
 checkThat(styles==placeCount*54*4&&lifts>=styles&&peakError<.002f,"Every aerial style measured, including delayed volleys");
 w.silent=false;app.reset(false);
}

// Time-controlled F9 recording. User actions go through the same input events
// as regular play. All movement and ignition use the same keyboard and mouse inputs.
void Audit::overheadReel(bool fourK){
 auto& c=app.cfg;auto& local=app.close;auto& w=app.fireworks;
 auto& g=app.g;auto& film=app.film;auto& p=app.player;
 struct Clip{int scene,id,style,hue,accent,frames;};
 static constexpr Clip reel[]={
   {0,E_chrys,0,0,0,325},{1,E_heart,3,3,7,335},{2,E_rocket,2,4,1,342},
   {3,E_cake,1,0,0,447},{4,E_liuyang,3,0,0,820},{5,E_giant,2,0,0,457},
   {hetouScene,E_chrys,1,2,4,359}
 };
 auto key=[&](UINT code,bool down){SendMessageW(app.hwnd,down?WM_KEYDOWN:WM_KEYUP,code,0);};
 c={};c.scene=fourK?4:0;c.quality=2;c.autoQuality=false;c.sync=false;c.third=false;
 c.filmHUD=!fourK;c.filmSound=true;c.res=fourK?3840:2560;
 app.ui.open(Page::None);app.ui.hidden=false;app.active=app.steer=true;
 app.reset(false);app.animateAt=0;app.density=1;redraw();g.waitGPU();
 int frames=0,played=0;
 bool okay=true;
 press(VK_F9);
 for(auto clip:reel){
    if(fourK&&clip.id!=E_liuyang)continue;
    if(played++){
       key(VK_CONTROL,true);press('1'+clip.scene);key(VK_CONTROL,false);
       press(VK_HOME);
    }
    c.select(clip.id);c.style=clip.style;c.hue=clip.hue;c.accent=clip.accent;
    const auto stage=to_wstring(clip.scene+1);
    float initial=p.pitch,low=-.718f;
    bool retreat=clip.scene!=0;
    bool stationed=false,lit=false,launched=false,sky=false;
    float maxPitch=0;
    int sparks=0;
    V tube{};
    for(int i=0;i<clip.frames;i++){
       if(!film.alive||film.stopping||!film.waitForSpace(g.moviePending)){okay=false;break;}
       // Look down, choose N, place, release, hold for the full lighting gesture.
       if(i>=21&&i<=41)mousePitch(app,lerp(initial,low,smooth(21,41,float(i))));
       if(i==42)press('N');
       if(i==49)interact();
       if(i==68)primary(true);
       if(i==105)primary(false);
       if(retreat){
          if(i==120){key('S',true);if(!fourK)key(VK_SHIFT,true);}
          if(i==157){key('S',false);key(VK_SHIFT,false);}
          if(i>=120&&i<=174){
             float dist=groundDistance(p.feet,tube);
             low=atan2f(tube.y+.196f-p.feet.y-1.65f,max(.2f,dist));
             mousePitch(app,lerp(-.718f,low,smooth(120,138,float(i))));
          }
       }
       // The lift begins at frame 180. Keep the muzzle in view for the flash,
       // then make one uninterrupted mouse sweep from the column to the stars.
       float target=fourK?1.448f:retreat?1.364f:1.515f;
       if(i>=182&&i<=212)mousePitch(app,lerp(low,target,smooth(182,212,float(i))));
       if(i>=252){
          float q=float(i-252)/(clip.frames-252);
          float tilt=clip.id==E_liuyang?.147f:clip.id==E_cake?.093f:.032f;
          mousePitch(app,target+tilt*sinf(q*tau)*sinf(q*pi));
       }
       app.frameTick(1./30.,wallTime());++frames;
       auto box=local.boxes.empty()?nullptr:&local.boxes[0];
       if(i==61&&box){
          tube=box->origin();
          stationed=local.active&&!c.view&&!c.third&&box->id==clip.id&&
               groundDistance(tube,p.feet)<1.8f&&c.scene==clip.scene;
       }
       if(i==113)lit=box&&box->lit()&&!box->fired()&&fabsf(p.pitch+.718f)<.002f;
       if(i==186&&box){
          launched=box->fired()&&len(tube-box->origin())<.001f;
          report<<"Scene "<<utf8(places[c.scene])<<" "<<utf8(items[clip.id].name)
                <<" t "<<app.movieTime<<" horizontal distance "
                <<groundDistance(p.feet,tube)<<" origin "<<tube.x<<","<<tube.y<<","<<tube.z<<"\n";
          report.flush();
       }
       if(i>=212&&i%4==0){
          int visible=0;
          for(const auto& s:w.stars){
             if(s.hot||s.p.y-tube.y<12.f)continue;
             V pos=s.position(float(min(w.now-s.born,double(s.life))),w.wind);
             if(dot(norm(pos-app.cam.eye),app.cam.dir())>.838f)visible++;
          }
          sparks=max(sparks,visible);maxPitch=max(maxPitch,app.cam.pitch);
          sky|=visible>48;
       }
       if(i==16||i==62||i==94||i==115||i==183||i==198||i==246||i==269||
         (clip.id==E_liuyang&&(i==312||i==370||i==459||i==507||i==631||i==691||i==727)))
          capture(stage+L"-"+to_wstring(i),!fourK);
       okay&=!app.paused&&app.cam.dir().finite()&&app.cam.eye.finite()&&
          !app.show.running&&!app.show.scheduled&&app.locking&&!c.view;
    }
    report<<"Peak visible stars "<<sparks<<" pitch "<<maxPitch<<" ground "<<stationed<<" lit "
       <<lit<<" launched "<<launched<<" sky "<<sky<<"\n";
    checkThat(stationed&&lit&&launched&&sky&&maxPitch>1.33f&&!app.paused,
       "Place, light, view the tube and manually look overhead: "+utf8(places[clip.scene]));
    if(!film.alive||film.stopping)break;
 }
 press(VK_F9);app.finishMovie(true);g.waitGPU();
 int expected=0;for(auto& clip:reel)if(!fourK||clip.id==E_liuyang)expected+=clip.frames;
 report<<"MP4 "<<utf8(app.savedMovie.wstring())<<"  frames "<<film.queued<<" dropped "<<film.dropped
       <<" duration "<<app.savedSeconds<<"s expected "<<expected<<"\n";
 checkThat(okay&&frames==expected&&!app.paused&&played==(fourK?1:placeCount),
     "Continuous manual control near a live box, no distant show, no interrupted take");
 checkThat(!film.failed&&film.queued==expected&&!film.dropped&&film.width==c.res&&film.height==c.res*9/16
    &&fs::exists(app.savedMovie)&&!g.moviePending,"Full F9 recording with every frame and game sound");
}


