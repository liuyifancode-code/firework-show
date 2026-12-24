// Daily visitors follow the actual walkable levels. Continuous routes include
// the four bridges, both long banks and the market behind the gate.
namespace hetou {
struct Guest { V feet;float heading,gait,pace;int id; };
inline Guest stroll(int id,float time){
 float u=unit(7122+id*13),v=unit(5466+id),w=unit(73+id*19);
 float speed=.73f+.859f*w,phase=time*speed,heading=0,pace=.84f;
 V p{};
 if(id<192){
    float side=id%2?1.f:-1.f;
    float lane=21.3f+5.48f*v;
    float z=13.f+floorf(id/12.f)*29.14f;
    // A pause at the stalls, followed by a turn back down the pavement.
    float d=fmodf(phase+u*69,69.f);
    bool home=d>34.5f;float local=home?d-34.5f:d;
    heading=home?pi:0;
    float turn=smooth(29,31,local)*(1-smooth(32.1f,34.5f,local));
    heading=lerp(heading,side>0?pi*.5f:home?pi*1.5f:-pi*.5f,turn);
    pace*=1-smooth(28,29.5f,local);
    p={side*lane,paving,z+(home?max(0.f,29-local):min(29.f,local))};
 }else if(id<232){
    int j=(id-192)/10;
    float offset=(id%2==0?1.153f:-1.183f)+(v-.5f)*.81f;
    float d=fmodf(phase+((id%10)+u*.63f)*9.48f,94.f);
    bool back=d>=47;
    p={23.5f-fabsf(d-47),0,bridges[j]+offset};
    heading=(back?-1.f:1.f)*pi*.5f;
 }else if(id<268){
    float z=-29+34*u;
    float d=fmodf(phase+(id%9)*7.8f,74.f);
    p={18.5f-fabsf(d-37),paving,z};
    if(fabsf(z-gateZ)<1.4f)p.z=gateZ+1.53f;
    heading=(d>37?-1.f:1.f)*pi*.5f;
 }else if(id<292){
    float side=id%2==0?-1.f:1.f;
    float d=fmodf(phase+u*63.f,63.f);
    p={side*(8.f+v*11.67f),paving,-26+31.5f-fabsf(d-31.5f)};
    if(fabsf(fabsf(p.x)-gatePost[1])<1.25f)p.x=side*14.51f;
    heading=d>31.5f?pi:0;
 }else{
    // Visitors watching the molten flower display, looking over a bridge
    // railing or waiting near a pier. They turn their heads as the boats pass.
    int j=id-292;
    if(j<24){
       float side=j%2==0?1.f:-1.f;
       p={side*(20.77f+.97f*v),0,stageZ+((j/2)-5.5f)*1.32f+(u-.5f)*.44f};
       heading=-side*pi*.5f+(v-.5f)*.57f;
    }else if(j<48){
       float s=j%2?1.f:-1.f;
       p={s*(3.83f+v*10.123f),0,bridges[(j-24)/6]+(j%3?.994f:-1.054f)*2.27f};
       heading=j%3?0:pi;
    }else if(j<64){
       float s=j%2?1.f:-1.f;
       p={s*(6.21f+(j-48)/2*1.41f+u*.66f),0,5.89f+1.03f*v};
       heading=-s*.371f;
    }else if(j<79){
       p={-18.2f-2.45f*v,0,quays[(j-64)/5]+(j%5-2)*1.03f};
       heading=pi*.5f;
    }else{
       p={(j%2?1:-1)*(19.76f+12.53f*v),0,north-1.07f-3.61f*u};
       heading=-.23f;
    }
    pace=0;
 }
 p.y=floorAt(p);
 return {p,heading,phase*4.67f+v*42,pace,id};
}
void crowd(Frame& f,const Settings& cfg,const Walker& self,const vector<Parcel>* parcels){
 auto& g=f.actors;
 const Lens& eye=self.camera;
 const float night=1-.9f*daylight(cfg.minute/60.f);
 std::array<Guest,388> guests;
 int count=0;
 for(int i=0;i<int(guests.size());i++){
    auto person=stroll(i,self.clock);auto& p=person.feet;
    V v=p-eye.eye;
    float ahead=dot(v,eye.dir());
    if(dot(v,v)>161*161||ahead< -3.1f)continue;
    float dx=fabsf(dot(v,eye.right())),dy=fabsf(dot(v,eye.up()));
    if(dx>ahead*eye.tangent()*eye.aspect+4||dy>ahead*eye.tangent()+4)continue;
    if(!walkable(p))continue;
    V shift=p-self.feet;shift.y=0;
    float dist=len(shift);
    if(dist<1.31f){
       V dodge=p+(dist<.01f?X:norm(shift))*(1.31f-dist);
       if(walkable(dodge))p=dodge;
    }
    // Deflect the walking line continuously to one side of a box instead
    // of teleporting a pedestrian through the parcel when the centre is crossed.
    bool blocked=false;
    if(parcels){
       V tangent=yawed(Z,person.heading),side=yawed(X,person.heading);
       for(auto& box:*parcels){
          float gap=box.width()+(box.lit()?1.14f:.632f);
          V d=p-box.at;
          float ahead=dot(d,tangent),across=dot(d,side);
          if(fabsf(across)>=gap||fabsf(ahead)>=gap*2.4f)continue;
          float lane=across<0?-gap:gap;
          float u=smooth(2.4f*gap,.21f*gap,fabsf(ahead));
          V avoid=p+side*((lane-across)*u);
          if(!walkable(avoid))avoid=p-side*((lane+across)*u);
          if(walkable(avoid))p=avoid;
       }
       for(auto& box:*parcels){
          V d=box.at-p;d.y=0;
          if(len(d)<box.width()+.46f){blocked=true;break;}
       }
    }
    if(blocked||len(p+Y*1.48f-eye.eye)<1.27f)continue;
    V arm=eye.eye-self.feet-Y*1.47f;
    V segment=self.feet+Y*1.47f+arm*sat(dot(arm,p+Y*1.48f-self.feet-Y*1.47f)/max(.001f,dot(arm,arm)));
    if(len(p+Y*1.48f-segment)<.73f)continue;
    bool crowded=false;
    for(int j=0;j<count;j++){
       V d=guests[j].feet-p;
       if(dot(d,d)<.456f){crowded=true;break;}
    }
    if(crowded)continue;
    p.y=floorAt(p);guests[count++]=person;
 }
 auto distance=[&](const Guest& a){V v=eye.eye-a.feet;return dot(v,v);};
 std::sort(guests.begin(),guests.begin()+count,[&](const Guest& a,const Guest& b){return distance(a)<distance(b);});
 int actors=0;
 for(int j=0;j<count;j++){
    auto& a=guests[j];float d=distance(a);
    bool nearby=d<19*19&&actors<(cfg.quality==0?3:5);
    float gait=a.gait,angle=a.heading,walk=a.pace;
    int id=a.id;
    float size=(id%12==0?.764f:.914f)+.139f*unit(id+811);
    V p=a.feet,front=yawed(Z,angle),side=yawed(X,angle),hand;
    Surface coat=guestCoat(id+1);
    bool lantern=id%3==0,phone=id>=292&&id%2;
    if(nearby){
       Body visitor{g,p,.32f*sinf(id+self.clock*.671f),angle,self.clock+id,gait,walk,0,1+id,false};
       visitor.scale=size;visitor.wind=cfg.wind;visitor.scene=hetouScene;
       visitor.inclination=(phone?.23f:walk?.036f:.114f)+.088f*cosf(self.clock*.734f+id);
       hand=visitor.build(lantern||phone);f.feet[1+actors++]={p,.83f};
    }else{
       auto q=[&](float x,float y,float z){return p+(side*x+Y*y+front*z)*size;};
       int n=d>1600?4:7;
       float b=-.038f*walk*cosf(gait*2);
       Surface dark{{.026f,.029f,.052f},13,.12f,.529f};
       for(float k:{-1.f,1.f}){
          float u=cosf(gait)*k*walk;
          auto knee=q(.118f*k,.466f,.167f*u+.081f);
          auto ankle=q(.116f*k,.095f+.132f*walk*max(.0f,sinf(gait)*k),.35f*u);
          g.pole(ankle,knee,.073f*size,dark,n,.079f*size);
          g.pole(knee,q(.108f*k,.83f+b,0),.089f*size,dark,n,.092f*size);
          g.box(ankle+front*.043f,{.152f*size,.117f*size,.26f*size},dark,angle);
          bool carrying=k>0&&(lantern||phone);
          auto elbow=q(.281f*k,1.122f+b,carrying?.24f:-.159f*u);
          auto palm=q(.294f*k,(carrying?1.31f:.899f)+b,carrying?.464f:.079f-.29f*u);
          g.pole(q(.177f*k,1.347f+b,0),elbow,.101f*size,coat,n,.077f*size);
          g.pole(elbow,palm,.082f*size,coat,n,.059f*size);
          if(k>0)hand=palm;
       }
       g.pole(q(0,.673f+b,0),q(0,1.39f+b,0),size*.251f,coat,n,size*.204f);
       auto scarf=guestCoat(id+4);
       g.pole(q(0,1.388f+b,0),q(0,1.506f+b,0),size*.158f,scarf,n);
       g.pearl(q(0,1.595f+b,0),V{.137f,.166f,.14f}*size,(id+1)%5?dark:coat,n,4);
       if((id+1)%5&&d<3400)g.pole(q(0,1.658f+b,0),q(0,1.781f+b,-.013f),size*.144f,(id+1)%4?scarf:Surface{{1.16f,.99f,.78f},11},n,.084f*size);
       if(d<2700)g.pearl(q(0,1.57f+b,.076f),V{.095f,.104f,.068f}*size,(id+1)%5?Surface{{.637f,.337f,.204f}}:Surface{{.88f,.78f,.61f}},7,4);
    }
    if(phone){
       V o=hand+Y*.064f;
       g.box(o,{.091f,.176f,.019f},{V{.036f,.041f,.047f},0,.58f,.28f},angle);
       g.box(o-front*.012f,{.079f,.152f,.007f},{Silver,0,0,.43f,.847f},angle);
    }else if(lantern){
       V light=hand-Y*.434f+side*(.049f*cosf(gait)*walk);
       g.pole(hand,light,.0047f,{{.117f,.039f,.009f}},4);
       g.pearl(light,{.137f,.129f,.137f},{{1,.065f,.008f},7,0,.46f,1.95f},8,5);
       f.star(light,.41f,Peach,.237f*night,2);
    }
 }
}
}
