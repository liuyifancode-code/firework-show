void Audit::escapeTest(){
 auto& c=app.cfg;auto& actor=app.player;auto& local=app.close;auto& w=app.fireworks;
 auto wait=[&](int count){for(int i=0;i<count;i++)app.step(1.f/30,wallTime());};
 auto recover=[&]{
    press('O');redraw();
    if(c.scene==hetouScene&&!fs::exists(folder/L"settings.png"))capture(L"settings",true);
    click(Act::Unstuck);
    return app.ui.page==Page::None&&!app.aboard&&app.locking&&!app.focusZoom&&!app.nearButton&&
        !actor.airborne&&!app.paused&&!c.view&&actor.walk==0&&len(actor.velocity)<.0001f&&
        !local.held&&!local.mouse&&!app.key['W']&&!app.key[VK_SHIFT]&&app.cam.dir().finite();
 };
 app.ui.hidden=false;app.ui.open(Page::None);app.active=app.steer=true;
 for(int i=0;i<placeCount;i++){
    app.leaveNear();c={};c.scene=i;c.sync=false;c.visitors=false;c.select(E_fountain);
    c.minute=1207;c.clock=0;c.wind=2.1f;
    app.reset(false);wait(2);V spawn=actor.feet;
    auto name=utf8(places[i]);
    press('N');interact();wait(3);primary(true);wait(34);primary(false);wait(89);
    checkThat(local.any()&&local.boxes[0].fired()&&local.boxes[0].jetBeat>0&&!app.paused&&app.locking,
          "Point-blank ignition never locks the observer in "+name);
    if(!local.any())return;
    int serial=local.boxes[0].serial,beat=local.boxes[0].jetBeat;
    auto at=local.boxes[0].at;
    press(VK_SPACE);app.key['W']=app.key[VK_SHIFT]=true;wait(5);
    bool jumped=actor.airborne&&actor.feet.y>spawn.y+.25f;
    auto previous=w.now;
    bool rescued=recover();
    checkThat(jumped&&rescued&&len(actor.feet-spawn)<.02f&&c.scene==i&&c.minute==1207&&c.wind==2.1f&&c.effect==E_fountain&&
       local.active&&w.now==previous&&local.find(serial)&&len(local.find(serial)->at-at)<.001f&&!w.stars.empty(),
       "Settings button clears motion without resetting scene, active jet, clock or options in "+name);
    wait(16);
    checkThat(!app.paused&&local.find(serial)&&local.find(serial)->jetBeat>beat&&w.now>previous&&app.locking,"Jet continues after return in "+name);
    press(VK_DELETE);press('N');
    c.delay=2;app.play();auto deadline=app.show.due;app.changeView(2);press('P');
    bool intact=recover();
    checkThat(intact&&app.show.scheduled&&app.show.due==deadline&&c.minute==1207&&len(actor.feet-spawn)<.02f,
       "Scheduled show survives recovery from aerial view in "+name);
    app.stop(true);
    // Force an occupied checkpoint, then start lighting a second parcel.
    Parcel b;b.id=E_cracker;b.serial=123;b.at=spawn;
    local.boxes.push_back(b);local.held=b.serial;local.mouse=true;local.progress=.35f;
    actor.feet=spawn-Z*2;
    bool away=recover();
    checkThat(away&&local.find(b.serial)&&!local.find(b.serial)->lit()&&len(actor.feet-spawn)>b.width()+.4f&&
       len(actor.feet-Walker::allowed(i,spawn,actor.feet))<.02f,"Find a clear safe point with an occupied home in "+name);
    movement('S',.22f);checkThat(!actor.airborne&&actor.walk>.35f,"Able to move after recovery in "+name);
 }
 app.stop(true);
 app.visit(3);press('U');wait(19);
 bool boarded=app.aboard&&app.sailTime>.5;
 bool safe=recover();
 checkThat(boarded&&safe&&app.sailTime==0&&len(app.player.feet-app.spawnPoint())<.02f,"Unstuck returns from a moving boat to the entry square");
 // Pause a real F9 take and recover while a local fuse continues to burn.
 c.filmHUD=false;c.filmSound=true;c.clock=0;c.minute=1131;c.select(E_fountain);
 press('N');wait(2);interact();wait(2);primary(true);wait(36);primary(false);
 if(!local.any()){checkThat(false,"Fountain present before the paused take");return;}
 auto serial=local.boxes.front().serial;auto origin=local.boxes.front().at;
 auto ticks=[&](int count){
    for(int i=0;i<count;i++){
       if(!app.film.alive||app.film.stopping||!app.film.waitForSpace(app.g.moviePending))return false;
       app.frameTick(1./30,wallTime());
    }
    return true;
 };
 press(VK_F9);auto file=app.lastMovie;
 bool initial=ticks(17);press(VK_F10);
 auto pos=app.acceptedFrames();auto time=app.movieTime;
 bool landed=recover();bool still=ticks(8);
 checkThat(initial&&still&&landed&&pos==17&&app.acceptedFrames()==pos&&time==app.movieTime&&app.moviePaused&&
    c.minute==1131&&local.find(serial)&&len(local.find(serial)->at-origin)<.002f&&local.find(serial)->lit(),
    "Recovery keeps paused movie time, parcel, ignition and time of day");
 press(VK_F10);bool running=ticks(87);press(VK_F9);app.finishMovie(true);
 checkThat(running&&app.savedMovie==file&&app.film.queued==104&&!app.film.dropped&&!app.film.failed&&
    local.find(serial)&&local.find(serial)->fired()&&fs::exists(file),"F10 resumes the original F9 clip after recovery and captures the same jet");
 app.leaveNear();
 app.ui.open(Page::None);c={};app.reset(false);
}

