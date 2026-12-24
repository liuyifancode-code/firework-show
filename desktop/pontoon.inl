// A small floating stage below close-range displays. Modelled in metres in the same pass as the actors.
void Engine::platform(const Platform& stage,Frame& f)const{
 const auto& a=stage.zone;auto id=stage.family;
 auto& g=f.actors;
 float r=id==E_cold?38.f:id==E_square?11.14f:id==E_curtain?65.5f:id==E_dragon?25.1f:
      id==E_roll?13.1f:id==E_bless?13.7f:id>=E_cracker&&id<=E_dragon?10.78f:1.73f;
 float d=id==E_roll?9.f:id==E_cold?3.1f:1.33f;
 float angle=atan2f(a.front.x,a.front.z);
 V base=a.base-Y*.266f+Y*(.023f*cosf(float(now)*1.541f+a.p.x));
 Surface dark{V{.042f,.069f,.112f},0,.27f,.28f},trim{V{.34f,.223f,.111f},0,.67f,.295f},top{V{.47f,.451f,.424f},1,.32f,.436f};
 Surface signal{V{.96f,.462f,.153f},0,.14f,.22f,2.18f};
 g.box(base-Y*.19f,{2*r*a.k,.621f,2*d*a.k},dark,angle);
 g.box(base+Y*.127f,{2*r*a.k+.043f,.099f,2*d*a.k+.023f},top,angle,2);
 for(float sign:{-1.f,1.f}){
    V p=base+a.vec((r-.15f)*sign,0,-d);
    g.box(p+Y*.082f,{.155f,.049f,.139f},signal,angle);
    f.star(p+Y*.14f,.217f,Gold,.94f);
    if(id==E_curtain){
       auto high=p+Y*(a.k*54.f);
       g.pole(p,high,.161f,trim,8);
    }
 }
 if(id==E_curtain)g.rope(base+a.vec(-r,54,-d),base+a.vec(r,54,-d),-1.9f*a.k,.14f,trim);
 int count=id==E_cold?9:id==E_square?4:1;
 if(id<E_cracker||id==E_cold){
    for(int i=0;i<count;i++){
       V p=base+a.vec((i-.5f*(count-1))*(id==E_cold?8.8f:5.14f),0,0);
       g.box(p+Y*.235f,{.328f,.184f,.327f},dark,angle);
       g.box(p+Y*.301f,{.332f,.04f,.33f},trim,angle);
    }
 }
}
