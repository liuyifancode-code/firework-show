// Quality changes are temporary. Remember the last manual choice for the
// next launch, and never resize the capture in progress (including pauses).
void Game::lowerQuality(bool minimum){
 if(cfg.res>2560){
    if(!requestedRes)requestedRes=cfg.res;
    cfg.res=2560;title();
    if(!minimum)return;
 }
 if(cfg.quality>0){
    if(requestedQuality<0)requestedQuality=cfg.quality;
    cfg.quality=minimum?0:cfg.quality-1;
 }
}
void Game::adjustQuality(double dt){
 if(!cfg.autoQuality||!active||minimized||paused||capturing()||snapshot||
    ui.page!=Page::None||dt<=0||dt>.5||resizeW||resizeH||
    (cfg.res==2560&&cfg.quality==0)){
    qualityGrace();return;
 }
 if(qualityHold>0){qualityHold-=dt;return;}
 qualityPeriod+=dt;++qualityFrames;
 if(qualityPeriod<1)return;
 double rate=qualityFrames/qualityPeriod;
 // One expensive frame, a scene transition or a background tab should not
 // lower the player's settings. Require four consecutive slow seconds.
 if(rate<24)slowPeriod+=qualityPeriod;
 else slowPeriod=0;
 qualityPeriod=0;qualityFrames=0;
 if(slowPeriod<4)return;
 bool size=cfg.res>2560;
 lowerQuality();qualityGrace(5);
 ui.notify(size?L"持续低帧，已临时切至 2K。按 O 可调整自动稳帧。":
                L"已临时调低反射和阴影精度，保留 2K。按 O 可调整。",5);
 logLine(fmt(L"自动稳帧  %.1f FPS  当前分辨率 %d  画质档位 %d",rate,cfg.res,cfg.quality));
}
void Game::initGraphics(bool useWarp){
 try{
    g.init(hwnd,useWarp);
    g.load(cfg.scene);
 }catch(const std::exception& e){
    if(useWarp||testing)throw;
    logLine(L"硬件初始化失败，尝试软件渲染  "+widen(e.what()));
    g.releaseDevice();g.init(hwnd,true);g.load(cfg.scene);
 }
 if(g.warp){
    lowerQuality(true);
    ui.notify(L"已切换 2K 软件渲染。建议更新显卡驱动。",8);
 }
}
void Game::recoverGraphics(const std::exception& error){
 double now=seconds();
 if(now-lastFault>30)faultStreak=0;
 lastFault=now;++faultStreak;recoveryPending=false;
 HRESULT removed=g.device?g.device->GetDeviceRemovedReason():S_OK;
 logLine(fmt(L"绘制异常 #%d  设备状态 0x%08X  ",faultStreak,unsigned(removed))+widen(error.what()));
 close.release();releasePointer();speaker.halt();
 std::fill(std::begin(key),std::end(key),false);
 const bool hadMovie=film.alive||feedback;
 finishMovie(true);
 // Avoid a new render loop if one frame fails repeatedly, even on WARP.
 if(faultStreak>3)throw std::runtime_error("Repeated rendering errors. Update the graphics driver and restart the game.");
 ready=false;
 auto* native=dynamic_cast<const NativeError*>(&error);
 bool pressure=native&&native->code==E_OUTOFMEMORY;
 int first=g.warp?2:pressure||faultStreak==2?1:faultStreak>=3?2:0;
 string failure=error.what();
 for(int attempt=first;attempt<3;++attempt){
    try{
       ui.fonts.clear();ui.hits.clear();
       g.releaseDevice();
       if(attempt>=1)lowerQuality(true);
       g.init(hwnd,attempt==2);
       if(g.warp)lowerQuality(true);
       g.load(cfg.scene);
       resizeW=resizeH=0;syncCamera(0);
       // Keep simulated time, program, player, HUD, sparks and burning fuses.
       // Reuse the last complete CPU frame. A retry never replays a launch.
       ui.notify(g.warp?L"显卡暂不可用，已切至 2K 软件渲染。":
                 attempt?L"画面已恢复，暂用 2K 低负载设置。":
                 L"画面已恢复，可以继续游玩。",4.6f);
       draw(true,true);
       ready=true;recoveries++;qualityGrace(5);reported=0;sinceReport=0;
       if(hadMovie&&film.queued&&!film.failed){
          recordNote=L"录制中断，已保存中断前的片段。按 F9 重新录制。";
          guidanceUntil=elapsed+6;
       }
       title();logLine(fmt(L"画面重建成功  第 %d 次  ",recoveries)+g.adapter);
       return;
    }catch(const std::exception& e){
       failure=e.what();logLine(L"画面重建尝试失败  "+widen(failure));
    }
 }
 throw std::runtime_error("Unable to restore graphics hardware or software rendering: "+failure);
}
