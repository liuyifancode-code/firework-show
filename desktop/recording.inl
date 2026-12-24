// Only the game's render target is read. No desktop pixels, microphone or system audio.
bool Game::enoughSpace(bool notify){
 std::error_code ec;
 auto stat=fs::space(outputPath(),ec);
 if(ec)return true;
 unsigned long long mb=stat.available/(1024*1024);
 if(mb<(notify?128:64)){
    if(notify)ui.notify(L"相册可用空间不足 128 MB，请先腾出空间",4.13f);
    return false;
 }
 return true;
}
void Game::toggleMovie(){
 if(movieCountdown>0){
    movieCountdown=0;autoShow=false;recordNote=L"已取消录制倒计时";guidanceUntil=elapsed+1.9;
    return;
 }
 if(film.alive){
    if(film.stopping){ui.notify(L"正在保存录像，请稍候");return;}
    finishMovie();return;
 }
 if(feedback)endMovieFeedback();
 armMovie(false);
}
void Game::armMovie(bool launchShow){
 if(capturing()||!enoughSpace(true))return;
 if(launchShow){
    if(cfg.program==4&&cfg.list.empty()){ui.notify(L"先在节目里加入烟花");return;}
 }
 autoShow=launchShow;
 moviePaused=false;movieTime=0;movieTail=-1;movieLength=cfg.filmLength;
 recordHUD=cfg.filmHUD;recordNote.clear();guidanceUntil=0;ui.toastUntil=0;
 ui.open(Page::None);
 steer=true;resumeClick=false;
 movieCountdown=cfg.filmDelay;
 if(movieCountdown<=0)beginMovie();
}
void Game::beginMovie(){
 movieCountdown=0;diskCheck=1.5;movieTime=0;
 g.filmWidth=cfg.res;
 lastMovie=uniqueCapture(L".mp4");
 film.start(lastMovie,g.filmWidth,g.filmWidth*9/16,0,cfg.filmSound,true);
 feedback=true;
 if(film.failed){endMovieFeedback();return;}
 if(autoShow){
    if(cfg.filmExact)speaker.halt();
    play(true);ui.toastUntil=0;
 }
 logLine(fmt(L"开始录制 %d × %d  HUD=%d  声音=%d  时长上限=%d  ",film.width,film.height,int(recordHUD),int(film.audioEnabled),movieLength)+lastMovie.filename().wstring());
}
void Game::tickMovie(float dt){
 if(movieCountdown>0){
    movieCountdown-=dt;
    if(movieCountdown<=.00001)beginMovie();
 }
 if(feedback&&!film.alive)endMovieFeedback();
}
void Game::pauseMovie(){
 if(!film.alive||film.stopping)return;
 moviePaused=!moviePaused;
 if(ui.page==Page::Recording)ui.open(Page::None);
}
void Game::flushMovie(bool wait){
 while(g.moviePending&&film.alive&&!film.stopping){
    double stamp=0;vector<uint8_t> pixels;
    if(!g.downloadMovie(wait,pixels,stamp))break;
    film.submit(std::move(pixels),stamp);
 }
}
void Game::finishMovie(bool wait){
 movieCountdown=0;autoShow=false;moviePaused=false;
 // Drain at most three outstanding copies on stop. If the GPU is gone,
 // still let the encoder finalize all frames already in system memory.
 try{flushMovie(true);}catch(const std::exception& e){
    logLine(L"无法取回最后的录像帧  "+widen(e.what()));film.dropped+=g.moviePending;
 }
 film.finish(wait);
 g.filmWidth=0;g.clearFilmPlane();
 if(wait&&feedback)endMovieFeedback();
}
void Game::endMovieFeedback(){
 if(!feedback||film.alive)return;
 feedback=false;film.finish(true);
 g.filmWidth=0;g.clearFilmPlane();autoShow=false;moviePaused=false;
 std::error_code ec;
 auto size=fs::file_size(lastMovie,ec);
 if(film.failed||!film.queued||ec||!size){
    logLine(L"录像未保存 "+widen(film.error));
    recordNote=film.error.find("Foundation")!=string::npos?L"系统缺少媒体功能，无法录制 MP4":
               !film.queued?L"未录到有效画面，请重新录制":L"录像写入失败，请检查相册空间或改用 2K";
    guidanceUntil=elapsed+5;
    if(ui.page==Page::Recording)ui.notify(recordNote,5);
 }else{
    logLine(fmt(L"录像已写入  %llu 帧  队列拥塞 %llu 次  ",film.queued,film.dropped)+lastMovie.wstring());
    savedMovie=lastMovie;savedSeconds=movieTime;savedSize=size;
    recordNote=L"录像已保存  ·  按 F8 回看或打开相册";
    if(film.dropped>0||movieTime>3&&film.queued<movieTime*26)recordNote=L"录像已保存，帧率偏低。录节目可选逐帧导出。";
    if(ui.page==Page::Recording)ui.notify(recordNote,3.1f);
    guidanceUntil=elapsed+3.86;
 }
}
void Game::recordSound(double dt){
 bool writing=film.alive&&!film.stopping&&!moviePaused;
 if(writing&&(film.width!=g.hdr.w||film.height!=g.hdr.h)){
    finishMovie();writing=false;ui.notify(L"画面尺寸变化，正在保存已录部分",2);
 }
 soundClock+=dt*Mixer::rate;
 int n=min(48000,int(soundClock));
 soundClock-=n;
 mix.mix(pcm,n,cfg.volume,paused);
 if(!testing&&cfg.sound&&!paused&&!exporting())speaker.play(pcm);
 if(film.alive&&!film.stopping)flushMovie();
 if(writing){
    if(film.audioEnabled){
       int limit=movieLength?max(0,int(llround((movieLength-movieTime)*Mixer::rate))):n;
       film.pendingAudio.insert(film.pendingAudio.end(),pcm.begin(),pcm.begin()+2*min(n,limit));
    }
    if(film.needsFrame(movieTime,g.moviePending)){
       if(recordHUD)ui.paintRecording(*this);
       if(g.moviePending==g.reads.size())flushMovie(true);
       g.enqueueMovie(movieTime);
    }
    movieTime+=dt;
    bool end=movieLength>0&&movieTime+.000001>=movieLength;
    if(autoShow&&!show.running&&!show.scheduled){
       if(movieTail<0)movieTail=movieTime+1.93;
       end|=movieTime>=movieTail;
    }
    if(movieTime>=diskCheck){
       diskCheck=movieTime+1.5;
       if(!enoughSpace(false)){end=true;ui.notify(L"相册空间将满，正在保存录像",3.7f);}
    }
    if(end)finishMovie();
 }
 if(feedback&&!film.alive)endMovieFeedback();
}