void Audit::street(bool large){
 auto& c=app.cfg;auto& g=app.g;
 auto snapshot=[&](const wstring& name,bool hud=false){
    app.ui.toastUntil=0;redraw(hud);capture(name,hud);
 };
 auto wait=[&](int count){for(int i=0;i<count;i++)app.step(1.f/30,wallTime());};
 app.leaveNear();app.ui.open(Page::None);c={};c.sync=false;c.quality=2;c.autoQuality=false;
 c.res=large?3840:2560;app.steer=app.active=true;app.ui.hidden=false;app.reset(false);
 SendMessageW(app.hwnd,WM_KEYDOWN,VK_CONTROL,0);press('7');SendMessageW(app.hwnd,WM_KEYUP,VK_CONTROL,0);
 wait(2);snapshot(L"opening");snapshot(L"hud",true);
 report<<"Street triangles "<<g.indexCount/3<<", drawn "<<g.staticDrawn/3<<" anchors "<<g.scene.points.size()
       <<" actors "<<app.frame.actors.indices.size()/3<<" sprites "<<app.frame.sparks.size()<<"\n";
 checkThat(c.scene==hetouScene&&g.scene.id==hetouScene&&app.show.opening&&g.hdr.w==c.res,"Ctrl+7 selects Hetou at the requested resolution");
 press('T');snapshot(L"places",true);click(Act::Scene,0);click(Act::Scene,hetouScene);
 checkThat(c.scene==hetouScene&&g.scene.id==hetouScene,"T menu opens a working seventh destination");
 app.ui.open(Page::None);redraw();
 app.save();c={};app.load();
 checkThat(c.scene==hetouScene&&c.minute==1260,"Preferences round-trip including the seventh scene");
 press(VK_DELETE);app.animateAt=0;wait(2);
 snapshot(L"walk");app.changeView(1);snapshot(L"water");app.changeView(2);snapshot(L"above");app.changeView(0);
 press('L');snapshot(L"guide",true);
 checkThat(app.ui.page==Page::Guide,"L opens the walking map");
 for(int i=0;i<int(std::size(hetou::stops));i++){
    if(app.ui.page!=Page::Guide){press('L');redraw();}
    click(Act::Visit,i);wait(2);
    V p=app.player.feet;
    const auto& spot=hetou::stops[i];
    checkThat(app.ui.page==Page::None&&hetou::walkable(p)&&fabsf(p.x-spot.x)<.01f&&fabsf(p.z-spot.z)<.01f&&
       fabsf(p.y-hetou::floorAt(p))<.01f&&app.cam.eye.finite(),"Visit "+utf8(spot.name));
    snapshot(L"site"+to_wstring(i));
    if(i==9){press('V');movement('W',2.28f,true);snapshot(L"vault");press('V');}
    if(i==3){press('V');app.look(1160,26);snapshot(L"queue");app.visit(3);press('V');}
    if(i==4){app.player.yaw*=-1;app.player.pitch=.12f;snapshot(L"iron");}
    if(i==3||i==5||i==8){
       snapshot(L"port"+to_wstring(i),true);
       if(i==3)interact();else press('U');
       V start=app.player.feet;wait(60);
       checkThat(app.aboard&&len(app.player.feet-start)>10&&app.cam.dir().finite(),"Ride from "+utf8(spot.name));
       snapshot(L"boat"+to_wstring(i));
       press('N');press(VK_SPACE);press('V');wait(75);
       checkThat(app.aboard&&!app.player.airborne&&!app.close.active,"No mid-channel jump or water placement");
       snapshot(L"bow"+to_wstring(i));
       float yaw=app.cam.yaw;app.rawMotion(MOUSE_MOVE_RELATIVE,218,-36);wait(2);
       checkThat(app.cam.yaw>yaw+.3f,"Free mouse look while riding");
       press('U');wait(2);
       checkThat(!app.aboard&&app.atDock()>=0&&hetou::walkable(app.player.feet),"Return to a dry landing");
       c.third=true;
    }
 }
 app.visit(1);app.setTime(842);snapshot(L"day");app.setTime(1102);snapshot(L"evening");app.setTime(1260);
 checkThat(SUCCEEDED(g.device->GetDeviceRemovedReason()),"No device loss on the full street tour");
}
