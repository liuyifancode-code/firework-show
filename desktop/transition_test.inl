// Observe the real source queue independently of the sky particles which
// must finish their flight when a player chooses a soft stop.
void Audit::transitions(){
 auto empty=[](const fx::Engine& w){
    return w.stars.empty()&&w.glows.empty()&&w.jets.empty()&&w.puffs.empty()&&w.future.empty()
       &&w.platforms.empty()&&w.trace.empty()&&w.wandUntil<=w.now;
 };
 auto streams=[](const fx::Engine& w){
    auto q=w.future;int n=0;
    while(!q.empty()){n+=q.top().stream?1:0;q.pop();}
    return n;
 };
 auto& c=app.cfg;auto& w=app.fireworks;auto& show=app.show;
 app.leaveNear();app.ui.open(Page::None);c={};c.sync=false;c.visitors=false;
 app.active=app.steer=true;app.reset(false);
 constexpr int programmes=int(std::size(modes));
 for(int old=0;old<programmes;old++)for(int current=0;current<programmes;current++){
    c.program=old;app.play(true);
    // Exercise the finale as well as the head of a score.
    float t=old==7?44.15f:old==5?106.1f:old==6?91.11f:old==parkShow?26.72f:4.18f;
    for(int j=0;j<int(t*10);j++)show.step(w,app.director,.1,0);
    bool active=show.running&&!empty(w);auto count=w.shots;
    c.program=current;app.play(true);
    bool flushed=empty(w)&&app.mix.voices.empty()&&show.running&&!show.scheduled&&show.index==0&&show.score.program==current;
    show.step(w,app.director,.015,0);
    checkThat(active&&flushed&&show.index==1&&w.shots>count,
          "Source, secondary, light, sound and scheduling reset "+std::to_string(old)+" -> "+std::to_string(current));
 }
 for(int i=0;i<placeCount;i++){
    app.leaveNear();app.stop(true);c.scene=i;app.reset(true);
    bool opening=show.running&&show.opening&&!empty(w);
    press('N');auto shots=w.shots;
    show.step(w,app.director,90,wallTime()+90);
    bool nearKeepsOpening=show.running&&show.opening&&app.close.active&&w.shots>=shots;
    press('N');c.program=7;c.delay=2;app.play();
    bool alarm=show.scheduled;
    press('N');
    bool scheduledWhileNear=show.scheduled;
    checkThat(opening&&nearKeepsOpening&&alarm&&scheduledWhileNear&&app.close.active,
          "Near mode leaves opening and scheduled remote programmes independent "+utf8(places[i]));
    press('N');c.delay=0;app.play();show.step(w,app.director,.6,0);
    press('N');shots=w.shots;show.step(w,app.director,90,wallTime()+90);
    checkThat(!show.running&&!show.scheduled&&app.close.active&&w.shots>shots,
      "A new remote programme replaces the previous one without closing near mode "+utf8(places[i]));
    press('N');c.program=4;c.list={{E_liuyang,{3}},{E_chrys}};app.play();
    show.step(w,app.director,1.7,0);
    auto queued=streams(w);
    bool hadRemote=!w.stars.empty()||!w.future.empty();
    press(VK_RETURN);
    auto then=w.now;shots=w.shots;
    bool halted=!show.running&&!show.scheduled&&streams(w)==0;
    int launches=0;double tail=0;
    for(int j=0;j<270;j++){
       auto before=w.now;show.step(w,app.director,.1,0);
       for(auto& s:w.stars)if(s.born>before&&s.p.y<2&&s.speed.y>5&&s.path==fx::Launch)launches++;
       if(!w.stars.empty())tail=w.now-then;
    }
    report<<"Silver opening streams "<<queued<<" had remote "<<hadRemote<<" new lifts "<<launches<<" last visible stars "<<tail<<" s\n";
    checkThat(queued>0&&hadRemote&&halted&&!launches&&w.shots==shots&&empty(w),"Enter stops the previous remote programme "+utf8(places[i]));
    app.play();show.step(w,app.director,1.7,0);shots=w.shots;
    c.select(E_peony);c.style=0;app.emit();show.step(w,app.director,25,0);
    checkThat(!show.running&&w.shots==shots+1&&empty(w),"A manual remote peony replaces the score "+utf8(places[i]));
    app.play();show.step(w,app.director,1.7,0);press(VK_DELETE);
    checkThat(empty(w)&&!show.running&&!show.scheduled&&app.mix.voices.empty(),"Clear removes the entire queue "+utf8(places[i]));
 }
 // Reproduce both manual hand-off paths with the live keyboard handler,
 // including the case where a player left an unlit parcel before firing
 // a separate, manual, remote effect.
 c.scene=hetouScene;c.program=4;c.delay=0;
 for(auto id:{E_tree,E_wish})for(int mode=0;mode<3;mode++){
    c.list={{id,{3}}};app.reset(false);app.play();
    show.step(w,app.director,.79,wallTime());
    bool source=show.running&&show.index==1;
    if(mode==0)press(VK_RETURN);
    if(mode==1){c.select(E_peony);c.style=0;interact();}
    if(mode==2)press('N');
    auto cut=w.now;
    int starts=0;double latest=0;
    for(int k=0;k<150;k++){
       double prior=w.now;show.step(w,app.director,.1,wallTime());
       for(auto& star:w.stars)if(star.born>prior&&star.path==fx::Launch&&star.p.y<2&&star.speed.y>5){
          ++starts;latest=star.born-cut;
       }
    }
    report<<"Playlist handoff "<<utf8(items[id].name)<<" "<<(mode==0?"Enter":mode==1?"Mouse":"N")<<" post-stop lifts "<<starts<<" last delay "<<latest<<"\n";
    bool ended=mode==2?show.running&&app.close.active&&starts>0:!show.running&&!show.scheduled;
    checkThat(source&&ended,"Remote and near hand-off mode "+std::to_string(id)+" / "+std::to_string(mode));
 }
 app.reset(false);c.select(E_chrys);press('N');interact();
 bool parcel=app.close.any();press('N');c.select(E_liuyang);c.style=3;interact();w.step(.87);
 int previous=streams(w);press('N');int after=streams(w);
 report<<"N re-entry with unlit parcel "<<parcel<<" remote manual streams before "<<previous<<" after "<<after<<"\n";
 checkThat(parcel&&previous>0&&after==previous&&app.close.active&&app.close.any()&&!app.show.running,"N re-entry preserves an existing box while the remote shot runs");
 press(VK_DELETE);checkThat(empty(w)&&!app.close.any(),"Delete also clears both manual sources");
 // Multiple local parcels are independent of the remote score and each other.
 app.stop(true);c.scene=hetouScene;c.select(E_chrys);c.style=0;app.reset(false);press('N');show.step(w,app.director,.2,wallTime());
 auto wait=[&](int n){for(int j=0;j<n;j++)app.step(1.f/30,wallTime());};
 interact();wait(3);
 movement('D',.82f);interact();wait(3);
 checkThat(app.close.boxes.size()==2&&len(app.close.boxes[0].at-app.close.boxes[1].at)>.01f&&
    !app.show.running&&app.close.active,"Two nearby parcels can be placed without a remote programme");
 if(app.close.boxes.size()>=2){
    for(auto& b:app.close.boxes){
       app.player.feet={b.at.x,Walker::floor(c.scene,b.at),b.at.z-1.f};
       app.player.yaw=0;app.player.pitch=-.718f;app.syncCamera(0);app.inspectPlacement();
       primary(true);wait(40);primary(false);wait(3);
    }
    checkThat(std::all_of(app.close.boxes.begin(),app.close.boxes.end(),[](const Parcel& b){return b.lit();}),
      "Multiple nearby parcels can be lit in the same near session");
 }
 press('N');c.program=4;c.list={{E_liuyang,{3}}};app.play();wait(3);
 checkThat(app.close.any()&&app.show.running,"Remote programme starts while nearby parcels remain");
 app.stop(true);
 app.leaveNear();app.stop(true);
 // Record low-origin lift trajectories after a soft stop. Do not confuse
 // secondary effects born high in the air with fresh launches on the bank.
 Lens camera;int samples=0,lifts=0,exceptions=0;
 for(int i=0;i<FX_COUNT;i++)for(int style=0;style<4;style++){
    bool drained=true;
    for(double cut:{.12,.79,1.53,2.09,4.08}){
       fx::Engine e;e.silent=true;e.design=style;e.launch(i,camera,.5f,.315f,1);e.step(cut);e.stopSources();
       int raised=0;double last=0;
       for(int m=0;m<150&&!empty(e);m++){
          auto prior=e.now;e.step(.2);
          for(auto& s:e.stars)if(s.born>prior&&s.p.y<2&&s.speed.y>5&&
             (s.path==fx::Launch||s.path==fx::Step||s.path==fx::Spiral)){
             ++raised;last=s.born-cut;
          }
       }
       drained&=empty(e);samples++;
       if(raised){
          report<<"OBSERVE post-stop root "<<utf8(items[i].name)<<" style "<<style<<" cutoff "<<cut
                <<" count "<<raised<<" last delay "<<last<<"\n";
          exceptions++;lifts+=raised;
       }
    }
    checkThat(drained,"Soft stop drains before 30s "+utf8(items[i].name)+" variant "+std::to_string(style));
 }
 report<<"Stops "<<samples<<" late-root cases "<<exceptions<<" trajectories "<<lifts<<"\n";probes+=samples;
 app.stop(true);
}
