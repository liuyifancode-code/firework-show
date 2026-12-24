namespace {
void spitting(Frame& frame,V tip,float clock,float power,float floor,u32 seed,float radius=1,V ember=Gold){
 float k=radius;
 float flicker=.885f+.147f*sinf(clock*164)+.087f*cosf(clock*87.14f);
 frame.star(tip,.021f*k,Straw,12.26f*flicker*power,.31f);
 frame.star(tip,.057f*k,ember,1.97f*flicker*power);
 frame.star(tip,.264f*k,ember,.204f*power,2);
 frame.star(tip,.493f*k,Peach,.041f*power,2);
 constexpr float rate=379;
 int last=int(clock*rate),first=max(0,last-173);
 for(int i=first;i<=last;i++){
    u32 z=scramble(seed+i*101);
    float age=clock-(i+unit(z+9))/rate;
    float lifetime=.092f+.337f*unit(z);
    if(age<0||age>lifetime)continue;
    float t=age/lifetime;
    V direction=polar(unit(z+2)*tau);
    float v=.11f+unit(z+4)*1.26f;
    auto at=[&](float s){
       V p=tip+direction*(v*k*s)+Y*(s*(.336f+1.95f*unit(z+3))*k-4.9f*s*s);
       if(p.y<floor+.003f)p.y=floor+.003f+min(.086f,(floor+.003f-p.y)*.286f)*(1-sat(t));
       return p;
    };
    float fade=(1-t)*(1-t);
    V p=at(age),q=at(max(0.f,age-.008f-.013f*unit(z+5)));
    auto tint=lerp(Straw,ember,smooth(.04f,.58f,t));
    float spark=power*(.166f+.917f*unit(z+6))*(1-t);
    frame.streak(q,p,k*(.00041f+unit(z+11)*.0011f),tint,spark*4.72f,1);
    frame.star(p,k*(.0014f+unit(z+12)*.0026f),tint,spark*9.32f);
    if(i%11==0)frame.star(p,.025f*k,tint,.217f*fade*power,2);
 }
}
void pilotFlame(Frame& f,V tip,float time,float amount,float scale){
 if(amount<.001f)return;
 V old=tip;
 float k=scale*sqrtf(amount);
 for(int j=1;j<=12;j++){
    float u=j/12.f,a=time*33-u*3.1f;
    V q=tip+Y*(u*k*(.043f+.012f*sinf(time*21)+.004f*sinf(time*62)))+X*(sinf(a)*.0084f*k*u*u)+Z*(.006f*k*u*cosf(a*.91f));
    auto tint=u<.33f?lerp(Ice,Straw,u*3):lerp(Straw,Peach,(u-.33f)*1.49f);
    float width=(1-u*.78f)*(.008f+.0046f*sinf(pi*u))*k;
    f.streak(old,q,width,tint,(1.67f+.167f*sinf(time*93))*amount);
    f.star(q,.976f*width,tint,1.93f*amount);
    old=q;
 }
 f.star(tip+Y*.013f*k,.103f*k,Gold,.199f*amount,2);
}
// The glow retreats towards the grip. The wire continues beyond it as a cooling
// dark stem. Place both in world coordinates so traces stay behind during a turn.
void holdSparkler(Frame& frame,fx::Engine& fire,const Lens& view,V2 aim,const Walker& player){
 using namespace parcelArt;
 auto& mesh=frame.actors;
 auto axis=view.dir(),right=view.right(),up=view.up();
 float t=player.clock,walk=player.walk;
 float horizon=clamp(aim.x,.17f,.84f),height=clamp(aim.y,.136f,.774f);
 float age=sat(1-float(fire.wandUntil-fire.now)*.1f);
 float sway=.0074f*sinf(t*2.86f)+.021f*walk*sinf(player.walkPhase);
 float bounce=.005f*cosf(2.23f*t)+.015f*walk*cosf(player.walkPhase*2);
 float advance=smooth(.0f,.036f,age);
 float lower=1-advance+smooth(.959f,1,age);
 float fov=view.tangent()/.516f;
 V grip=view.eye+axis*.516f+right*((.192f+(horizon-.5f)*.451f)*fov+sway)
             +up*((-.183f+(.43f-height)*.219f)*fov+bounce-.133f*lower);
 V tip=view.eye+view.ray(horizon,height)*.974f+up*(bounce-.321f*lower)+right*sway;
 V stem=norm(tip-grip),a=norm(cross(up,stem)),b=norm(cross(stem,a));
 auto at=[&](float x,float y,float z){return grip+a*x+b*y+stem*z;};
 V end=grip+stem*.579f;
 V active=lerp(end,grip+stem*.254f,age);
 fire.wandAt(grip,active);
 V elbow=view.eye+axis*.18f+right*.32f-up*.414f;
 V wrist=grip+right*.038f-up*.064f-axis*.067f;
 const Surface glove{{.129f,.092f,.068f},14,.056f,.427f};
 const Surface seam{{.283f,.169f,.108f},14,.034f,.369f};
 const Surface wool{{1.36f,1.19f,1.08f},11,.018f,.689f};
 const Surface iron{{.135f,.102f,.081f},0,.535f,.716f};
 const Surface spent{{.022f,.019f,.018f},0,.268f,.78f};
 auto arm=[&](float u){return lerp(elbow,wrist,u)+up*(.012f*sinf(u*pi));};
 for(int j=0;j<20;j++){
    float u=j*.05f,r=.08f-.03f*u+.003f*cosf(31*u);
    mesh.pole(arm(u),arm(u+.051f),r,u<.68f?wool:u<.73f?gilded:cloth,22,r-.0017f);
 }
 mesh.pole(arm(.897f),arm(.921f),.055f,gilded,22);
 mesh.pole(arm(.936f),wrist,.054f,cloth,22,.049f);
 mesh.pole(wrist,at(.026f,-.023f,-.032f),.042f,glove,22,.047f);
 mesh.pearl(at(.026f,-.019f,-.019f),{.039f,.047f,.05f},glove,19,13);
 // The four fingers curl around the red handle. Small raised seams catch
 // the nearest point light as the wrist rotates.
 mesh.pole(at(0,0,-.096f),at(0,0,.081f),.012f,paperRed,17,.01f);
 for(float z:{-.089f,-.079f,.059f,.073f})mesh.pole(at(0,0,z),at(0,0,z+.004f),.0127f,gilded,17);
 for(int j=0;j<4;j++){
    float z=.029f-j*.021f;
    V joint[]={at(.035f,-.029f,z-.019f),at(.003f,-.033f,z-.006f),at(-.019f,-.021f,z),at(-.021f,.001f,z+.002f),at(-.011f,.013f,z)};
    for(int i=0;i<5;i++){
       float r=.0127f-.00046f*i-.00049f*j;
       mesh.pearl(joint[i],{r,r,r},glove,12,7);
       if(i)mesh.pole(joint[i-1],joint[i],r+.00046f,glove,11,r);
       if(i==3)mesh.pole(joint[2]-a*r,joint[3]-a*r,.00096f,seam,5);
    }
 }
 V thumb[]={at(.053f,-.009f,-.046f),at(.039f,.017f,-.012f),at(.017f,.025f,.021f),at(-.002f,.026f,.032f)};
 for(int j=0;j<4;j++){
    float r=.019f-.0017f*j;
    mesh.pearl(thumb[j],{r,r,r},glove,15,8);
    if(j){
       mesh.pole(thumb[j-1],thumb[j],r+.0017f,glove,15,r);
       mesh.pole(thumb[j-1]+b*(r+.001f),thumb[j]+b*r,.0011f,seam,6);
    }
 }
 mesh.pole(at(0,0,.081f),at(0,0,.228f),.00164f,iron,10);
 mesh.pole(at(0,0,.228f),active,.0034f,iron.tint(1.73f),11);
 if(age>.002f)mesh.pole(active,end,.00151f,spent,9);
 for(int i=1;i<8;i++){
    V p=active+stem*(i*.0042f);
    if(len(p-grip)>.582f)break;
    mesh.pearl(p,V{.0036f,.0032f,.0037f}*(1-i*.037f),spent,7,4);
    frame.star(p,.0054f,lerp(Peach,Red,i*.124f),3.49f/(1+i),.31f);
 }
}
// A gloved right hand with individually articulated knuckles, cuff, sleeve, brass grip and ceramic tip.
void firehand(Frame& f,const Lens& cam,V target,float reach,float contact,float time,float floor){
 using namespace parcelArt;
 auto& g=f.actors;
 V right=cam.right(),forward=cam.dir(),up=cam.up();
 V center=cam.eye+right*.233f-up*.148f+forward*.557f;
 V idle=center-right*.091f+up*.09f+forward*.424f;
 V point=lerp(idle,target,reach);
 V grip=lerp(center,point*.673f+cam.eye*.327f+right*.112f-up*.061f,reach);
 V dir=norm(point-grip);
 V a=norm(cross(up,dir)),b=norm(cross(dir,a));
 auto at=[&](float x,float y,float z){return grip+a*x+b*y+dir*z;};
 V elbow=cam.eye+right*.364f-up*.479f+forward*.205f;
 V wrist=at(.005f,-.021f,-.099f);
 const Surface gloves{{.132f,.087f,.073f},14,.041f,.381f};
 const Surface leather{{.182f,.133f,.096f},14,.061f,.411f};
 const Surface ivory{{1.132f,1.059f,.894f},11,.024f,.639f};
 // Glove and quilted cuff.
 auto sleeve=[&](float u){return lerp(elbow,wrist,u)+b*(.016f*sinf(pi*u));};
 for(int j=0;j<16;j++){
    float u=j/16.f;
    float r=.087f-.032f*u;
    g.pole(sleeve(u),sleeve(u+.0625f),r+.003f*cosf(21*u),u<.77f?ivory:u<.82f?gilded:cloth,24,r+.0032f*sinf(23.17f*u));
 }
 g.pole(sleeve(.94f),sleeve(.956f),.06f,gilded,24);
 g.pole(sleeve(.96f),wrist,.061f,cloth,24,.054f);
 g.pole(wrist,at(.024f,-.018f,-.007f),.045f,gloves,19,.058f);
 g.pearl(at(.023f,-.023f,-.005f),{.051f,.053f,.064f},gloves,18,12);
 // Handle, trigger and tapered brass snout.
 g.pole(at(0,0,-.097f),at(0,0,.117f),.026f,handle,24,.021f);
 g.pole(at(0,0,.076f),at(0,0,.103f),.0237f,paperRed,28);
 for(float t:{-.082f,.071f,.093f,.102f})
    g.pole(at(0,0,t),at(0,0,t+.006f),.025f,gilded,24);
 g.pole(at(0,0,.11f),at(0,0,.149f),.022f,gilded,24,.01f);
 g.pole(at(0,0,.149f),point,.0096f,handle,16,.0076f);
 g.pole(point-dir*.057f,point,.0111f,gilded,20,.0092f);
 g.pole(point-dir*.016f,point+dir*.001f,.0104f,black,18);
 for(int j=0;j<4;j++){
    float z=.036f-j*.025f;
    V joints[4]={at(.026f,-.048f,z-.014f),at(-.013f,-.042f,z-.003f),at(-.033f,-.019f,z),at(-.035f,.005f,z+.002f)};
    for(int k=0;k<4;k++){
       float r=.015f-k*.00093f;
       g.pearl(joints[k],V{r,r*1.05f,r},k==1?leather:gloves,9,6);
       if(k)g.pole(joints[k-1],joints[k],r+.00091f,gloves,10,r);
    }
 }
 V thumb[4]={at(.053f,-.009f,-.049f),at(.038f,.018f,-.019f),at(.027f,.033f,.026f),at(.002f,.041f-contact*.008f,.052f)};
 g.pole(at(0,.019f,.054f),at(0,.033f,.054f),.014f,paperRed,14);
 for(int i=0;i<4;i++){
    float r=.024f-i*.0026f;
    g.pearl(thumb[i],V{r,r,r},leather,12,7);
    if(i)g.pole(thumb[i-1],thumb[i],r+.003f,leather,13,r);
 }
 float flame=smooth(.187f,.413f,contact);
 pilotFlame(f,point,time,flame,1.2f);
 if(flame>.001f){
    f.closeLight(point+Y*.023f,lerp(Peach,Straw,.52f),(.205f+.043f*sinf(time*77))*flame);
    if(contact>.64f)spitting(f,point,time,flame*.97f,floor,604, .617f);
 }
}
}

