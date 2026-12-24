void Audit::nearTest(){
 auto& w=app.fireworks;auto& c=app.cfg;
 auto& local=app.close;
 auto key=[&](UINT code,bool down){SendMessageW(app.hwnd,down?WM_KEYDOWN:WM_KEYUP,code,0);};
 auto advance=[&](int ticks){for(int i=0;i<ticks;i++)app.step(1/30.f,wallTime());};
 auto shot=[&](const wchar_t* name,bool hud=false){app.draw(hud,false);capture(name,hud);};
 auto start=[&](int effect,int scene=4){
    app.freeCursor();
    app.leaveNear();c={};app.density=1;c.effect=effect;c.scene=scene;
    app.ui.open(Page::None);app.ui.hidden=false;app.reset(false);app.step(.01f,wallTime());app.draw(true,false);
    click(Act::Near);if(!app.locking)press('F');advance(3);
 };
 auto light=[&]{primary(true);advance(33);primary(false);};
 start(E_liuyang);shot(L"aim",true);
 checkThat(local.active&&!c.third&&local.valid&&app.cam.pitch<-.5f,"Near mode from native HUD offers a legal ground position");
 interact();advance(8);
 checkThat(local.boxes.size()==1&&local.nearest!=0,"Place one package underfoot");
 if(local.boxes.empty())return;
 auto at=local.boxes[0].at;
 shot(L"box",true);shot(L"gift");
 primary(true);advance(13);primary(false);advance(10);
 checkThat(!local.held&&!local.boxes[0].lit()&&!app.paused,"Release halfway cancels ignition");
 primary(true);advance(27);
 shot(L"flame");shot(L"flame-hud",true);
 auto reference=app.g.pixels();auto lamp=app.frame.nearby;
 app.frame.nearby.clear();app.draw(false,false);auto dark=app.g.pixels();
 double influence=difference(reference,dark,app.g.hdr.w,app.g.hdr.h,.33f,.92f,.211f,.813f);
 app.frame.nearby=lamp;
 checkThat(influence>.43&&local.held&&local.progress>.703f&&!local.boxes[0].lit()&&app.g.pointCube,"Animated lighter, point-light cube and visible local illumination");
 report<<"Local flame RGB delta "<<influence<<"\n";
 advance(6);primary(false);
 checkThat(local.boxes[0].lit()&&!local.boxes[0].fired()&&!app.paused,"Sustained press starts a delayed fuse without premature discharge");
 advance(23);shot(L"wick");shot(L"wick-hud",true);auto t=w.now;
 press('P');advance(9);checkThat(app.paused&&w.now==t&&!local.boxes[0].fired(),"Pause also freezes the lit fuse");press('P');
 key('S',true);key(VK_SHIFT,true);advance(37);key('S',false);key(VK_SHIFT,false);advance(27);
 checkThat(fabsf(app.cam.pitch+.718f)<.001f&&fabsf(app.cam.yaw)<.001f,
     "Retreating during ignition leaves the view exactly where the player aimed");
 app.rawMotion(MOUSE_MOVE_RELATIVE,0,-211);advance(1);
 shot(L"rise",true);
 checkThat(local.boxes[0].fired()&&len(local.boxes[0].at-at)<.0001f&&w.shots>0&&!app.paused,"Walk away while the same world-space package discharges");
 app.rawMotion(MOUSE_MOVE_RELATIVE,0,-584);advance(61);shot(L"close-tree");
 checkThat(w.stars.size()>60&&app.cam.pitch>1.33f&&app.cam.dir().finite()&&
    dot(app.cam.dir(),norm(at+Y*37-app.cam.eye))>.99f,"Look straight up at the same Liuyang box by mouse only");
 press('N');checkThat(!local.active&&c.third&&local.any(),"Exit the mode without cancelling active props");
 press(VK_DELETE);checkThat(local.boxes.empty(),"Clear placed props and effects");
 start(E_fountain,1);interact();advance(6);shot(L"fountain-box");
 press('Y');checkThat(local.boxes.empty(),"Pick up an unlit package");
 app.draw(true,false);
 press(VK_ESCAPE);app.draw(true,false);click(Act::Fire);
 checkThat(local.boxes.size()==1,"Place with the unpinned HUD button");press('F');
 if(local.boxes.empty())return;
 auto p=MAKELPARAM(972,545);
 SendMessageW(app.hwnd,WM_LBUTTONDOWN,MK_LBUTTON,p);
 advance(34);SendMessageW(app.hwnd,WM_LBUTTONUP,0,p);advance(26);
 checkThat(local.boxes[0].lit()&&!local.boxes[0].fired()&&!app.nearButton,"Mouse hold, ignition and release leave no pointer capture");
 shot(L"fountain-wick");
 advance(50);auto beat=local.boxes[0].jetBeat;advance(20);shot(L"fountain-live",true);shot(L"spray");
 checkThat(beat>0&&local.boxes[0].jetBeat>beat&&w.stars.size()>60,"Sustained fountain continues firing near the player");
 checkThat(!app.paused&&app.ui.page==Page::None&&fabsf(app.cam.pitch+.718f)<.001f,"No forced pause or camera recoil during the jet");
 auto inSpray=app.player.feet;
 key('S',true);key(VK_SHIFT,true);advance(36);key('S',false);key(VK_SHIFT,false);advance(21);
 checkThat(len(inSpray-app.player.feet)>3&&local.boxes[0].fired()&&!app.paused,"Sprint away while the fountain keeps firing");
 start(E_chrys);interact();advance(4);light();advance(86);shot(L"impact",true);
 checkThat(local.boxes[0].fired()&&!app.paused&&app.locking&&!w.stars.empty(),"Near blast leaves the controls active");
 checkThat(fabsf(app.cam.pitch+.718f)<.001f&&fabsf(app.cam.yaw)<.001f,"No camera tilt at discharge");
 app.rawMotion(MOUSE_MOVE_RELATIVE,0,-860);advance(58);shot(L"overhead");
 checkThat(app.cam.pitch>1.52f&&app.frame.sparks.size()>150,"Mouse-controlled view directly beneath the overhead bloom");
 start(E_rocket,3);interact();advance(12);shot(L"rocket-box");light();advance(84);shot(L"rocket-rise");
 checkThat(!app.paused&&local.boxes[0].fired(),"Rocket prop discharges at its own position");
 start(E_cracker);interact();advance(12);shot(L"cracker");light();advance(87);
 shot(L"cracker-lit",true);key('W',true);advance(160);key('W',false);
 checkThat(!app.paused&&app.ui.page==Page::None&&local.any()&&local.boxes[0].jetBeat==53,"All 53 reports without interrupting play");
 shot(L"chain-complete",true);
 report<<"Velocity at release "<<app.player.velocity.z<<" m/s\n";
 advance(9); // Brake on the ground before jumping in the opposite direction.
 auto before=app.player.feet;press(VK_SPACE);movement('S',.25f);
 report<<"Jump dy "<<app.player.feet.y-before.y<<" dz "<<app.player.feet.z-before.z<<"\n";
 checkThat(app.player.airborne&&app.player.feet.y>before.y+.26f&&app.player.feet.z<before.z-.08f,"Jump and walk after the full chain");
 press('O');redraw();click(Act::Unstuck);
 checkThat(local.any()&&c.scene==4&&!app.paused&&!app.player.airborne&&len(app.player.feet-app.spawnPoint())<.02f,"Recover the player while retaining active parcels");
 start(E_peony);app.player.feet={0,.725f,11.56f};advance(3);interact();
 checkThat(!local.valid&&!local.any(),"Reject placement over water and beyond the collision volume");
 start(E_chrys);interact();advance(2);
 app.look(0,-465);advance(2);
 checkThat(local.nearest==0&&app.cam.pitch>0,"Looking at the sky cannot ignite a package at the feet");
 interact();advance(3);
 checkThat(local.nearest!=0&&local.boxes.size()==1,"Aim back at the same unlit package");
 light();advance(23);
 checkThat(fabsf(app.cam.pitch+.718f)<.001f&&fabsf(app.cam.yaw)<.001f,"The fuse never steers the camera");
 SendMessageW(app.hwnd,WM_RBUTTONDOWN,MK_RBUTTON,MAKELPARAM(790,510));
 SendMessageW(app.hwnd,WM_MOUSEMOVE,MK_RBUTTON,MAKELPARAM(1230,520));
 SendMessageW(app.hwnd,WM_RBUTTONUP,0,MAKELPARAM(1230,520));
 float turn=app.player.yaw;
 advance(35);
 checkThat(fabsf(turn)>.35f&&fabsf(turn-app.cam.yaw)<.01f,"Manual pan is retained throughout the lit fuse");
 press('V');advance(6);
 checkThat(c.third&&local.any()&&fabsf(turn-app.cam.yaw)<.01f,"Switching to third person preserves placed devices and heading");
 start(E_cracker);
 interact();advance(8);
 primary(true);advance(19);
 key('S',true);key(VK_SHIFT,true);advance(24);key(VK_SHIFT,false);key('S',false);primary(false);
 checkThat(local.boxes.size()==1&&!local.boxes[0].lit()&&!local.held,"Moving out of reach interrupts ignition");
 w.clear();local.clear();
 // Sparks pass through the observer but still settle on the paving.
 V feet={0,1.45f,0};app.player.feet=feet;
 for(auto d:{X,Z,-X,-Z,-Y}){
    w.clear();auto& s=w.star(feet+Y-d,23*d,Gold,1.86f);
    s.hot=true;s.drag=.5f;s.fall=0;
    w.step(.093f);app.emberContacts(.093f);
    checkThat(!app.paused&&app.locking&&len(app.player.feet-feet)<.001f&&w.stars.size()==1,
              "Player remains in full control across a spark trajectory");
 }
 w.clear();auto& s=w.star(feet+X*2+Y*.212f,-Y*5,Gold,1.86f);
 s.hot=true;s.drag=.5f;s.fall=0;w.step(.089f);app.emberContacts(.089f);
 checkThat(!w.stars.empty()&&!app.paused,"Ground impact remains visible");
 const auto& resting=w.stars.front();
 auto rest=resting.position(resting.landed,w.wind);
 auto rebound=resting.position(resting.landed+.025f,w.wind);
 auto cool=resting.position(resting.landed+.36f,w.wind);
 checkThat(resting.landed>0&&resting.landed<.089f&&rebound.y>rest.y&&fabsf(rest.y-1.459f)<.002f&&cool.y==rest.y,"Spark contacts pavement, rebounds, settles");
 app.player.feet=cool;w.step(.056f);app.emberContacts(.056f);
 checkThat(!app.paused&&len(app.player.feet-cool)<.001f,"Settled afterglow leaves the player in place");
 // Isolate the body shadow by keeping the light, camera, ground and all other
 // occluders identical. Only the first-person shadow caster is omitted in B.
 start(E_chrys);app.setTime(9*60+35);c.visitors=false;
 app.player.yaw=pi-.65f;app.player.pitch=-.82f;advance(2);
 shot(L"body-shadow");
 auto full=app.g.pixels();
 auto bound=app.frame.visibleIndices;
 checkThat(bound<app.frame.actors.indices.size()&&app.g.visibleActors==bound,"First-person body only participates in the shadow passes");
 if(bound<app.frame.actors.indices.size())app.frame.actors.indices.resize(bound);
 shot(L"body-absent");
 double contrast=difference(full,app.g.pixels(),app.g.hdr.w,app.g.hdr.h);
 report<<"First-person shadow delta "<<contrast<<"\n";
 checkThat(contrast>.01,"First-person character casts a distinct sun shadow on the stones");
 app.reset(false);c.third=true;app.ui.open(Page::None);
 for(int id=0;id<FX_COUNT;id++){
    bool ok=true;
    for(int j=0;j<4;j++){
       w.clear();app.mix.reset();app.player.feet={0,1.45f,-5};
       Parcel b;b.at={0,1.45f,3};b.ignited=w.now-4;b.look={j,0,0};b.id=id;
       auto shots=w.shots;app.fireAt(b);
       local.clear();local.boxes.push_back(b);
       int emitted=0;
       for(int i=0;i<29;i++){
          w.step(.093);app.ignitionStep(.093f,false);
          if(local.boxes[0].jetBeat)emitted=local.boxes[0].jetBeat;
       }
       bool live=w.stars.size()>0||w.wandUntil>w.now||w.puffs.size()>0||!w.future.empty()||!w.glows.empty();
       for(auto& s:w.stars){ok&=s.p.finite()&&s.speed.finite()&&s.head.finite();probes++;}
       if(b.paper()||b.fountain()){
           int expected=0;
           if(b.paper())while(expected<53&&b.beatTime(expected)<=29*.093)expected++;
           else expected=1+int((29*.093)/.025);
           report<<"Repeater "<<utf8(items[id].name)<<" style "<<j<<" emitted "<<emitted<<"/"<<expected<<" burning "<<w.stars.size()<<"\n";
           if(emitted!=expected||w.stars.empty())ok=false;
           if(b.paper()){
              for(int i=0;i<28;i++){w.step(.093);app.ignitionStep(.093f,false);}
              ok&=local.boxes[0].jetBeat==53;
              report<<"Complete chain "<<utf8(items[id].name)<<" style "<<j<<" count "<<local.boxes[0].jetBeat<<"/53\n";
           }
       }
       local.clear();
       ok&=live&&w.shots>shots&&!app.paused&&w.lastStyle[id]==j;
    }
    checkThat(ok,"Close discharge in all four styles: "+utf8(items[id].name));
 }
 c={};app.reset(false);app.ui.open(Page::None);
}

