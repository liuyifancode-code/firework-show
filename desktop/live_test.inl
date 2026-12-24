// Export a whole, uncut programme using the same F8 controls as the player.
void Audit::recordGala(){
 auto& c=app.cfg;auto& film=app.film;
 c={};c.sync=true;c.quality=2;app.reset(true);
 app.active=true;app.steer=true;app.changeView(1);
 app.preset.pitch=.204f;app.preset.zoom=.957f;
 app.frameTick(.017,wallTime());press(VK_F8);redraw();
 click(Act::Resolution,3840);click(Act::FilmExact,1);
 click(Act::FilmDelay,3);click(Act::FilmLength,0);
 capture(L"export-panel",true);
 checkThat(c.filmExact&&c.program==7&&c.res==3840&&!c.filmHUD&&c.filmSound,"4K 30 fps programme export selected");
 click(Act::FilmShow);
 checkThat(app.movieCountdown>2.99&&app.autoShow&&!app.exporting(),"Countdown before full programme");
 double begin=seconds();unsigned steps=0;
 while((app.capturing()||app.feedback)&&seconds()-begin<720){
    if(film.stopping){app.finishMovie(true);break;}
    // Alternate simulated wall intervals. Every output picture and exactly
    // 1600 stereo samples must advance the same 1/30 s of the game clock.
    auto previous=app.frameNumber;
    app.guardedFrame([&]{app.frameTick(steps%2?.058:.013,wallTime());});
    if(app.frameNumber==previous)continue;
    ++steps;
    if(app.exporting()&&app.acceptedFrames()==12){
       checkThat(app.show.running&&app.show.score.program==7&&fabs(app.movieTime-.4)<.00001&&app.g.hdr.w==3840,
          "Programme starts from first cue and ignores variable wall time");
    }
    if(app.exporting()&&(app.acceptedFrames()==180||app.acceptedFrames()==960||app.acceptedFrames()==1665)){
       capture(L"export-"+to_wstring(app.acceptedFrames()));
       report<<"Progress "<<app.acceptedFrames()<<" in "<<seconds()-begin<<" s\n";report.flush();
    }
 }
 app.finishMovie(true);
 report<<"GALA running "<<int(app.show.running)<<" frames "<<film.queued<<" dropped "<<film.dropped
       <<" seconds "<<app.movieTime<<" render time "<<seconds()-begin<<" error "<<film.error<<"\n";
 checkThat(!film.failed&&film.width==3840&&film.height==2160&&film.queued==1918&&film.dropped==0&&
    !app.show.running&&!app.capturing()&&!app.feedback&&!app.g.moviePending&&!app.recoveries&&
    fs::exists(app.savedMovie)&&fs::file_size(app.savedMovie)>10000000,"62 seconds of Liuyang plus 58 frames of afterglow at 3840 by 2160");
 press(VK_F8);redraw();capture(L"export-done",true);
 checkThat(app.ui.page==Page::Recording&&app.savedSeconds>63.9&&app.savedSeconds<64&&c.filmExact,"Completed export available for playback");
}
// Run the shipping elapsed-time loop, including Present, input and encoder
// backpressure. The deterministic tests exercise exact frames separately.
void Audit::recordLive(){
 auto& c=app.cfg;auto& film=app.film;
 for(int size:{2560,3840}){
    c={};c.sync=false;c.res=size;c.filmSound=true;
    c.filmHUD=size==2560;
    app.reset(true);app.active=true;app.steer=true;app.ui.open(Page::None);
    app.frameTick(.016,wallTime());app.g.waitGPU();
    press(VK_F9);
    const double length=size==2560?10:6;
    double start=seconds(),last=start,hold=0,pausedFor=0;
    bool paused=false,resumed=false,switched=false;
    int count=0;double frozen=-1;
    while(film.alive&&!film.stopping&&app.movieTime<length&&seconds()-start<length+12){
       double now=seconds(),delta=now-last;last=now;
       if(app.movieTime>=1.4&&!paused){
          paused=true;hold=now;frozen=app.movieTime;
          SendMessageW(app.hwnd,WM_SYSKEYDOWN,VK_F10,0);SendMessageW(app.hwnd,WM_SYSKEYUP,VK_F10,0);
       }
       if(paused&&!resumed&&now-hold>=1.1){
          checkThat(app.moviePaused&&app.movieTime==frozen,"Live F10 pause excludes elapsed time");
          press(VK_F10);resumed=true;pausedFor=now-hold;
       }
       if(!switched&&app.movieTime>length*.53){press('V');switched=true;}
       app.key['D']=app.movieTime>.22&&app.movieTime<1.27;
       app.player.yaw=.158f*sinf(float(app.movieTime)*1.03f);
       app.player.pitch=.157f+.041f*sinf(float(app.movieTime)*1.762f);
       app.guardedFrame([&]{app.frameTick(delta,wallTime());});++count;
    }
    auto end=seconds();
    if(film.alive&&!film.stopping)press(VK_F9);
    app.finishMovie(true);
    report<<std::fixed<<std::setprecision(5)<<"LIVE "<<size<<" render_frames "<<count<<" wall_s "<<end-start
       <<" paused_s "<<pausedFor<<" movie_s "<<app.movieTime<<" submitted "<<film.queued<<" busy "<<film.dropped
       <<" render_fps "<<count/(end-start)<<" stored_fps "<<film.queued/max(.01,app.movieTime)
       <<" finalize_s "<<seconds()-end<<"\n";
    report<<utf8(app.lastMovie.wstring())<<" "<<film.error<<"\n";
    checkThat(paused&&resumed&&switched&&app.movieTime>=length&&c.res==size&&
       !film.failed&&app.savedMovie==app.lastMovie&&fs::file_size(app.savedMovie)>500000&&
       film.queued>0&&app.recoveries==0,"Live F9 recording survives movement, F10, view change and saves on stop");
 }
}
