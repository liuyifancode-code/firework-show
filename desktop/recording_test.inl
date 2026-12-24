void Audit::recording(bool large){
 auto& cfg=app.cfg;auto& film=app.film;auto& ui=app.ui;auto& g=app.g;
 cfg={};cfg.sync=false;app.steer=true;app.active=true;app.reset(true);redraw();
 auto tick=[&](int n){
    for(int i=0;i<n;i++){
       if(film.alive&&!film.stopping&&!film.waitForSpace(g.moviePending))break;
       app.step(1.f/30,wallTime());
       app.draw(true,false);app.recordSound(1./30);
    }
 };
 press(VK_F8);redraw();capture(L"studio",true);
 checkThat(ui.page==Page::Recording&&!app.locking&&!app.capturing(),"F8 shows recording options and releases mouse");
 if(large){
    click(Act::Resolution,3840);click(Act::FilmHUD,1);
    press(VK_F9);tick(65);press(VK_F9);app.finishMovie(true);
    report<<"4K film "<<utf8(app.lastMovie.wstring())<<" "<<film.error<<"\n";
    checkThat(!film.failed&&film.queued==65&&film.dropped==0&&film.width==3840&&film.height==2160&&fs::file_size(app.lastMovie)>150000,"4K video with full resolution HUD");
    return;
 }
 click(Act::FilmExact,1);click(Act::FilmDelay,5);click(Act::Record);
 checkThat(app.movieCountdown>4.99&&!film.alive,"Countdown starts without a frame or open encoder");
 tick(21);capture(L"countdown",true);
 press(VK_ESCAPE);redraw();
 checkThat(!app.capturing()&&!app.moviePaused,"Cancel before recording");
 press(VK_F8);redraw();click(Act::FilmDelay,3);click(Act::FilmLength,10);click(Act::FilmHUD,1);
 click(Act::FilmSound,1);click(Act::Record);
 tick(89);checkThat(!film.alive&&app.movieCountdown>0,"No UI or countdown lead-in recorded");
 tick(1);
 checkThat(film.alive&&app.locking&&app.acceptedFrames()==1&&!app.exporting()&&app.recordHUD&&film.audioEnabled&&g.filmPlane,"Capture starts on the first frame after the countdown");
 tick(41);capture(L"status",true);capture(L"recorded");
 auto stage=g.pixels();app.draw(true,false);auto pure=g.pixels();capture(L"pure");
 auto bottom=difference(stage,pure,2560,1440,.86f,1);
 auto badge=difference(stage,pure,2560,1440,.03f,.086f,.43f,.57f);
 report<<"Overlaid controls delta "<<bottom<<" excluded indicator delta "<<badge<<"\n";
 checkThat(bottom>2&&badge<.002,"Recorded layer contains controls, excludes REC and timer");
 press(VK_F8);redraw();capture(L"studio-on",true);
 click(Act::FilmPause);
 auto now=app.fireworks.now;auto frames=app.acceptedFrames();double stamp=app.movieTime;
 tick(17);capture(L"pause-film",true);
 checkThat(app.moviePaused&&app.acceptedFrames()==frames&&app.fireworks.now>now+.51&&app.movieTime==stamp,"Recording pauses but game continues");
 SendMessageW(app.hwnd,WM_SYSKEYDOWN,VK_F10,0);SendMessageW(app.hwnd,WM_SYSKEYUP,VK_F10,0);
 tick(16);checkThat(!app.moviePaused&&app.acceptedFrames()==frames+16,"System F10 resumes the same clip");
 int originalW=g.window.w,originalH=g.window.h;
 g.resizeWindow(1440,900);tick(13);capture(L"studio-wide",true);
 checkThat(film.alive&&!film.stopping&&g.hdr.w==2560&&g.hdr.h==1440&&fabs(app.cam.aspect-16.f/9)<.001,"Resizing the window leaves the movie at 2560 by 1440");
 g.resizeWindow(originalW,originalH);tick(3);
 press('O');redraw();click(Act::Resolution,3840);
 checkThat(cfg.res==2560&&film.alive,"Accidental resolution change is blocked during capture");
 press(VK_ESCAPE);tick(4);press('V');press(VK_SPACE);tick(19);press('V');tick(12);
 int remaining=300-int(app.acceptedFrames());
 if(remaining>0)tick(remaining);
 checkThat(film.stopping&&app.movieTime>=9.999&&app.movieTime<10.001,"Timed clip stops at the requested 10 seconds");
 app.finishMovie(true);
 report<<"HUD video "<<utf8(app.lastMovie.wstring())<<" "<<film.error<<"\n";
 checkThat(!film.failed&&film.queued==300&&film.dropped==0&&fs::file_size(app.lastMovie)>500000&&!g.filmPlane&&!g.filmWidth,"300 frames saved with HUD and audio, no stale surface");
 auto hudPath=app.lastMovie;
 press(VK_F8);redraw();capture(L"saved-video",true);
 checkThat(app.savedMovie==hudPath&&app.savedSize==fs::file_size(hudPath)&&fabs(app.savedSeconds-10)<.001&&
    std::any_of(ui.hits.begin(),ui.hits.end(),[](const TargetButton& b){return b.action==Act::FilmView;}),
    "F8 offers the saved film, duration and exact size for playback");
 click(Act::FilmView);click(Act::FilmExact,0);
 click(Act::FilmHUD,0);click(Act::FilmLength,0);click(Act::FilmDelay,0);click(Act::FilmSound,0);
 click(Act::FilmShow);
 checkThat(app.show.running&&!app.show.opening&&app.show.score.program==7&&!app.recordHUD&&!film.audioEnabled,"Record current programme from the beginning without microphone or game sound");
 tick(29);capture(L"clean-video");
 auto clean=g.pixels();app.draw(true,false);
 checkThat(clean==g.pixels()&&!g.filmPlane,"Clean recording preserves the actual engine frame without controls");
 tick(46);press(VK_F9);app.finishMovie(true);
 report<<"Clean video "<<utf8(app.lastMovie.wstring())<<" "<<film.error<<"\n";
 checkThat(!film.failed&&film.queued==75&&film.dropped==0&&app.lastMovie!=hudPath&&fs::file_size(app.lastMovie)>150000,"F9 saves a separate, silent 75-frame clip");
 cfg.filmSound=true;cfg.filmHUD=false;
 press(VK_F9);tick(27);SendMessageW(app.hwnd,WM_SIZE,SIZE_MINIMIZED,0);
 app.finishMovie(true);
 checkThat(!film.failed&&!film.alive&&film.queued==27&&fs::file_size(app.lastMovie)>90000,"Minimize finalizes the in-progress file");
 SendMessageW(app.hwnd,WM_SIZE,SIZE_RESTORED,MAKELPARAM(originalW,originalH));app.resizeW=app.resizeH=0;
 press(VK_F8);redraw();click(Act::FilmShow);tick(14);
 app.show.stop(app.fireworks,false);tick(62);app.finishMovie(true);
 checkThat(!film.failed&&film.queued==73&&film.dropped==0&&!app.autoShow,"Programme capture retains the afterglow before saving");
 cfg={};app.reset(false);ui.open(Page::None);
}
