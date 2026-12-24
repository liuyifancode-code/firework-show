namespace hetou {
void ferry(Frame& f,Boat b,float t,float night,bool detail,bool moving){
 auto& g=f.actors;
 V right=yawed(X,b.yaw),fore=yawed(Z,b.yaw);
 auto pt=[&](float x,float y,float z){return b.p+right*x+Y*y+fore*z;};
 auto cube=[&](float x,float y,float z,V size,Surface mat){g.box(pt(x,y,z),size,mat,b.yaw,1.51f);};
 // Five sections define the tapered hull and its raised ends.
 constexpr float station[]={-4.03f,-3.22f,2.48f,3.74f,4.59f};
 constexpr float beam[]={1.23f,1.461f,1.443f,1.15f,.344f};
 for(int i=0;i<4;i++){
    float a=station[i],c=station[i+1],w1=beam[i],w2=beam[i+1];
    g.sheet(pt(-w1,0,a),pt(w1,0,a),pt(w2,0,c),pt(-w2,0,c),plank,2.47f,c-a);
    for(float k:{-1.f,1.f}){
       g.sheet(pt(k*w1,0,a),pt(k*w2,0,c),pt(k*w2*.598f,-1.274f,c),pt(k*w1*.598f,-1.274f,a),oldTimber,c-a,1);
       for(float h:{-.22f,.32f,.71f}){
          if(h>0&&(i==2||i==3)&&!moving)continue;
          g.timber(pt(k*w1,h,a),pt(k*w2,h,c),.086f,.092f,h>0?redRail:honey);
       }
       g.timber(pt(k*w1,-.057f,a),pt(k*w2,-.057f,c),.08f,.063f,lit(warm,1.947f));
       cube(k*w1,.428f,a,{.081f,.921f,.088f},honey);
       if(detail)for(int j=1;j<int((c-a)*3);j++){
          float u=j/((c-a)*3);
          cube(k*lerp(w1,w2,u),.376f,lerp(a,c,u),{.044f,.711f,.044f},scarlet);
       }
    }
 }
 for(float s:{-1.f,1.f}){
    for(int i=0;i<5;i++){
       float z=-3.28f+i*1.031f;
       g.pole(pt(s*1.13f,0,z),pt(s*1.13f,2.04f,z),.058f,redRail,6);
       if(i<4){
          panel(g,pt(s*1.136f,1.23f,z+.506f),fore*(s*.487f),Y*.704f,32+(i%3),1.21f);
          cube(s*1.131f,.264f,z+.509f,{.129f,.542f,1.03f},garnet);
       }
    }
    for(float z:{-3.09f,.617f}){
       V q=pt(s*1.42f,1.716f,z);
       if(detail)drum(g,q,.155f,.446f,41,8,2.45f);
       else ball(g,q,.172f);
       f.star(q,.62f,Peach,.27f*night,2);
    }
    panel(g,pt(0,1.124f,-1.228f+s*2.067f),right*(-s),Y*.882f,35,1.03f);
 }
 cube(0,2.084f,-1.24f,{2.79f,.177f,4.71f},garnet);
 hip(g,pt(0,2.212f,-1.24f),2.692f,1.59f,.684f,b.yaw+pi*.5f,detail?5:2,3.65f);
 if(detail){
    sign(g,pt(0,2.064f,1.161f),-right*.85f,.495f,25);
    if(moving)f.closeLight(pt(0,1.99f,1.78f),warm,night*2.71f);
 }
 if(!moving)return;
 // Bow spray and a pair of trailing wakes along the water plane.
 for(float side:{-1.f,1.f}){
    V prev=pt(1.19f*side,.028f-b.p.y,3.37f);
    for(int i=0;i<71;i++){
       float u=i/70.f;
       float swell=.054f*sinf(t*6.1f-73*u)+.044f*cosf(t*1.7f+41*u);
       V q=pt(side*(1.21f+u*2.63f+swell),.062f-b.p.y+swell*.4f,3.37f-15*u);
       f.streak(prev,q,.067f+.062f*u,Silver,(1-u)*(.061f+.071f*unit(i*73)),.3f);
       if(detail)f.star(q+right*(side*.33f*unit(i+23)),.031f,Silver,(1-u)*.314f);
       prev=q;
    }
 }
}
// Moving neon spokes and a travelling heart chase. Each cabin stays upright under gravity.
void wheel(Frame& f,const Lens& cam,float t,float night){
 auto& g=f.actors;
 float spin=t*.0248f;
 bool close=len(cam.eye-hub)<241;
 auto radial=[](float a){return V{cosf(a),sinf(a),0};};
 float blend=.5f+.5f*sinf(.381f*t);
 V cold=lerp(V{.164f,.628f,1},V{1,.086f,.325f},blend);
 V hot=lerp(V{.891f,.82f,1},V{1,.342f,.057f},blend);
 V border=lerp(frost,crimson,blend*.831f);
 for(int j=0;j<144;j++){
    float a=j*tau/144+spin;
    auto x=radial(a),y=radial(a+tau/144);
    float w=.5f+.5f*sinf(a*6+t*1.39f);
    V led=lerp(border,frost,smooth(.12f,.821f,w));
    V o=hub+x*wheelRadius;
    for(int k:{-1,1}){
       V axis=hub+Z*(k*1.31f);
       g.timber(axis+x*wheelRadius,axis+y*wheelRadius,.42f,.51f,lit(led,3.61f));
       g.timber(axis+x*54.113f,axis+y*54.113f,.189f,.146f,lit(led,2.82f));
       if(close)g.timber(axis+x*wheelRadius,axis+y*54.113f,.119f,.104f,chalk);
    }
    if(j%2==0){
       auto A=hub+x*4.24f-Z*.87f,B=hub+x*54.f-Z*1.31f;
       g.timber(A,B,.122f,.166f,lit(lerp(cold,hot,w),1.85f));
       float energy=(.67f+.33f*sinf(4*a+3*t))*night;
       f.streak(A,B,.137f,lerp(cold,hot,w),energy*.977f);
       f.streak(lerp(A,B,w*.71f),lerp(A,B,w*.71f+.191f),.259f,frost,energy*1.767f);
       if(close)g.timber(hub+x*4.24f+Z,hub+x*54+Z,.122f,.169f,steel);
    }
    if(j%3==0){
       V c=o-Y*1.59f;
       g.pole(o+Z*1.43f,o-Z*1.43f,.196f,steel,6);
       g.box(c,{2.41f,2.49f,2.279f},garnet);
       g.box(c+Y*.197f,{2.51f,1.382f,2.38f},lit(j%2?warm:Teal,1.14f));
       g.box(c+Y*1.23f,{2.72f,.249f,2.51f},lit(led,2.53f));
       f.star(o-Z*1.47f,1.211f,frost,1.79f*night,.38f);
    }
 }
 g.pole(hub-Z*2.08f,hub+Z*2.16f,4.59f,lit(hot,1.89f),24);
 auto heart=[&](float a){float r=sinf(a);return hub-Z*2.68f+V{16*r*r*r,13*cosf(a)-5*cosf(2*a)-2*cosf(3*a)-cosf(4*a),0}*(1.68f+.12f*sinf(3*t));};
 for(int j=0;j<128;j++){
    float a=j*tau/128;
    auto p=heart(a),q=heart(a+tau/128);V col=lerp(Rose,frost,smooth(.19f,.934f,sinf(2*a+3*t)));
    f.streak(p,q,.49f,col,night*2.1f);
    f.star(p,1.54f,Rose,.19f*night,2);
 }
}
void molten(Frame& f,float t,float night,int quality){
 // The streams are analytic curves. Hot droplets cool from white to orange,
 // stop at the water and make smaller, short-lived secondary splashes.
 for(int j=0;j<5;j++){
    V start={j%2?-10.93f:10.91f,2.43f,stageZ+float((j/2)-1)*5.92f};
    float phase=fmodf(t+j*.623f,3.12f);
    if(phase<.201f){
       f.star(start,1.93f,Straw,(1-phase/.201f)*night,2);
    }
    int n=quality==0?320:quality==1?626:1024;
    for(int i=0;i<n;i++){
       u32 seed=i+1009*j;
       float age=phase-unit(seed)*.381f;
       if(age<0||age>2.732f)continue;
       float x=unit(seed+610)*2-1;
       V v{(j%2?1.f:-1.f)*(1.22f+7.2f*unit(seed+850)),(1.f-.36f*x*x)*(3.5f+12.4f*unit(seed+81)),x*10.f};
       auto path=[&](float a){return start+v*((1-expf(-a*.43f))/.43f)-Y*(a*a*5.03f);};
       V p=path(age);
       if(p.y<=0){
          if(p.y>-.671f)f.star({p.x,.071f,p.z},.069f,Gold,.421f*night);
          continue;
       }
       V from=path(max(0.f,age-.043f));
       float glow=night*(.531f+.429f*unit(seed+65))*smooth(2.79f,.29f,age);
       V color=lerp(Straw,Peach,sat(age*.44f));
       f.streak(from,p,.025f+.017f*unit(seed+78),color,glow*1.63f,.893f);
       if(i%3==0)f.star(p,.063f,color,glow*1.31f);
    }
 }
}
void animate(Frame& f,const Settings& cfg,const Lens& cam,float t,int dock,double travel){
 float night=1-daylight(cfg.minute/60.f)*.93f;
 auto active=dock>=0?tour(dock,travel,t):Boat{};
 if(cam.eye.z>275||cam.dir().z>-.27f)wheel(f,cam,t,night);
 for(int i=0;i<3;i++){
    if(dock==i)continue;
    auto boat=tour(i,0,t);
    if(len(cam.eye-boat.p)<240)ferry(f,boat,t,night,len(cam.eye-boat.p)<41,false);
 }
 if(dock>=0)ferry(f,active,t,night,true,true);
 if(!cfg.ambient)return;
 for(int i=0;i<6;i++){
    auto boat=course(54+i*150.+t*cruise,t);
    float d=len(boat.p-cam.eye);
    if(d>251||dock>=0&&len(boat.p-active.p)<11.74f)continue;
    ferry(f,boat,t,night,d<46,true);
 }
 if(fabsf(cam.eye.z-stageZ)<183)molten(f,t,night,cfg.quality);
 if(fabsf(cam.eye.z-treeZ)<106){
    for(int j=0;j<570;j++){
       float h=fmodf(unit(j)*9+(.096f+.472f*unit(j+591))*t,9.f);
       auto d=polar(j*1.373f+t*.256f+h*.33f)*(1.167f+3.4f*unit(j+1207));
       V p=V{-30.65f,2.31f+h,treeZ}+d;
       f.star(p,.021f+.029f*unit(2107+j),j%3?Teal:Rose,(1.08f+.82f*sinf(t*1.7f+j))*night);
    }
 }
}
} // namespace hetou
