// Keep falling sparks on the surface, including steps and curved bridges.
namespace {
float emberFloor(int scene,V p){
    float x=fabsf(p.x);
    switch(scene){
       case 0: if(x>38||p.z>12.36f||(p.z>9.54f&&x>2.75f))return .0f;break;
       case 1: if(x>9.1f||p.z>8.51f)return .0f;break;
       case hetouScene: if(!hetou::dry(p))return .0f;break;
       case parkScene: if(!gardens::dry(p))return .0f;break;
       case 4: if(x>bank::edge||p.z>bank::jetty||(p.z>bank::rim&&x>bank::half))return .0f;break;
       default: if(x>5.03f||p.z>9.26f||(p.z>-5.4f&&x>2.42f))return .0f;
    }
    return Walker::floor(scene,p)+.009f;
}
}
void Game::emberContacts(float dt){
    auto& w=fireworks;
    if(dt<=0)return;
    for(auto& s:w.stars){
       if(!s.hot||s.landed<=s.life)continue;
       float elapsed=float(w.now-s.born);
       float previous=max(.0f,elapsed-dt),age=min(s.life,elapsed);
       if(age<=previous)continue;
       V p=s.position(age,w.wind);
       if(p.y<=(cfg.scene==hetouScene?8.06f:cfg.scene==parkScene?4.72f:1.50f)){
          float height=emberFloor(cfg.scene,p);
          if(p.y<=height){
             float a=previous,b=age;
             for(int j=0;j<7;j++){
                float t=(a+b)*.5f;
                V x=s.position(t,w.wind);
                if(x.y>emberFloor(cfg.scene,x))a=t;else b=t;
             }
             s.ground=s.position(b,w.wind);
             s.ground.y=emberFloor(cfg.scene,s.ground);
             s.landed=b;
          }
       }
    }
}
