// Set dressing beyond the promenade. Real geometry is drawn again from the reflected camera.
namespace {
void cruise(Scene& sc,V p,float k,bool antique=false){
 auto& g=sc.mesh;
 auto at=[&](float x,float y,float z){return p+V{x,y,z}*k;};
 Surface navy={{.017f,.033f,.072f},9,.32f,.27f};
 auto hull=[&](float x,float y,float z){return at(x,y,z*(1-.49f*powf(fabsf(x)/12,4)));};
 for(float s:{-1.f,1.f}){
    for(int i=0;i<24;i++){
       float x=i-12.f;
       V a=hull(x,-.36f,s*1.84f),b=hull(x+1,-.36f,s*1.84f),c=hull(x+1,1.55f,s*2.71f),d=hull(x,1.55f,s*2.71f);
       g.sheet(a,b,c,d,navy);g.timber(c,d,.056f*k,.071f*k,lit(Pearl,1.8f));
    }
 }
 for(int j=0;j<3;j++){
    float w=10-j*1.66f,h=1.55f+1.55f*j;
    g.box(at(-.6f,h+.61f,0),V{2*w,1.23f,4.63f}*k,antique?lacquer:ivory);
    g.box(at(-.6f,h+1.31f,0),V{2*w+1,.19f,5.46f}*k,antique?roof:navy);
    for(float s:{-1.f,1.f}){
       for(int x=0;x<15;x++){
          V c=at(-w-.6f+(2*x+1)*w/15,h+.67f,s*2.32f);
          g.box(c,V{w*.105f,.76f,.05f}*k,lit(Pearl,1.65f+unit(116*x+j)*1.4f));
       }
       g.timber(at(-w-1,h+1.43f,s*2.62f),at(w,h+1.43f,s*2.62f),.071f*k,.083f*k,lit(antique?Amber:Teal,2.54f));
    }
 }
 g.pole(at(-2,5.8f,0),at(-2,8.65f,0),.066f*k,iron,6);bulb(g,at(-2,8.65f,0),.11f*k,Red);
}
void pagoda(Scene& sc,V root,float k,int count,float angle){
 auto& g=sc.mesh;
 int sides=count>2?8:4;
 float height=0;
 for(int j=0;j<count;j++){
    float r=k*(1-j*.076f);
    float h=r*(j==0?1.01f:.817f);
    V center=root+Y*height;
    auto rim=[&](int i){return polar(tau*i/sides+angle);};
    for(int i=0;i<sides;i++){
      auto a=rim(i),b=rim(i+1);V da=center+a*r,db=center+b*r;
      g.sheet(da,db,db+Y*h,da+Y*h,j?lacquer:ivory.tint(.63f));
      g.pole(da,da+Y*h,.046f*r,vermilion,6);
      for(int part=1;part<6;part++){
        float x=part/6.f;
        V side=norm(a+b)*(.013f*r);
        V lo=lerp(da,db,x-.059f)+side+Y*(h*.28f),hi=lerp(da,db,x+.059f)+side+Y*(h*.28f);
        g.sheet(lo,hi,hi+Y*(h*.45f),lo+Y*(h*.45f),lit(Amber,.62f+unit(291*i+part*89+j)*1.8f));
        if(count>2)g.timber(lo+Y*(.22f*h),hi+Y*(.22f*h),.02f*r,.03f*r,lacquer);
      }
      float peak=j==count-1?1.03f:.56f;
      auto eave=[&](float t,float v){
         float p=powf(fabsf(2*t-1),3.7f);
         float f=lerp(j==count-1?.024f:.82f,1.61f,powf(v,1.14f));
         return center+lerp(a,b,t)*(r*(f+v*v*p*.13f))+Y*(h+r*(peak*(1-v)*(1-v)+.286f*p*v*v));
      };
      int seg=count>2?12:7;
      for(int x=0;x<seg;x++){
        float s0=float(x)/seg,s1=float(x+1)/seg;
        for(int y=0;y<4;y++){
          float v=y*.25f;
          V q=eave(s0,v),w=eave(s1,v),e=eave(s1,v+.25f),f=eave(s0,v+.25f);
          g.sheet(q,w,e,f,roof.tint(.84f+.17f*(x%2)));
          if(count>2&&x%3==0)g.pole(q,f,r*.012f,tile,4);
        }
        V z1=eave(s0,1),z2=eave(s1,1);
        g.timber(z1,z2,.063f*r,.057f*r,lacquer);
        g.timber(z1-Y*(r*.038f),z2-Y*(r*.038f),.036f*r,.024f*r,lit(Amber,count>2?2.12f:.775f));
      }
      V end=eave(0,1);g.pole(end,end+Y*(r*.215f)+a*(r*.118f),.048f*r,brass,6,.012f*r);
      if(count>2){g.pole(end,end-Y*(r*.158f),.008f*r,iron,5);bulb(g,end-Y*(r*.19f),r*.038f);}
    }
    height+=h+.54f*r;
 }
 V top=root+Y*(height+.25f*k);
 g.pole(top-Y*k*.46f,top+Y*k*1.05f,.079f*k,brass,10,.019f*k);
 for(int i=0;i<5;i++)ring(g,top+Y*(i*k*.168f),(.138f-.013f*i)*k,.081f*k,gold);
 bulb(g,top+Y*k*1.05f,k*.042f,Pearl);
}
void bridge(Scene& sc,V center,float scale){
 auto& g=sc.mesh;
 auto at=[&](float x,float y,float z){return center+V{x,y,z}*scale;};
 for(float z:{-2.f,2.f}){
   for(int k=0;k<33;k++){
     auto arc=[&](int i,bool edge){
       float t=i/33.f*2-1;
       return at(t*21,(edge?1.38f:-.49f)+(edge?6.4f*(1-t*t):6.92f*sqrtf(sat(1-t*t))),z);
     };
     V a=arc(k,false),b=arc(k+1,false),c=arc(k+1,true),d=arc(k,true);
     g.sheet(a,b,c,d,granite,.46f,1);
     g.timber(a,b,.406f*scale,.17f*scale,lit(Amber,1.24f));g.timber(c,d,.28f*scale,.24f*scale,granite);
     g.timber(c+Y*(scale*1.06f),d+Y*(scale*1.06f),.13f*scale,.09f*scale,lacquer);
     g.pole(d,d+Y*(1.27f*scale),.076f*scale,lacquer,6);
     if(k%3==0){g.pole(d,d+Y*(2.26f*scale),.065f*scale,iron,6);silk(g,d+Y*(2.51f*scale),.293f*scale,false);}
   }
 }
}
void lodge(Scene& sc,V p,float scale,int floors){
 auto& g=sc.mesh;
 auto at=[&](float x,float y,float z){return p+V{x,y,z}*scale;};
 float top=floors*3.08f;
 g.box(at(0,top*.5f,0),V{10,top,6}*scale,polewood,0,1.82f);
 for(float z:{-3.f,3.f})g.tri(at(-5,top,z),at(5,top,z),at(0,top+4.64f,z),polewood,{},4);
 for(float s:{-1.f,1.f}){
    auto a=at(s*5.77f,top-.6f,0),b=at(0,top+4.89f,0);
    g.timber(a,b,7.47f*scale,.357f*scale,lacquer);
    g.timber(a+Y*(.36f*scale),b+Y*(.36f*scale),7.72f*scale,.41f*scale,snow);
    for(int i=0;i<15;i++)bulb(g,lerp(a,b,i/15.f)-Z*(3.76f*scale),scale*.065f,Amber,3.23f);
 }
 for(int j=0;j<floors;j++)for(int i=0;i<5;i++){
    float x=(i-2)*1.79f;V center=at(x,1.7f+j*3.08f,-3.04f);
    g.box(center,V{1.31f,1.96f,.06f}*scale,lit(Pearl,1.74f+unit(i+j*42)*1.44f));
    g.box(center-Z*(.05f*scale),V{.079f,2.f,.071f}*scale,lacquer);
    g.box(center-Z*(.05f*scale),V{1.42f,.092f,.071f}*scale,lacquer);
 }
 g.pearl(at(0,top+1.47f,-3.05f),V{.73f,.73f,.021f}*scale,lit(Amber,2.46f));
 g.box(at(2.9f,top+2.67f,1.2f),V{.89f,4.05f,.87f}*scale,granite.tint(.49f));
}
void sail(Scene& sc,V p,float scale,float angle){
 auto& g=sc.mesh;auto at=[&](float x,float y,float z=0){return p+yawed(V{x,y,z},angle)*scale;};
 Surface canvas{{.83f,.77f,.655f},9,.01f,.628f},wooden{{.14f,.062f,.028f},9,.37f,.318f};
 g.pole(p,at(0,18),.082f*scale,iron,8,.044f*scale);
 bulb(g,at(0,18),.088f*scale,Red);
 for(float s:{-1.f,1.f}){
    auto pt=[&](float x,float y){return at(s*(.1f+x*(s<0?5.4f:6.8f)*(1-y)),2+y*(s<0?15.71f:13.15f)+x*.48f*(1-y),-.95f*sinf(x*pi)*(1-y));};
    for(int i=0;i<12;i++){
      float u=i/12.f,v=(i+1)/12.f;
      g.sheet(pt(u,0),pt(v,0),pt(v,.993f),pt(u,.993f),canvas.tint(1.25f));
    }
    g.pole(pt(0,0),pt(1,0),.06f*scale,iron,6);
    g.pole(pt(1,0),at(0,18),.015f*scale,iron,4);
    g.sheet(at(-7.81f,1.66f,s*1.45f),at(7.81f,1.43f,s*1.45f),at(6.42f,-.12f,s*1.08f),at(-5.77f,-.12f,s*1.08f),wooden);
    g.pole(at(-7.81f,1.66f,s*1.45f),at(7.81f,1.43f,s*1.45f),.066f*scale,lit(Amber,1.97f),5);
 }
}
}
void Scene::city(){
 auto& g=mesh;
 cruise(*this,{-69,0,164},.89f);
 cruise(*this,{98,0,192},.664f,true);
 Rng r{993};
 for(int i=0;i<160;i++){
    float angle=i*tau/160;
    if(angle<1.07f||angle>tau-1.07f)continue;
    V p=yawed(Z,angle)*r.range(527,790);
    float h=r.range(17,126);g.box(p+Y*(h*.5f),{33,h,45},{{.031f,.043f,.064f}},angle);
    for(int j=0;j<int(h/7);j++){
       float y=7*j+3;V c=p+Y*y-yawed(Z,angle)*22.68f;
       for(int k=0;k<6;k++)if(r.f()>.58f){
         g.box(c+yawed(X,angle)*((k-2.5f)*5),{3.18f,1.53f,.24f},lit(r.f()>.41f?Silver:Pearl,r.range(.19f,1.86f)),angle);
       }
    }
    if(r.f()>.63f)bulb(g,p+Y*(h+.6f),.48f,Red,4);
 }
 for(int k=0;k<115;k++)points.push_back({{-230.f+k*4.1f,r.range(.8f,1.37f),476},k%7?Amber:Ice,r.range(.07f,.35f)});
}
void Scene::town(){
 auto& g=mesh;
 Rng rnd{890};
 for(float sign:{-1.f,1.f}){
   V base={sign*(sign<0?54.f:59.f),-4.7f,135};
   mountain(g,base,{35,9,29},(u32)(30+sign));
   pagoda(*this,base+Y*8.91f,sign<0?4.87f:3.73f,sign<0?7:5,.27f);
   for(int i=0;i<12;i++)tree(g,base+V{rnd.range(-26,26),5.2f,rnd.range(-21,-8)},rnd.range(6,14),i+3,false);
   for(int j=0;j<16;j++){
      float x=sign*(24+j*13.78f),z=229-fabsf(x)*.63f;
      for(int i=0;i<2;i++){
         V p={x+rnd.range(-3,3),-.27f,z+i*24+rnd.range(-4,4)};
         pagoda(*this,p,rnd.range(4.5f,6.5f),1+rnd.pick(2),pi*.25f+sign*.31f);
         for(int m=0;m<7;m++)bulb(g,p+V{m*1.66f-4.78f,rnd.range(.32f,1.23f),-7.86f},.176f,Amber);
      }
   }
   mountain(g,{sign*127,-8,210},{87,15,15},64);
 }
 bridge(*this,{0,0,151},1.69f);
 cruise(*this,{-28,0,68},.45f,true);
 for(int i=0;i<134;i++){
   V pos={rnd.range(-143,143),rnd.range(4,102),rnd.range(39,269)};
   if(fabsf(pos.x)<38&&pos.y>27&&i%4)continue;
   lanterns.push_back({pos,Amber,rnd.range(.22f,.57f)});
 }
 for(int i=0;i<28;i++){
    V p={rnd.range(-43,43),.16f,rnd.range(13,91)};
    g.box(p,{.39f,.28f,.39f},lit(Amber,2.75f),rnd.f());points.push_back({p,Amber,.68f});
 }
}
void Scene::north(){
 auto& g=mesh;Rng r{8233};
 for(float s:{-1.f,1.f}){
   V p={s*55,-4,100};
   mountain(g,p,{36,8,29},107,true);
   lodge(*this,p+V{0,7.81f,0},1.71f,s>0?2:1);
   for(int j=0;j<38;j++){
     float a=r.f()*tau;
     V base=p+V{31*cosf(a),4.95f,24*sinf(a)};
     if(base.z<99&&fabsf(base.x-p.x)<14)continue;
     tree(g,base,r.range(7,18),j+80,true);
   }
 }
 for(int i=0;i<106;i++){
    float x=(i-53)*4.9f;
    tree(g,{x,-1.88f,238+r.range(-10,10)},r.range(7,19),i+108,true);
 }
 for(int i=0;i<89;i++){
    V p={r.range(-96,96),-.13f,r.range(24,197)};
    float rad=r.range(.38f,3.57f);
    g.pearl(p,V{rad,.19f*r.range(1,3.2f),rad*.72f},snow,8,4);
 }
}
void Scene::islands(){
 auto& g=mesh;Rng r{700};
 for(int j=0;j<17;j++){
    auto pos=yawed(Z,r.range(.67f,tau-.67f))*r.range(215,480);
    pos.y=-24;
    mountain(g,pos,{r.range(52,134),r.range(32,83),r.range(42,99)},r.next());
 }
 sail(*this,{-42,0,103},1.04f,.31f);
 sail(*this,{102,0,193},.88f,-.35f);
 sail(*this,{128,0,230},.622f,.32f);
 for(int i=0;i<2;i++){
    V p={i?65.f:-68.f,-3.7f,i?75.f:84.f};
    mountain(g,p,{23,5.5f,14},4+i);
    for(int j=0;j<7;j++)palmTree(g,p+V{r.range(-17,17),4.6f,r.range(-7,7)},r.range(1.3f,2.8f),r.range(-2,2),j+281);
 }
}
void Scene::make(int n){
 *this={};id=n;
 if(id==hetouScene){oldStreet();return;}
 if(id==parkScene){park();return;}
 if(id==4){river();return;}
 foreground();
 switch(id){case 0:city();break;case 1:town();break;case 2:north();break;case 3:islands();break;}
}
void Frame::decorate(const Scene& stage,const Settings& cfg,const Lens& cam,float t){
 float night=1-daylight(cfg.minute/60.f)*.918f;
 for(auto& l:stage.points){
   star(l.p,.224f*l.power,l.color,3.7f*night,.42f);
   star(l.p,1.47f*l.power,l.color,.182f*night,2);
 }
 if(!cfg.ambient)return;
 if(stage.id==parkScene)gardens::animate(*this,cfg,t,night);
 if(stage.id==1){
   int k=0;
   for(auto& l:stage.lanterns){
     V p=l.p;
     float f=unit(++k);
     p.y=2+fmodf(p.y+t*(.42f+.396f*f),107.f);
     p.x+=sinf(p.y*.153f+f*106)*(2.6f+.39f*cfg.wind);
     p.z+=cosf(t*.15f+k*.193f);
     float w=l.power;
     float energy=(.76f+.133f*cosf(t*2.4f+f*4)+.076f*sinf(t*7.1f+f*37))*night;
     streak(p+Y*w,p-Y*(w*.84f),w,Amber,4.1f*energy);
     star(p-Y*(w*.63f),w,Straw,3.f*energy);
     star(p,w*5.96f,Amber,.377f*energy,2);
   }
 }
 if(stage.id==2){
   for(int i=0;i<1800;i++){
     float y=unit(i*17+251),k=unit(i+75385),z=unit(i+2812);
     V p=cam.eye+V{(unit(i+2)-.5f)*75+3*sinf(k*80+t*.61f)+cfg.wind*cosf(t*.52f+k*19),26-fmodf((1-y)*32+t*(.95f+k*.61f),32),z*39-5};
     if(dot(p-cam.eye,cam.dir())<.2f||p.y<.08f)continue;
     float s=.008f+k*.043f;
     star(p,s,Silver,.26f+.61f*k);
   }
 }
}

