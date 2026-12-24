// Moving the observer must never reset an in-progress recording, the
// pyrotechnic clock, a scheduled programme or already placed parcels.
V Game::spawnPoint()const{
 V p{cfg.scene==parkScene?-1.501f:0.f,0,2.83f};
 p.y=Walker::floor(cfg.scene,p);
 return p;
}
void Game::arrive(V target,float yaw,float pitch){
 releasePointer();std::fill(std::begin(key),std::end(key),false);
 ui.open(Page::None);ui.hidden=false;
 aboard=false;homeDock=0;sailTime=0;
 close.release();close.fallBack=0;close.lean=0;close.nearest=0;close.valid=false;
 orbitHeld=false;zoomBlend=0;steer=true;resumeClick=false;
 cfg.view=0;unpause();
 player.reset(cfg.scene);lastSteps=0;
 player.feet=target;player.facing=player.yaw=yaw;player.pitch=pitch;
 // An occupied home point is possible after the player has left a box
 // there. Search on the same walkable surface, inside the parapets.
 auto clear=[&](V p){
    V q=Walker::allowed(cfg.scene,target,p);
    if(len(q-p)>.06f||fabsf(q.y-target.y)>.35f)return false;
    if(cfg.scene==hetouScene&&!hetou::walkable(q))return false;
    for(const auto& b:close.boxes)if(len(q-b.at)<b.width()+.55f)return false;
    player.feet=q;return true;
 };
 bool found=clear(target);
 for(int i=1;!found&&i<=12;i++){
    for(int j=0;!found&&j<i*8;j++){
       V q=target+polar(tau*j/(i*8))*(.48f*i);
       q.y=Walker::floor(cfg.scene,q);found=clear(q);
    }
 }
 syncCamera(0);inspectPlacement();updatePointer();title();
}
void Game::unstuck(){
 arrive(spawnPoint(),0,close.active?-.718f:cfg.scene==parkScene?gardens::frontAngle:cfg.scene==hetouScene?.107f:.139f);
 ui.notify(wstring(L"已脱离卡死  ·  回到")+places[cfg.scene]+L"起点",2.3f);
}
void Game::visit(int index){
 if(cfg.scene!=hetouScene||unsigned(index)>=std::size(hetou::stops))return;
 auto& stop=hetou::stops[index];V p{stop.x,0,stop.z};
 p.y=hetou::floorAt(p);
 leaveNear();arrive(p,stop.yaw,stop.pitch);
 ui.notify(wstring(stop.name)+L"  ·  "+(atDock()>=0?L"左键或 U 乘船":stop.note));
}
int Game::atDock()const{
 if(cfg.scene!=hetouScene||cfg.view||aboard||player.airborne)return -1;
 const auto& p=player.feet;
 return p.x>=-20.f&&p.x< -14.3f?hetou::quay(p.z,.54f):-1;
}
void Game::board(){
 if(cfg.scene!=hetouScene)return;
 if(aboard){
    int dock=hetou::nearestDock(player.feet.z);
    arrive(hetou::landing(dock),-pi*.5f,.07f);
    ui.notify(L"已回到最近的码头  ·  向前走进老街");return;
 }
 auto dock=atDock();
 if(dock<0){ui.notify(L"在西岸码头上船  ·  按 L 查看导览");return;}
 leaveNear();arrive(hetou::landing(dock),0,.122f);
 aboard=true;homeDock=dock;
 auto boat=hetou::tour(dock,sailTime,float(animateAt));
 player.feet=boat.p+Z*2.74f;player.facing=boat.yaw;
 syncCamera(0);
 mix.queue({Sound::Chime,player.feet,.37f,.87f});
 ui.notify(L"画舫夜游  ·  鼠标环顾，按 U 回到最近的码头",3.5f);
}
