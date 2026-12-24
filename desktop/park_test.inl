// A camera survey and play-through, using the production executable and the actual GPU.
void Audit::park(bool movie){
 auto& c=app.cfg;auto& hero=app.player;auto& g=app.g;
 c={};c.quality=2;c.autoQuality=false;c.sync=false;
 app.animateAt=0;
 if(movie){
    auto& film=app.film;
    app.active=true;app.steer=true;
    app.changeScene(parkScene);app.changeView(1);
    press('G');redraw();click(Act::Program,parkShow);capture(L"programme",true);
    checkThat(c.program==parkShow,"Choose the castle programme from G");
    press(VK_F8);redraw();click(Act::Resolution,3840);click(Act::FilmExact,1);
    click(Act::FilmDelay,0);click(Act::FilmLength,0);
    capture(L"studio",true);
    checkThat(!c.filmHUD&&c.filmSound&&c.filmExact&&c.res==3840&&c.view==1,"F8 pure 4K export with sound from water level");
    click(Act::FilmShow);
    bool aligned=true;
    double start=seconds();int next=0;
    constexpr int keep[]={1,86,143,195,249,339,408,512,587,693,756,821,906};
    while((app.capturing()||app.feedback)&&seconds()-start<900){
       if(film.stopping){app.finishMovie(true);break;}
       auto stamp=app.frameNumber;
       app.guardedFrame([&]{app.frameTick(.017,wallTime());});
       if(stamp==app.frameNumber)continue;
       if(app.exporting()&&app.movieTime<29.99)
          aligned&=fabs(app.movieTime-app.frame.parkBeat)<.0001;
       if(app.exporting()&&next<int(std::size(keep))&&app.acceptedFrames()==keep[next]){
          capture(L"castle-"+to_wstring(keep[next]));
          report<<"Frame "<<keep[next]<<" time "<<app.movieTime<<"s, show beat "<<app.frame.parkBeat<<" s\n";
          report.flush();++next;
       }
    }
    app.finishMovie(true);g.waitGPU();
    report<<"MP4 "<<utf8(app.savedMovie.wstring())<<"  duration "<<app.savedSeconds<<"s, queued "<<film.queued
          <<" dropped "<<film.dropped<<" render "<<seconds()-start<<"s, error "<<film.error<<"\n";
    checkThat(aligned,"Each programme tick matches its encoded time from frame one");
    checkThat(!film.failed&&film.width==3840&&film.height==2160&&film.queued==958&&film.dropped==0&&next==int(std::size(keep))
       &&!app.show.running&&!app.capturing()&&!app.feedback&&!g.moviePending&&!app.recoveries&&fs::exists(app.savedMovie)
       &&fs::file_size(app.savedMovie)>5000000,"F8 exported 30 second castle show plus 58 frames of afterglow without lost frames");
    return;
 }
 SendMessageW(app.hwnd,WM_KEYDOWN,VK_CONTROL,0);press('6');SendMessageW(app.hwnd,WM_KEYUP,VK_CONTROL,0);
 redraw();capture(L"arrival");capture(L"hud",true);
 checkThat(c.scene==parkScene&&g.scene.id==parkScene&&app.show.opening,"Ctrl+6 starts the independent garden opening");
 checkThat(g.gardenArt&&g.gardenShade.srv&&g.gardenMinute==1260&&g.indexCount>200000,"Garden mesh, atlas and sun frustum");
 report<<"Park triangles "<<g.indexCount/3<<", drawn "<<g.staticDrawn/3<<" light coronas "<<g.scene.points.size()<<" sprites "<<app.frame.sparks.size()<<"\n";report.flush();
 press('T');redraw();capture(L"destinations",true);press(VK_ESCAPE);
 app.ui.open(Page::None);c.visitors=false;c.third=false;
 app.animateAt=5.36;app.changeView(1);redraw(false);capture(L"lake");
 app.changeView(2);redraw(false);capture(L"overhead");
 app.changeView(3);app.angleTime=9.1;redraw(false);capture(L"orbit");
 app.changeView(0);
 app.reset(false);
 auto photo=[&](const wchar_t* name,float x,float z,float yaw,float pitch,int minute,float zoom=1){
    app.setTime(minute);
    hero.feet={x,1.45f,z};hero.feet.y=gardens::floorAt(hero.feet);
    hero.yaw=yaw;hero.pitch=pitch;hero.zoom=zoom;
    redraw(false);capture(name);
 };
 photo(L"promenade",0,1,0,.106f,1260);
 photo(L"castle",0,9.29f,0,.213f,1260,1.68f);
 photo(L"afternoon",0,9.29f,0,.204f,821,1.71f);
 photo(L"blueHour",.013f,5.86f,0,.19f,1101,1.247f);
 photo(L"arcade",0,1,pi,.162f,1260);
 photo(L"reverseDay",0,1,pi,.122f,837);
 photo(L"bridge",26.25f,37.16f,-.304f,.252f,1260);
 photo(L"gate",0,96.14f,0,.366f,872);
 photo(L"door",0,108.54f,0,.332f,1260);
 photo(L"court",0,106.24f,pi,.043f,1260);
 photo(L"garden",6.12f,1.52f,1.982f,.159f,887);
 photo(L"bank",0,3.57f,1.157f,.078f,1260);
 checkThat(g.hdr.w==2560&&g.hdr.h==1440,"Native 2560x1440 garden survey");


 // Verify in the user's UI and settings file. Test mode redirects writes to the audit folder.
 app.active=true;app.steer=true;app.ui.open(Page::None);
 app.reset(false);press('T');redraw();
 click(Act::Scene,4);checkThat(!g.gardenShade.srv&&!g.gardenArt&&g.scene.id==4,"Returning to Liuyang releases park-only texture and depth atlas");
 click(Act::Scene,parkScene);click(Act::Hour,1260);click(Act::Close);
 press('G');redraw();click(Act::Program,parkShow);capture(L"score",true);
 checkThat(c.program==parkShow&&app.ui.page==Page::Show&&c.scene==parkScene,"Choose park thumbnail and castle programme");
 app.save();c={};app.load();
 checkThat(c.scene==parkScene&&c.program==parkShow&&c.minute==1260,"Relaunch preferences retain Shanghai park and score");
 c.quality=1;c.third=true;c.visitors=false;
 app.ui.open(Page::None);app.reset(false);redraw();
 press('G');redraw();click(Act::Delay,1);click(Act::Begin);
 double due=app.show.due;
 checkThat(app.show.scheduled&&app.show.score.program==parkShow&&due>0,"Three second delayed start");
 app.step(.01f,due-.001);bool ready=app.show.scheduled&&!app.show.running;
 app.step(.01f,due+.001);auto begin=app.fireworks.now;
 checkThat(ready&&app.show.running&&fabs(app.show.deadline-begin-29.99)<.001&&app.frame.parkBeat>=0,"Scheduled score uses the independent park clock");
 app.changeView(1);
 for(int i=0;i<180;i++)app.step(1/60.f,wallTime());
 app.draw(false,false);capture(L"show");
 checkThat(app.frame.sparks.size()>16000&&app.frame.parkBeat>2.99&&app.frame.parkBeat<3.02,"Show fireworks synchronized with animated fountains");
 press('P');auto time=app.frame.parkBeat;app.step(.1f,wallTime());
 checkThat(app.paused&&time==app.frame.parkBeat,"Pause freezes castle projection and choreography");press('P');
 app.stop(true);
 c.delay=0;c.minute=837;c.visitors=true;app.animateAt=2.36;app.reset(false);
 app.changeView(1);redraw(false);auto lit=g.pixels();
 c.reflect=false;redraw(false);auto flat=g.pixels();c.reflect=true;
 double water=difference(lit,flat,g.hdr.w,g.hdr.h,.741f,.948f,.279f,.721f);
 checkThat(water>2.4,"Water reflection visibly changes lake pixels");
 c.shadow=false;redraw(false);auto noShadow=g.pixels();c.shadow=true;
 double shadow=difference(lit,noShadow,g.hdr.w,g.hdr.h,.281f,.663f,.318f,.682f);
 report<<"Lake RGB delta "<<water<<", castle shadows "<<shadow<<"\n";
 checkThat(shadow>.26,"Distant towers receive cached directional shadows");
 c.minute=1260;redraw(false);auto night=g.pixels();
 checkThat(g.gardenMinute==1260&&difference(lit,night,g.hdr.w,g.hdr.h)>9,"Clock relights full scene including sky and architecture");
 c.ambient=false;redraw(false);auto still=g.pixels();c.ambient=true;
 checkThat(difference(night,still,g.hdr.w,g.hdr.h,.477f,.781f,.226f,.768f)>1,"Fountain spray and projections respond to ambient switch");
 app.reset(false);app.active=true;app.steer=true;app.ui.open(Page::None);redraw();
 movement('W',2.51f,true);
 checkThat(hero.feet.z>9.47f&&hero.feet.z<=9.512f&&fabsf(hero.feet.y-.52f)<.002f,"W descends six steps and stops at the waterline");
 press('N');app.step(.033f,wallTime());
 checkThat(!app.close.valid&&app.close.active,"Pointing into the lake rejects near ignition");
 press('N');app.reset(false);
 auto go=[&](V p){hero.feet=p;hero.feet.y=gardens::floorAt(p);hero.velocity={};hero.yaw=0;hero.pitch=.064f;};
 auto coast=[&]{for(int i=0;i<32;i++)app.step(1/60.f,wallTime());};
 for(float side:{-1.f,1.f}){
    go({side*gardens::bridge,0,6});
    movement('W',7.8f,true);coast();
    bool top=fabsf(hero.feet.z-44)<.34f&&fabsf(hero.feet.y-4.7f)<.009f;
    checkThat(top&&hero.camera.eye.finite(),"Reach bridge crest by foot "+std::to_string(int(side)));
    movement(side>0?'A':'D',1.11f,true);coast();
    checkThat(fabsf(fabsf(hero.feet.x)-23.29f)<.013f,"Bridge parapet blocks falling into lake");
    movement('W',8.9f,true);coast();
    checkThat(hero.feet.z>86&&hero.feet.z<88.3f&&hero.feet.y<1.6f,"Walk the full bridge and exit onto garden terrace");
 }
 go({0,0,84});movement('W',8,true);coast();redraw();capture(L"portal");
 checkThat(hero.feet.z>118.3f&&hero.feet.z<=118.33f&&fabsf(hero.feet.y-4.45f)<.001f,"Walk uphill through arch, stop against the door");
 app.look(1188,0);redraw(false);
 checkThat(app.cam.dir().z<-.91f&&app.cam.eye.z<119,"Rotate freely inside portal without putting camera through door");
 go({10.65f,0,4});movement('S',1.82f,true);coast();
 checkThat(hero.feet.z>2&&hero.feet.z<2.04f,"Solid flower bed blocks pedestrian");
 app.stop(true);app.reset(false);c.select(E_fountain);app.ui.open(Page::None);go({gardens::bridge,0,42.7f});
 app.steer=true;redraw();press('N');app.step(.033f,wallTime());interact();
 for(int i=0;i<6;i++)app.step(1/30.f,wallTime());
 checkThat(app.close.boxes.size()==1&&fabsf(app.close.boxes[0].at.y-4.7f)<.018f,"N and left click place firework on elevated bridge, not below deck");
 if(!app.close.boxes.empty()){
    primary(true);for(int i=0;i<27;i++)app.step(1/30.f,wallTime());
    app.draw(true,false);capture(L"ignite",true);capture(L"flame");
    for(int i=0;i<7;i++)app.step(1/30.f,wallTime());
    primary(false);
    checkThat(app.close.boxes[0].lit()&&!app.paused&&g.pointCube,"Hold mouse ignites fuse with local shadows");
    for(int i=0;i<63;i++)app.step(1/30.f,wallTime());
    auto& box=app.close.boxes[0];
    double left=box.fuseTime-(app.fireworks.now-box.ignited);
    report<<"Before discharge elapsed "<<app.fireworks.now-box.ignited<<" fuse "<<box.fuseTime<<" remaining "<<left<<"\n";
    checkThat(left>0&&left<1./30&&!box.fired()&&!app.paused,"Final pre-discharge frame still has an intact fuse and continuous simulation");
    app.step(1/30.f,wallTime());
    checkThat(box.fired()&&box.jetBeat>0&&app.fireworks.now-box.ignited>=box.fuseTime,"Discharge on the first simulation tick past the fuse duration");
    for(int i=0;i<29;i++)app.step(1/30.f,wallTime());
    app.draw(true,false);capture(L"fountain",true);capture(L"bridge-sparks");
    checkThat(!app.close.boxes.empty()&&app.close.boxes[0].fired()&&app.frame.sparks.size()>3100,"Ground fountain works at the crest of an arched bridge");
    int settled=0;bool level=true;
    for(const auto& e:app.fireworks.stars)if(e.hot&&e.landed<=e.life){
       ++settled;float height=gardens::dry(e.ground)?gardens::floorAt(e.ground)+.009f:0;
       level&=fabsf(e.ground.y-height)<.003f;
    }
    report<<"Bridge: settled embers "<<settled<<", pulses "<<box.jetBeat<<"\n";
    checkThat(!app.paused&&box.jetBeat>0&&settled>0&&level,"Fountain pulses and falling sparks use the curved bridge elevation");
    V atFountain=hero.feet;movement('S',.88f,true);coast();
    for(int j=0;j<15;j++)app.step(1/30.f,wallTime());
    checkThat(!app.paused&&len(hero.feet-atFountain)>1,"Stepping clear of the fountain preserves movement");
 }
 press(VK_HOME);redraw();
 checkThat(!app.close.active&&app.close.boxes.empty()&&fabsf(hero.feet.z-2.83f)<.001f&&c.scene==parkScene,"Home returns from the park without changing locations");
 // Compare the two ears with the same deterministic ambience in opposite directions.
 auto jetEnergy=[](float yaw,float z){
    Mixer mixer;mixer.scene=parkScene;mixer.listener.eye={26.25f,6,z};mixer.listener.yaw=yaw;
    vector<int16_t> samples;mixer.mix(samples,18000,.7f);
    auto squareSample=[](int16_t value){return double(value)*value;};
    double a=0,b=0;for(int j=1000;j<18000;j++){
       a+=squareSample(samples[j*2]);b+=squareSample(samples[j*2+1]);
    }
    return V2{float(a),float(b)};
 };
 auto ab=jetEnergy(0,60),ba=jetEnergy(pi,60),farther=jetEnergy(0,-8);
 checkThat(ab.x>ab.y*1.26f&&ba.y>ba.x*1.26f&&ab.x+ab.y>(farther.x+farther.y)*1.11f,
    "Spatial fountain wash reverses with the listener and fades with distance");
 app.reset(false);c.select(E_liuyang);c.style=3;app.emit();app.fireworks.step(5.19);redraw(false);capture(L"park-silver");
 checkThat(app.frame.sparks.size()>6000,"Dense Liuyang silver canopy also renders over the park");
 app.stop(true);c.select(E_peony);c.style=0;app.emit();app.fireworks.step(2.41);redraw(false);capture(L"park-peony");
}

