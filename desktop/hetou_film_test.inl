// Use the live F9 capture path. Route changes in this reel are real L-menu
// trips; it is separate from the uncut manual lift test on the bridge.
void Audit::streetFilm(){
 auto& c=app.cfg;auto& p=app.player;auto& g=app.g;auto& film=app.film;
 app.leaveNear();c={};c.scene=hetouScene;c.sync=false;c.quality=2;c.autoQuality=false;
 c.filmHUD=false;c.filmSound=true;c.res=2560;c.select(E_chrys);
 app.active=app.steer=true;app.ui.hidden=false;app.ui.open(Page::None);app.animateAt=8.1;app.reset(false);
 app.visit(0);redraw();g.waitGPU();
 auto key=[&](UINT vk,bool down){SendMessageW(app.hwnd,down?WM_KEYDOWN:WM_KEYUP,vk,0);};
 auto visit=[&](int id){
    press('L');redraw();click(Act::Visit,id);
    const auto& s=hetou::stops[id];
    checkThat(app.ui.page==Page::None&&fabsf(p.feet.x-s.x)<.02f&&fabsf(p.feet.z-s.z)<.02f&&
       app.locking&&film.alive&&!film.stopping,"During capture: "+utf8(s.name));
 };
 auto pose=[&](float yaw,float pitch){
    float k=.00264f*c.sensitivity/max(.66f,app.cam.zoom);
    app.rawMotion(MOUSE_MOVE_RELATIVE,lroundf(std::remainder(yaw-p.yaw,tau)/k),lroundf((p.pitch-pitch)/k));
 };
 int n=1560,frames=0;float water=0;
 bool okay=true,sawIron=false,under=false;
 press(VK_F9);auto target=app.lastMovie;
 for(int i=0;i<n;i++){
    if(!film.alive||film.stopping||!film.waitForSpace(g.moviePending)){okay=false;break;}
    auto ramp=[&](int a,int b){return smooth(float(a),float(b),float(i));};
    if(i==41){key('W',true);key(VK_SHIFT,true);}
    if(i==259){key('W',false);key(VK_SHIFT,false);}
    if(i<303)pose(0,.23f-.14f*ramp(62,223));
    if(i==287)checkThat(p.steps>10&&p.feet.z>.4f&&p.feet.z<2.3f,"Run through the gate and reach the south square");
    if(i==303)visit(2);
    if(i>=303&&i<429)pose(.591f*sinf(tau*ramp(308,426)),.063f+.074f*sinf(pi*ramp(310,427)));
    if(i==429)visit(3);
    if(i==485)interact();
    if(i==548)press('V');
    if(i>=486&&i<1021){
       pose(.072f-.54f*ramp(598,670)+.47f*ramp(671,744),.122f+.094f*ramp(624,657)-.12f*ramp(681,737));
       okay&=app.aboard&&!app.close.active;
       water=max(water,p.feet.z);
       sawIron|=fabsf(p.feet.z-hetou::stageZ)<1;
       under|=fabsf(p.feet.z-hetou::bridges[1])<1;
    }
    if(i==1021){
       press('U');
       report<<"Cruise north limit "<<water<<" m\n";
       checkThat(!app.aboard&&app.atDock()==1&&sawIron&&under&&water>195&&water<205,
           "Boat leaves the south pier, passes iron flowers and the arch, U lands at the middle pier");
    }
    if(i==1064)visit(6);
    if(i>=1064&&i<1172)pose(-pi*.5f+.124f*sinf(tau*ramp(1064,1172)),.357f+.241f*ramp(1064,1169));
    if(i==1172){press('V');visit(7);key('W',true);}
    if(i==1306)key('W',false);
    if(i==1318){
       checkThat(p.feet.z>342,"Continue walking the east bank after a boat trip");
       visit(10);
    }
    if(i>=1318&&i<1464)pose(.431f-.314f*ramp(1320,1459),.526f+.073f*sinf(pi*ramp(1318,1464)));
    if(i==1464){
       press('O');redraw();capture(L"return-in-recording",true);click(Act::Unstuck);
       checkThat(len(app.spawnPoint()-p.feet)<.01f&&!app.aboard&&app.ui.page==Page::None&&app.locking&&
          film.alive&&!app.moviePaused&&app.lastMovie==target,"Settings recovery preserves an active F9 recording");
    }
    app.frameTick(1./30,wallTime());frames++;
    okay&=app.cam.eye.finite()&&c.scene==hetouScene&&!app.show.running&&!app.paused&&app.lastMovie==target;
    if(i==31||i==86||i==167||i==278||i==313||i==470||i==511||i==587||i==648||i==691||i==796||i==893||i==926||i==972||
       i==1046||i==1101||i==1154||i==1259||i==1369||i==1482)capture(L"tour-"+to_wstring(i));
 }
 press(VK_F9);app.finishMovie(true);g.waitGPU();
 report<<"MP4 "<<utf8(app.savedMovie.wstring())<<" count "<<film.queued<<" dropped "<<film.dropped<<"\n";
 checkThat(okay&&frames==n&&app.savedMovie==target&&!film.failed&&!film.dropped&&film.queued==n&&film.width==2560&&
    film.height==1440&&film.audioEnabled&&!g.moviePending&&fs::exists(target),"One 52-second 2K capture, window input and stereo game sound");
}