// A continuous, uncut walkthrough. Use the shipping input and recording paths;
// the hidden player receives keys and look deltas, never teleports.
void Audit::parkWalk(){
 auto& c=app.cfg;auto& hero=app.player;auto& g=app.g;auto& film=app.film;
 c={};c.scene=parkScene;c.quality=2;c.autoQuality=false;c.sync=false;
 c.select(E_fountain);c.filmHUD=false;c.filmSound=true;
 app.ui.open(Page::None);app.active=true;app.steer=true;
 app.animateAt=0;app.reset(true);redraw();g.waitGPU();
 auto key=[&](UINT code,bool down){SendMessageW(app.hwnd,down?WM_KEYDOWN:WM_KEYUP,code,0);};
 auto record=[&](const char* label){
    V p=hero.feet;report<<label<<" "<<app.movieTime<<"s, feet "<<p.x<<","<<p.y<<","<<p.z<<"\n";report.flush();
 };
 auto point=[&](float yaw,float pitch){
    app.look((yaw-hero.yaw)/.00264f,(hero.pitch-pitch)/.00264f);
 };
 press(VK_F9);
 constexpr int n=1245;
 bool all=true;
 for(int i=0;i<n;i++){
    if(!film.alive||film.stopping||!film.waitForSpace(g.moviePending)){all=false;break;}
    if(i==48){key(VK_SHIFT,true);key('D',true);}
    if(i==146)press(VK_SPACE);
    if(i==220){key('D',false);key(VK_SHIFT,false);}
    if(i==243){
       record("Banks");
       checkThat(fabsf(hero.feet.x-gardens::bridge)<.73f&&hero.landings==1&&hero.feet.z<4,"Sprint and jump across the promenade to the right bridge");
       key('W',true);key(VK_SHIFT,true);
    }
    if(i==489){key('W',false);key(VK_SHIFT,false);}
    if(i>=492&&i<522)point(-.189f*smooth(492,521,float(i)),.183f);
    if(i==525){
       record("Crest");
       checkThat(hero.feet.y>4.672f&&hero.feet.z>41&&hero.feet.z<44,"Reach bridge in one continuous take");
       press('N');
    }
    if(i==545)interact();
    if(i==564)primary(true);
    if(i==601)primary(false);
    if(i==685){
       record("Lit");
       checkThat(!app.close.boxes.empty()&&app.close.boxes[0].fired()&&!app.paused&&app.close.boxes[0].jetBeat>0,"Live recording includes a burning fountain with continuous play");
       key('S',true);key(VK_SHIFT,true);
    }
    if(i==713){key('S',false);key(VK_SHIFT,false);}
    if(i==738)press('N');
    if(i>=738&&i<795)point(lerp(-.18f,-.313f,smooth(738,794,float(i))),lerp(.078f,.24f,smooth(738,794,float(i))));
    if(i==785)press('V');
    if(i>=817&&i<845)point(lerp(-.313f,0.f,smooth(817,844,float(i))),.202f);
    if(i==848){key('W',true);key(VK_SHIFT,true);}
    if(i==1019)press(VK_SPACE);
    if(i==1142){key('W',false);key(VK_SHIFT,false);}
    if(i>=1143&&i<1215){
       float t=smooth(1143,1214,float(i));
       point(-.645f*t,lerp(.202f,.346f,t));
    }
    app.frameTick(1./30,wallTime());
    all&=!app.paused;
    all&=gardens::dry(hero.feet)&&app.cam.eye.finite();
    if(i==86||i==161||i==382||i==586||i==694||i==812||i==1041||i==1223)capture(L"walk-"+to_wstring(i));
 }
 record("Garden");press(VK_F9);app.finishMovie(true);g.waitGPU();
 checkThat(hero.feet.z>80&&hero.feet.z<90&&hero.landings==2&&hero.yaw<-.59f&&all,
    "Two jumps, manual camera orbit and crossing complete without leaving walkable area");
 report<<"MP4 "<<utf8(app.savedMovie.wstring())<<" frames "<<film.queued<<" dropped "<<film.dropped<<"\n";
 checkThat(!film.failed&&film.queued==n&&film.dropped==0&&film.width==2560&&film.height==1440&&
    fs::exists(app.savedMovie)&&!g.moviePending,"F9 recorded the entire 2K walk, clean game view and sound");
}
