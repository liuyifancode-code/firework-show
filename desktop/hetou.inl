// Hetou Old Street. All architecture and moving parts are constructed in metres.
// Keep each bay together so the renderer can cull it in all shadow and reflection views.
namespace hetou {
constexpr Surface scarlet{{.64f,.019f,.009f},0,.134f,.276f,.17f},
 redRail{{.58f,.014f,.008f},0,.16f,.32f,.4f},basalt{{.19f,.204f,.232f},0,.24f,.52f},
 garnet{{.175f,.018f,.01f},0,.08f,.4f,.13f},ebony{{.043f,.018f,.019f},0,.14f,.43f},
 honey{{.684f,.351f,.083f},0,.71f,.233f,.21f},chalk{{.717f,.623f,.481f},0,.06f,.414f},
 pavingMat{{1.58f,1.5f,1.41f},3,.15f,.33f},oldTimber{{1.78f,.906f,.44f},2,.15f,.302f},
 brick{{.618f,.582f,.56f},6,.012f,.681f},roofMat{{.043f,.057f,.077f},0,.18f,.52f};
constexpr V warm{1,.482f,.146f},frost{.7f,.764f,1},crimson{1,.013f,.006f};
Surface art(int k,float power,float value=1){return {White*value,float(50+k),.028f,.448f,power};}
// The horizontal vector is screen-right when the surface is read from the intended side.
void panel(Geo& g,V p,V x,V y,int slot,float strength,float shade=1){
 V n=norm(cross(y,x));
 g.quad(p-x+y,p+x+y,p+x-y,p-x-y,n,n,n,n,art(slot,strength,shade),0,0,1,1);
}
void sign(Geo& g,V p,V x,float h,int id,float light=1.58f){
 V n=norm(cross(Y,x));
 g.timber(p-x,p+x,.19f,h,garnet);
 panel(g,p+n*.102f,x*.986f,Y*(h*.478f),id,light);
 for(int k:{-1,1})g.timber(p-x+Y*(h*.5f*k),p+x+Y*(h*.5f*k),.219f,h*.049f,honey);
}
// Stretched silk cylinders, with individually modelled caps, a tassel and brass wire.
void drum(Geo& g,V p,float radius,float h,int id,int sides=12,float glow=1.45f){
 for(int l=0;l<sides;l++){
    float a=float(l)/sides,b=float(l+1)/sides;
    V x=polar(tau*(a-.125f)),y=polar(tau*(b-.125f));
    float scale[]={.684f,.98f,1.f,.98f,.684f},v[]={0,.103f,.5f,.897f,1};
    for(int j=0;j<4;j++){
       V bottom=p+Y*((.5f-v[j+1])*h),top=p+Y*((.5f-v[j])*h);
       V nx=x+Y*(j==0?.411f:j==3?-.411f:0),ny=y+Y*(j==0?.411f:j==3?-.411f:0);
       g.quad(top+x*(radius*scale[j]),top+y*(radius*scale[j]),bottom+y*(radius*scale[j+1]),
              bottom+x*(radius*scale[j+1]),nx,ny,ny,nx,art(id,glow),a,v[j],b,v[j+1]);
    }
 }
 for(float k:{-1.f,1.f}){
    auto cap=p+Y*(k*h*.488f);
    g.pole(cap-Y*(h*.047f),cap+Y*(h*.047f),radius*.74f,honey,sides);
 }
 g.pole(p-Y*(h*.53f),p-Y*(h*.781f),radius*.09f,scarlet,5,radius*.052f);
}
void ball(Geo& g,V p,float r,bool yellow=false){
 g.pearl(p,{r,r*.87f,r},yellow?lit(warm,2.54f):Surface{{1,.047f,.006f},7,0,.398f,2.11f},8,4);
 g.pole(p-Y*(1.54f*r),p-Y*(.8f*r),r*.077f,honey,4,r*.143f);
 g.pole(p-Y*(.95f*r),p-Y*(.76f*r),r*.413f,garnet,5);
}
// Swept hip roof with rising corners, ribbed tiled slopes, bright bargeboards and a dark underside.
void hip(Geo& g,V o,float w,float d,float height,float angle=0,int n=6,float power=2.4f){
 V x=yawed(X,angle),z=yawed(Z,angle);
 Surface light=lit(warm,power);
 float r=max(0.f,w-d*.78f);
 auto edgePoint=[&](float u,float v){
    return o+x*(w*u)+z*(d*v)+Y*(height*(.036f*(u*u+v*v)+.228f*powf(fabsf(u*v),4)));
 };
 auto apex=[&](float u){return o+x*(u*r)+Y*(height*(1+.041f*u*u));};
 auto slope=[&](V a,V b,V c,V e){
    V left=lerp(a,e,.52f)-Y*(height*.104f),right=lerp(b,c,.52f)-Y*(height*.104f);
    g.sheet(a,b,right,left,art(48,.017f),1,.53f);
    if(len(c-e)<.002f)g.tri(left,right,c,roofMat);
    else g.sheet(left,right,c,e,art(48,.022f));
    g.timber(a,b,.151f,.194f,garnet);
    g.timber(a+Y*.058f,b+Y*.058f,.189f,.058f,light);
    g.tri(a-Y*.091f,b-Y*.091f,o-Y*.121f,garnet);
 };
 for(float k:{-1.f,1.f}){
    for(int i=0;i<n;i++){
       float a=-1+2.f*i/n,b=a+2.f/n;
       slope(edgePoint(a,k),edgePoint(b,k),apex(b),apex(a));
       slope(edgePoint(k,a),edgePoint(k,b),apex(k),apex(k));
    }
    for(float j:{-1.f,1.f}){
       V a=edgePoint(j,k),b=apex(j),m=lerp(a,b,.52f)-Y*(height*.097f);
       g.timber(a,m,.11f,.11f,honey);g.timber(m,b,.106f,.12f,honey);
       auto finial=a+(x*j+z*k)*.168f+Y*(height*.16f);
       g.timber(a,finial,.135f,.142f,light);
    }
 }
 if(r>.08f){
    g.timber(apex(-1),apex(1),.206f,.17f,roofMat);
    g.timber(apex(-1)+Y*.11f,apex(1)+Y*.11f,.091f,.086f,light);
 }else g.pole(apex(0),apex(0)+Y*.57f,.143f,honey,7,.031f);
}
void streetRail(Geo& g,V a,V b,Surface base=scarlet,bool stone=false){
 float length=len(b-a);int count=max(1,int(ceilf(length/2.83f)));
 V raised=Y*.956f;
 g.timber(a+raised,b+raised,.131f,.13f,stone?chalk:base);
 g.timber(a+Y*.239f,b+Y*.239f,.123f,.128f,base);
 g.timber(a+Y*.868f,b+Y*.868f,.089f,.033f,lit(warm,1.42f));
 for(int j=0;j<=count;j++){
    V q=lerp(a,b,float(j)/count);
    g.box(q+Y*.54f,{.183f,1.08f,.183f},base);
    g.box(q+Y*1.107f,{.222f,.091f,.222f},stone?chalk:honey);
    if(j==count)break;
    V dir=(b-a)/count;
    for(int k=1;k<6;k++){
       V p=q+dir*(k/6.f);
       g.pole(p+Y*.24f,p+Y*.88f,.033f,base,4);
    }
 }
}
void tower(Scene& sc,float side,float z,int i){
 Geo& g=sc.mesh;
 V anchor={post*side,paving,z},water=anchor-X*(side*5.38f),face=-X*side;
 // Twin posts straddle the stone quay. A huge floating paper drum hangs over the water.
 g.box(anchor+Y*.31f,{2.63f,.62f,2.61f},basalt);
 g.box(anchor+Y*.69f,{2.31f,.16f,2.33f},honey);
 g.pole({water.x,-.2f,z},{water.x,.74f,z},.688f,basalt,12,.586f);
 g.pole({water.x,.69f,z},{water.x,.837f,z},.593f,honey,12);
 g.pole({water.x,.81f,z},water+Y*3.11f,.166f,redRail,8);
 g.pole(anchor+Y*.45f,anchor+Y*12.91f,.445f,redRail,10);
 for(float s:{-1.f,1.f}){
    g.pole(anchor+Z*(s*.953f)+Y*.77f,anchor+Z*(s*.953f)+Y*11,.175f,scarlet,7);
    g.timber(anchor+Y*2.16f+Z*(s*.953f),anchor+face*3.6f+Y*3.05f+Z*(s*.953f),.197f,.37f,redRail);
 }
 for(float h:{3.1f,9.74f}){
    g.timber(anchor+Y*h-face*1.75f,water+face*1.61f+Y*h,.438f,.581f,redRail);
    g.timber(anchor+Y*(h+.29f)-face*1.75f,water+face*1.61f+Y*(h+.29f),.519f,.07f,honey);
 }
 drum(g,water+Y*6.39f,1.48f,4.28f,i%5==4?42:40,18,.856f);
 for(float sign:{-1.f,1.f})g.pole(water+Y*8.54f+X*sign*.53f,water+Y*9.61f+X*sign*.53f,.036f,honey,6);
 for(int j=0;j<7;j++){
    float height=3.61f+j*1.064f,dx=1.38f+j*.188f;
    V p=anchor+Y*height;
    g.box(p,{2*dx,.984f,2*dx},garnet);
    for(float s:{-1.f,1.f}){
       panel(g,p+Z*(s*(dx+.011f)),X*(dx*(-s)),Y*.491f,43+min(2,j/3),.793f+.224f*unit(i*103+j));
       panel(g,p+X*(s*(dx+.011f)),Z*(dx*s),Y*.491f,43+min(2,j/3),.793f+.224f*unit(i*103+j));
    }
    V q=p+Y*.536f;
    g.box(q,{2*dx+.63f,.167f,2*dx+.67f},redRail);
    for(float s:{-1.f,1.f}){
       g.timber(q+X*(s*(dx-.26f))-Z*(dx+.59f),q+X*(s*(dx-.26f))+Z*(dx+.59f),.163f,.26f,redRail);
       g.timber(q+Z*(s*(dx-.24f))-X*(dx+.59f),q+Z*(s*(dx-.24f))+X*(dx+.59f),.172f,.26f,redRail);
    }
 }
 V crown=anchor+Y*10.72f;
 hip(g,crown,3.36f,3.36f,1.39f,0,4,1.72f);
 g.box(crown+Y*1.52f,{2.6f,.84f,2.56f},lit(warm,1.99f));
 for(float v:{-1.f,1.f})for(float u:{-1.f,1.f})g.box(crown+V{v*1.22f,1.44f,u*1.249f},{.166f,1.52f,.174f},scarlet);
 hip(g,crown+Y*1.96f,1.859f,1.84f,.791f,0,3,3.4f);
 sc.lamps.push_back({anchor-face*2.62f+Y*3.9f,Amber,34});
 sc.lamps.push_back({water+Y*5.3f,warm,42});
 sc.points.push_back({crown+Y*1.63f,warm,2.37f});
 sc.points.push_back({water+Y*6.43f,Gold,1.67f});
}

// Frontages have independent roofs, illuminated rooms behind wood lattice, awnings,
// projecting signs and flower-patterned friezes, all oriented along their frontage.
void house(Scene& sc,V p,float yaw,float half,int id,int levels,int seed){
 auto& g=sc.mesh;V r=yawed(X,yaw),n=yawed(-Z,yaw);
 auto pos=[&](float x,float y,float z){return p+r*x+Y*y+n*z;};
 auto box=[&](float x,float y,float z,float w,float h,float d,Surface m){g.box(pos(x,y,z),{w,h,d},m,yaw,1.72f);};
 float height=levels*3.66f+.541f;
 box(0,height*.5f-1,-4.31f,2*half,height+2,8.52f,seed%4==2?chalk:brick);
 panel(g,pos(0,height*.5f,-.041f),r*half,Y*(height*.5f),49,.104f,seed%3==1?1.42f:.87f);
 box(0,.26f,.16f,half*2,.55f,.472f,basalt);
 for(int l=0;l<levels;l++){
    int cells=half>5.6f?5:4;float cell=(half*2-.48f)/cells;float y=l*3.66f;
    for(int k=0;k<cells;k++){
       float x=(k+.5f-cells*.5f)*cell;V f=pos(x,y+(l?1.86f:1.58f),.133f);
       int style=(seed*11+l*5+k/2)%8;
       panel(g,f,r*(cell*.476f),Y*(l?1.16f:1.27f),32+style,.877f+.328f*unit(seed*117+l*5+k));
       box(x-cell*.5f,y+1.68f,.228f,.147f,3.39f,.258f,oldTimber);
       box(x,y+(l?.669f:.316f),.219f,cell,.096f,.25f,honey);
    }
    for(float s:{-1.f,1.f}){
       box(s*(half-.145f),y+1.83f,.22f,.369f,3.67f,.49f,scarlet);
       box(s*(half-.146f),y+3.11f,.42f,.52f,.19f,.71f,honey);
       box(s*(half-.146f),y+3.36f,.571f,.71f,.24f,1.03f,redRail);
    }
    box(0,y+3.47f,.403f,half*2,.571f,.718f,garnet);
    panel(g,pos(0,y+3.51f,.779f),r*(half-.141f),Y*.197f,46+seed%2,.577f);
    g.sheet(pos(-half,y+3.97f,.19f),pos(half,y+3.97f,.19f),pos(half,y+3.45f,1.59f),pos(-half,y+3.45f,1.59f),art(48,.014f));
    box(0,y+3.45f,1.58f,half*2,.112f,.12f,lit(warm,1.72f));
    if(l){
       box(0,y+.37f,.79f,half*2,.193f,1.65f,ebony);
       box(0,y+1.09f,1.531f,half*2,.13f,.145f,scarlet);
       for(int k=0;k<=14;k++)box((k/7.f-1)*half,y+.695f,1.538f,.075f,.733f,.081f,redRail);
    }
 }
 hip(g,pos(0,height,-3.84f),half+.417f,5.372f,1.96f,yaw,5,2.56f);
 sign(g,pos(0,3.29f,1.735f),r*(half*.474f),1.23f,id,1.48f);
 for(float s:{-1.f,1.f}){
    auto o=pos((half-1.04f)*s,2.799f,1.48f);
    g.pole(o,o+Y*.646f,.024f,honey,4);ball(g,o,.397f,seed%5==0);
    sc.points.push_back({o,seed%5==0?warm:Peach,.462f});
 }
 if(seed%3){
    V pole=pos(half*.73f,6.34f,.35f);
    g.timber(pole,pole+n*2.76f,.12f,.17f,honey);
    V end=pole+n*2.034f-Y*1.226f;
    sign(g,end,n*.462f,2.322f,56+seed%8,1.91f);
    panel(g,end-cross(Y,n)*.107f,-n*.448f,Y*1.109f,56+seed%8,1.96f);
 }
 sc.lamps.push_back({pos(0,3.23f,3.11f),warm,23});
}
void food(Scene& sc,V o,float side,int seed){
 auto& g=sc.mesh;
 V f=-X*side,r=-Z*side;
 auto pos=[&](float x,float y,float z){return o+r*x+Y*y+f*z;};
 g.box(pos(0,.54f,0),{1.91f,1.06f,4.315f},oldTimber,0,1.33f);
 g.box(pos(0,1.11f,.04f),{2.25f,.117f,4.507f},garnet);
 for(float k:{-1.f,1.f}){
    g.pole(pos(1.973f*k,0,-.672f),pos(1.973f*k,2.881f,-.672f),.081f,redRail,6);
    g.timber(pos(1.973f*k,2.9f,-.766f),pos(1.973f*k,2.453f,1.49f),.118f,.16f,oldTimber);
    ball(g,pos(1.83f*k,2.216f,1.2f),.252f,seed%2);
 }
 g.sheet(pos(-2.34f,3.109f,-1.24f),pos(2.34f,3.109f,-1.24f),pos(2.34f,2.636f,1.54f),pos(-2.34f,2.636f,1.54f),art(54+seed%2,.12f));
 g.box(pos(0,2.62f,1.554f),{.087f,.081f,4.676f},lit(warm,2.34f));
 sign(g,pos(0,2.643f,1.604f),r*1.251f,.609f,8+seed%16);
 panel(g,pos(0,.594f,.969f),r*2.01f,Y*.39f,46+seed%2,.58f);
 for(int j=-1;j<=1;j++){
    V base=pos(j*1.34f,1.167f,.37f);
    g.pole(base,base+Y*.217f,.51f,honey,10,.567f);
    g.pole(base+Y*.195f,base+Y*.223f,.48f,garnet,10);
    for(int k=0;k<7;k++){
       V p=base+Y*.244f+(k?polar(tau*k/6)*.322f:V{});
       if(seed%3==2){
          g.pole(p,p+Y*.71f,.012f,honey,4);
          for(int m=0;m<3;m++)g.pearl(p+Y*(.28f+.153f*m),{.083f,.085f,.083f},redRail,5,3);
       }else g.pearl(p,{.134f,.102f,.134f},(j+seed)%2?chalk:honey,6,3);
    }
 }
 sc.lamps.push_back({pos(.31f,2.238f,1.26f),warm,5.6f});
}
void screenTree(Scene& sc,V p,int seed,bool luminous){
 auto& g=sc.mesh;Rng r{unsigned(seed+63)};
 float size=luminous?1.57f:.94f;
 float baseRadius=luminous?2.34f:.59f;
 g.pole(p,p+Y*.62f,baseRadius,basalt,luminous?24:12);
 g.pole(p+Y*.58f,p+Y*.696f,baseRadius*1.06f,honey,luminous?24:12);
 V base=p+Y*.68f;
 Surface bark{{.734f,.468f,.28f},2,.041f,.658f};
 V fork=base+V{.19f,1.57f,-.11f}*size;
 V crotch=base+V{-.041f,2.26f,.19f}*size;
 g.pole(base,fork,.254f*size,bark,9,.177f*size);
 g.pole(fork,crotch,.191f*size,bark,8,.127f*size);
 if(luminous){
    for(int j=0;j<11;j++)g.pole(base+polar(j*2.4f)*r.range(.91f,1.91f),lerp(base,fork,.39f),.047f,bark,6,.18f);
    for(int i=0;i<64;i++){
       float u=i/64.f;
       V q=lerp(base,fork,u)+polar(u*19.24f)*lerp(.42f,.304f,u);
       sc.points.push_back({q,warm,.158f});
    }
 }
 auto leaves=[&](V twig,V dir,V tint){
    // Curved leaf sprays on each terminal stem. Gaps between individual leaves
    // let the lit windows and the night sky show through the crown.
    V side=norm(cross(Y,dir));
    V anchor=twig;
    int blades=luminous?10:7;
    float scale=luminous?1.04f:1.12f;
    for(int j=0;j<blades;j++){
       float u=float(j)/blades,s=j%2?-1.f:1.f;
       V middle=twig+(dir*(u*.37f)-Y*(.042f*u*u))*scale;
       V target=middle+(dir*r.range(.074f,.266f)+side*(s*r.range(.081f,.26f))+Y*r.range(-.23f,.113f))*scale;
       V q=lerp(middle,target,.48f)+Y*.037f;
       V axis=norm(cross(target-middle,side*.55f+Y))*r.range(.033f,.076f);
       Surface m{tint*r.range(.44f,1.46f),0,.024f,.57f,luminous?.26f:.062f};
       g.sheet(middle,q+axis,target,q-axis,m);
       if(luminous&&j%4==0)sc.points.push_back({target,lerp(tint,Silver,.34f),r.range(.079f,.198f)});
       anchor=middle;
    }
    if(luminous)g.pole(twig,anchor,.012f,bark,3,.003f);
 };
 int limbs=luminous?16:8;
 for(int j=0;j<limbs;j++){
    float u=j/float(limbs-1),phi=j*2.399963f;
    V dir=polar(phi),side=polar(phi+pi*.5f);
    V start=lerp(fork,crotch,sat(.134f+u*.957f));
    V knuckle=start+(dir*r.range(.53f,.88f)+Y*(.51f+u*.814f))*size;
    V palm=knuckle+(dir*(1.03f-.73f*u)+side*r.range(-.42f,.48f)+Y*(.316f+u*.75f))*size;
    g.pole(start,knuckle,.104f*size,bark,6,.071f*size);
    g.pole(knuckle,palm,.073f*size,bark,5,.031f*size);
    if(luminous){
       for(int h=0;h<21;h++){
          float progress=h/20.f;
          V lamp=progress<.5f?lerp(start,knuckle,2*progress):lerp(knuckle,palm,2*progress-1);
          sc.points.push_back({lamp+polar(1.041f*h)*(.186f-.122f*progress),h%4?Ice:Silver,.114f});
       }
    }
    for(int s=0;s<(luminous?5:3);s++){
       float d=r.range(-1.31f,1.31f);
       V branch=polar(phi+d);
       V joint=s>=2?palm:lerp(knuckle,palm,r.range(.11f,.73f));
       V end=joint+(branch*r.range(.431f,.94f)+Y*r.range(.103f,.771f))*size;
       g.pole(joint,end,.033f*size,bark,4,.011f*size);
       V tint=luminous?lerp(V{.021f,.119f,.42f},j%3?V{.133f,.397f,1}:Violet,r.f()):
               lerp(V{.096f,.16f,.049f},V{.504f,.193f,.047f},r.f());
       for(int a=0;a<(luminous?8:5);a++){
          V shoot=norm(branch+r.sphere()*1.54f);
          V point=lerp(joint,end,.46f+.077f*a)+shoot*r.range(.144f,.552f)*size;
          g.pole(lerp(joint,end,.46f+.077f*a),point,.013f*size,bark,3,.004f*size);
          leaves(point,shoot,tint);
       }
       if(luminous){
          float h=r.range(.47f,2.39f);
          V silk=end-Y*h+branch*.142f;
          g.pole(end,silk,.009f,ebony,3);
          for(int i=0;i<11;i++){
             V pt=lerp(end,silk,float(i)/10);
             sc.points.push_back({pt,i%4?lerp(Ice,Violet,u):Silver,.13f});
          }
          if(s%2==0){
             g.pole(silk-Y*.098f,silk+Y*.044f,.038f,honey,5);
             V a=silk-Y*.079f,b=a-Y*.347f+dir*.079f,c=b-Y*.204f+side*.063f;
             g.sheet(a-side*.052f,a+side*.052f,b+side*.048f,b-side*.048f,redRail);
             g.sheet(b-side*.048f,b+side*.048f,c+side*.041f,c-side*.041f,scarlet);
             g.timber(b-side*.049f,b+side*.049f,.009f,.023f,honey);
          }
       }
    }
    if(!luminous&&j%2==0){
       g.pole(palm,palm-Y*.91f,.009f,ebony,4);
       ball(g,palm-Y*1.06f,.153f);sc.points.push_back({palm-Y*1.06f,warm,.211f});
    }
 }
 if(luminous)sc.lamps.push_back({base+Y*4.82f+X*1.411f,Ice,61});
}
void gate(Scene& sc){
 Geo& g=sc.mesh;
 for(float x:gatePost)for(float k:{-1.f,1.f}){
    V b={x*k,paving,gateZ};
    g.pole(b,b+Y*10.39f,.392f,redRail,16);
    for(float h:{.21f,.59f,6.31f,7.788f,8.36f,9.31f})
       g.pole(b+Y*(h-.087f),b+Y*(h+.087f),h<1?.578f:.463f,h<1?basalt:honey,12);
    g.pole(b+V{.157f*k,7.35f,0},b+V{.41f*k,11.59f,0},.171f,honey,9,.094f);
    g.pole(b+Y*9.51f,b+Y*11.31f,.061f,honey,6);
    for(int j:{1,2,3})ball(g,b+V{-.726f*k,5.94f-j*1.07f,0},.431f,j==2);
    sc.lamps.push_back({b-Y*.63f-Z*1.34f+Y*4.68f,Peach,28});
 }
 for(int i=-1;i<=1;i++){
    float h=i?7.81f:9.39f,half=i?4.17f:6.894f;
    V b={9.3f*i,paving,gateZ};
    for(float y:{h-2.49f,h-1.21f,h-.29f}){
       g.box(b+Y*y,{half*2,.641f,1.174f},redRail);
       for(float k:{1.f,-1.f})
          panel(g,b+Y*y+Z*(k*.59f),X*(-k*half),Y*.276f,46+int(y)%2,.66f);
    }
    for(int j=-4;j<=4;j++){
       V o=b+X*(j*half*.194f)+Y*(h-3.34f);
       drum(g,o,.276f,.821f,42,8,2.73f);
       g.box(o+Y*3.01f,{.48f,.684f,1.791f},honey);
    }
    hip(g,b+Y*h,half,2.338f,1.98f,0,9,3.46f);
    if(i==0){
       for(float k:{1.f,-1.f})sign(g,b+Y*(h-1.38f)+Z*(k*.95f),X*(-k*3.967f),1.975f,0,2.33f);
       g.box(b+Y*(h+2.3f),{7.2f,2.18f,2.61f},redRail);
       for(float k:{-1.f,1.f}){
          panel(g,b+Y*(h+2.37f)+Z*(k*1.316f),X*(-k*3.46f),Y*.756f,45,2.04f);
          sign(g,b+Y*(h+2.42f)+Z*(k*1.424f),X*(-k*1.68f),1.65f,1);
       }
       hip(g,b+Y*(h+3.47f),5.51f,2.36f,1.96f,0,9);
    }
 }
 for(int r=0;r<7;r++){
    V start={0,7.34f,gateZ+3.61f+r*2.57f};
    g.box(start,{30,.183f,.181f},redRail);
    for(int j=-9;j<=9;j++){
       V o=start+V{1.517f*j,-1.027f+.0084f*j*j,0};
       g.pole(o,o+Y*1.09f,.014f,honey,4);
       if(abs(j)<=5)drum(g,o,.307f,.866f,(r+j+12)%4==1?41:42,8);
       else ball(g,o,.367f,(j+r)%2);
    }
    for(float s:{-1.f,1.f})sc.lamps.push_back({start+V{s*4,-1.39f,0},warm,23});
 }
}

void arch(Scene& sc,int index){
 Geo& g=sc.mesh;
 float z=bridges[index],half=bridgeWidth(index);
 bool covered=index==3,red=index==0;
 Surface body=red?redRail:chalk,stone=red?garnet:brick;
 V tone=red?V{1,.019f,.011f}:covered?V{.048f,.299f,1}:warm;
 auto point=[&](float x,float s){return V{x,deck(index,x),z+half*s};};
 // Actual underside clearances follow the same deck as the walkable collision.
 auto lower=[&](V p){
    float x=fabsf(p.x);
    float archTop=(index==2?5.82f:6.232f)*sqrtf(sat(1-(x/15.9f)*(x/15.9f)));
    p.y=min(p.y-.637f,archTop);
    return p;
 };
 int bays=48;
 for(int i=0;i<bays;i++){
    float x=-edge+2*edge*i/bays,dx=2*edge/bays;
    V a=point(x,-1),b=point(x+dx,-1),c=point(x+dx,1),d=point(x,1);
    g.sheet(a,b,c,d,covered?plank:pavingMat,dx/1.76f,half*1.136f);
    g.sheet(lower(a),lower(b),lower(c),lower(d),stone);
    for(float s:{-1.f,1.f}){
       V u=point(x,s),v=point(x+dx,s),l=lower(u),r=lower(v);
       g.sheet(u,v,r,l,body,.414f,1);
       g.timber(u-Y*.091f,v-Y*.091f,.168f,.176f,body);
       g.timber(l,r,.19f,.154f,lit(tone,red?1.473f:3.681f));
       if(covered)g.timber(l+Y*.276f,r+Y*.276f,.209f,.063f,lit(Ice,2.03f));
       g.timber(u+Y*1.057f,v+Y*1.057f,.162f,.17f,body);
       g.timber(u+Y*.966f,v+Y*.966f,.157f,.059f,lit(warm,2.29f));
       g.timber(u+Y*.215f,v+Y*.215f,.101f,.08f,body);
       g.box(u+Y*.565f,{.11f,1.124f,.127f},body);
       V middle=(u+v)*.5f;
       g.box(middle+Y*.588f,{.051f,.749f,.078f},body);
       if(i%4==0&&i!=bays/2){
          g.box(u+Y*.72f,{.184f,1.442f,.182f},body);
          g.box(u+Y*1.323f,{.297f,.129f,.28f},honey);
          g.box(u+Y*1.55f,{.223f,.316f,.207f},lit(warm,2.4f));
          g.box(u+Y*1.741f,{.33f,.094f,.33f},roofMat);
          sc.points.push_back({u+Y*1.54f,warm,.339f});
          if(i%8==0)sc.lamps.push_back({u+Y*1.65f-Z*(.19f*s),warm,6.5f});
       }
    }
 }
 if(!covered)return;
 for(float s:{-1.f,1.f}){
    for(int k=-5;k<=5;k++){
       V u=point(k*3.f,s*.883f);
       g.pole(u,u+Y*4.66f,.173f,scarlet,8);
       g.pole(u+Y*3.983f,u+Y*4.27f,.233f,honey,8);
       drum(g,u+Z*(.929f*s)+Y*3.71f,.327f,.979f,41,10);
       if(k<5){
          V v=point(k*3.f+3,s*.883f);
          g.timber(u+Y*4.36f,v+Y*4.36f,.347f,.447f,redRail);
          g.timber(u+Y*4.15f,v+Y*4.15f,.38f,.096f,lit(warm,2.8f));
          g.sheet(u+Y*4.53f+Z*(1.66f*s),v+Y*4.53f+Z*(1.66f*s),
              v+Y*6.98f-Z*(4.96f*s),u+Y*6.98f-Z*(4.96f*s),art(48,.036f));
          g.timber(u+Y*4.53f+Z*(1.66f*s),v+Y*4.53f+Z*(1.66f*s),.227f,.13f,lit(warm,4.4f));
       }
    }
    sign(g,{0,deck(index,0)+3.64f,z+s*5.46f},-X*(s*2.15f),1.169f,7);
 }
 // The gallery ceiling is visible to a pedestrian. Layer transverse beams,
 // warm slotted soffits and inset gold coffers below the upper pavilion.
 const float height=deck(index,0)+4.292f;
 for(int i=-5;i<=5;i++){
    float x=3.f*i,landing=deck(index,x);
    V o{x,landing+4.24f,z};
    g.timber(o-Z*5.14f,o+Z*5.14f,.284f,.322f,garnet);
    g.timber(o-Y*.134f-Z*5.12f,o-Y*.134f+Z*5.12f,.296f,.058f,honey);
    for(float side:{-1.f,1.f}){
       V foot=o+Z*(side*4.91f)-Y*.99f;
       g.timber(foot,foot+Y*.941f-Z*(1.28f*side),.196f,.264f,redRail);
       g.timber(foot,foot+Y*.877f-Z*(1.098f*side),.246f,.098f,honey);
    }
    if(abs(i)>=3)continue;
    for(int j=-2;j<=2;j++){
       V p{x*.871f,height,z+j*2.612f};
       g.box(p,{2.597f,.098f,2.597f},ebony);
       panel(g,p-Y*.052f,-X*1.194f,Z*1.194f,44,.216f);
       for(float k:{-1.f,1.f}){
          g.timber(p+Z*(k*1.209f)-X*1.211f-Y*.073f,p+Z*(k*1.209f)+X*1.211f-Y*.073f,.055f,.048f,honey);
          g.timber(p+X*(k*1.209f)-Z*1.211f-Y*.073f,p+X*(k*1.209f)+Z*1.211f-Y*.073f,.055f,.048f,honey);
       }
       if(!i||!j){
          drum(g,p-Y*.284f,.234f,.357f,42,9,.86f);
          sc.points.push_back({p-Y*.492f,warm,.19f});
       }
    }
 }
 for(int i=-5;i<5;i++)for(int j=-3;j<=3;j++){
    V a=point(i*3.f,.226f*j)+Y*4.47f,b=point((i+1)*3.f,.226f*j)+Y*4.47f;
    g.sheet(a-Z*.62f,a+Z*.62f,b+Z*.62f,b-Z*.62f,oldTimber,.5f,1.46f);
    g.timber(a-Z*.607f-Y*.091f,b-Z*.607f-Y*.091f,.137f,.197f,garnet);
    if(abs(j)==3)g.timber(a-Y*.143f,b-Y*.143f,.049f,.055f,lit(warm,1.74f));
 }
 for(int j=0;j<3;j++){
    float w=6.9f-1.336f*j;
    V p={0,deck(index,0)+4.48f+j*3.52f,z};
    g.box(p+Y*1.31f,{2*w,2.697f,2*w},redRail);
    for(float s:{-1.f,1.f}){
       for(int k=-2;k<=2;k++){
          panel(g,p+V{w*k*.39f,1.417f,w*s}+Z*(s*.019f),X*(w*.179f),Y*1.069f,34+(j+k+2)%3,1.78f);
          panel(g,p+V{w*s,1.417f,w*k*.39f}+X*(s*.019f),Z*(w*.18f),Y*1.069f,34+(j+k+2)%3,1.69f);
       }
    }
    hip(g,p+Y*2.74f,w+1.326f,w+1.317f,j==2?2.75f:1.818f,0,10,4.03f);
 }
}
void theatre(Scene& sc){
 auto& g=sc.mesh;
 V base{29.f,paving,stageZ};
 g.box(base+V{4,.419f,0},{8,.838f,19.35f},redRail);
 g.box(base+V{4,.881f,0},{8.38f,.118f,19.36f},honey);
 for(int i=0;i<4;i++){
    V p=base+X*(.34f+i*.662f)+Y*(1.017f+i*3.196f);
    float h=9.42f-i*1.637f;
    g.box(p+V{3.4f,1.6f,0},{4.48f,3.3f,h*2},garnet);
    for(int j=-3;j<=3;j++){
       float z=h*j/3.3f;
       panel(g,p+V{1.148f,1.575f,z},-Z*(h*.145f),Y*1.448f,32+(i?i:7),i?1.414f:.664f);
       g.pole(p+Z*z,p+Z*z+Y*3.23f,.139f,redRail,10);
       drum(g,p+V{-.78f,2.31f,z},.34f,.892f,(i+j)%3?41:42,10,2.289f);
       if(i)g.box(p+V{-.14f,.41f,z},{.092f,.687f,.11f},honey);
    }
    panel(g,p+V{-.19f,2.96f,0},-Z*h,Y*.214f,46+i%2,1.282f);
    g.box(p+V{-.26f,.07f,0},{.311f,.109f,h*2},lit(warm,2.71f));
    hip(g,p+V{2.4f,3.181f,0},h+1.88f,3.58f,1.92f,pi*.5f,9,2.8f);
 }
 sign(g,base+V{-.954f,5.011f,0},-Z*3.174f,1.54f,24,2.1f);
 for(float k:{-1.f,1.f}){
    for(int i=0;i<3;i++)ball(g,base+V{-.292f,2.93f+1.244f*i,k*8.941f},.613f);
    sc.lamps.push_back({base+V{-.18f,3.68f,k*5.69f},Peach,35});
 }
}
void pier(Scene& sc,int i){
 auto& g=sc.mesh;float z=quays[i];
 g.box({-16.15f,paving*.5f,z},{3.72f,paving,7.5f},plank,0,2.11f);
 for(float s:{1.f,-1.f}){
    g.box({-16.19f,paving+.06f,z+s*3.633f},{3.78f,.143f,.15f},honey);
    g.pole({-17.31f,paving,z+3.442f*s},{-17.31f,5.44f,z+3.442f*s},.114f,redRail,8);
    drum(g,{-16.69f,4.27f,z+3.39f*s},.27f,.84f,42,10);
    sc.points.push_back({{-16.69f,4.27f,z+3.39f*s},Amber,.41f});
 }
 for(float k:{-1.f,1.f})sign(g,{-17.31f+k*.22f,5.02f,z},Z*(k*2.24f),1.096f,i?25+i:3,2.1f);
 hip(g,{-17.31f,5.67f,z},4.26f,1.06f,.916f,pi*.5f);
 sc.lamps.push_back({{-16.637f,4.1f,z},warm,18});
}
constexpr V hub{12.f,64.f,553.f};
constexpr float wheelRadius=57;
// The back streets continue out to a tree belt. Only the central walking
// district is interactive. Far blocks are batched behind it for the high camera.
void outskirts(Geo& g){
 Rng r{37015};
 constexpr Surface bank{{.068f,.094f,.071f},0,.021f,.85f},
    tarmac{{.078f,.086f,.103f},0,.05f,.71f};
 g.box({0,-.28f,-384},{2970,2.32f,694},bank);
 g.box({0,-.196f,1102},{2970,1.87f,946},bank);
 for(float s:{-1.f,1.f}){
    g.box({s*731.96f,-.134f,224},{1396,2.12f,521},bank);
    g.box({s*862,-.123f,564},{1132,2.1f,180},bank);
    g.box({s*65.6f,.94f,226},{15,.13f,542},tarmac);
    g.box({s*182.f,.94f,232},{12,.13f,552},tarmac);
    g.box({s*181.f,.78f,483},{285,.914f,5},basalt);
    for(int l=0;l<4;l++){
       float z=483+l*6;
       float width=(4-l)*26.f;
       g.box({s*(295+width*.5f-82+16*l),-.44f,z},{width+54,2.25f,11},bank);
    }
    for(int j=0;j<47;j++){
       float z=-41+11.42f*j;
       if(j%2==0){
          g.box({s*65.6f,1.026f,z},{.13f,.016f,6.57f},chalk);
          for(float b:{-1.f,1.f}){
             V p={s*(65.6f+b*6.04f),1,z};
             V lamp=p+Y*8.26f-X*(s*b*1.91f);
             g.pole(p,p+Y*8,.095f,steel,4,.06f);
             g.timber(p+Y*7.99f,lamp,.084f,.079f,steel);
             g.box(lamp,{.688f,.145f,.274f},lit(warm,1.9f));
             g.box(p-Y*.016f-X*(s*b*1.84f),{5.88f,.079f,8.84f},lit(warm,.083f));
          }
       }
       for(float b:{58.4f,74.f,167.f}){
          V pos={s*b,0,z};
          for(int a=0;a<3;a++){
             V q=pos+r.jitter()*6+Y*4.63f;
             g.pearl(q,{r.range(2,4.61f),r.range(2,5.9f),r.range(2,4.26f)},bank.tint(r.range(.61f,1.65f)),5,3);
          }
       }
    }
    for(int row=0;row<7;row++){
       for(int i=0;i<19;i++){
          if(i%5==4||r.f()<.113f)continue;
          float x=91+row*46.f+(row>1?21:0);
          float z=-81.f+30.3f*i;
          float w=r.range(8.6f,16.3f),d=r.range(9.f,12.75f);
          float h=r.range(6,16)+r.range(.36f,1.02f)*(row>1?45:6);
          V center={x*s,h*.5f,z};
          Surface wall=brick.tint(r.range(.39f,.92f));
          g.box(center,{2*w,h,d*2},wall);
          V rear=center-Z*(d+.024f);
          int slot=50+(i+row)%4;
          float energy=r.range(.112f,.41f);
          int stacks=max(1,int(h/14));
          for(int j=0;j<stacks;j++){
             V dy=Y*((j+.5f)/stacks-.5f)*h;
             panel(g,rear+dy,X*(w*.989f),Y*(h*.492f/stacks),slot,energy);
             panel(g,center-X*(s*(w+.031f))+dy,-Z*(s*d*.98f),Y*(h*.483f/stacks),slot,energy);
          }
          g.box(center+Y*(h*.5f+.16f),{2*w+.422f,.39f,d*2+.52f},roofMat);
          g.box(center+Y*(h*.5f+1.032f),{7,2,6},wall);
          if(i%4==0)g.timber(rear+Y*(h*.5f)-X*w,rear+Y*(h*.5f)+X*w,.093f,.091f,lit(i%3?warm:Ice,.941f));
       }
    }
 }
}
void lake(Scene& sc){
 auto& g=sc.mesh;
 for(float side:{-1.f,1.f}){
    for(float k:{-1.f,1.f}){
       V a=hub+V{29*k,-63,side*9.56f},b=hub+Z*(side*1.797f);
       g.pole(a,b,1.69f,chalk,12,1.3f);
       g.timber(a-Z*1.49f,b-Z*1.22f,.477f,.461f,lit(frost,3.41f));
       g.box(a,{7.87f,2.8f,5.94f},basalt);
    }
    V p{side*85,-.16f,519};
    g.pole(p,p+Y*1.88f,23,basalt,36,21);
    for(int j=0;j<5;j++){
       V o=p+polar(j*tau/5)*14+Y*1.89f;
       for(float k:{-1.f,1.f})for(float m:{-1.f,1.f}){
          V q=o+V{k*3,0,m*3};
          g.pole(q,q+Y*4,.258f,scarlet,9);
          ball(g,q+Y*3.29f,.42f);
       }
       hip(g,o+Y*4,4.93f,4.93f,2.54f,0,6,3.71f);
    }
    for(int j=0;j<(side>0?3:9);j++){
       V o=p+Y*(1.41f+j*5.9f);
       float w=5.42f-j*.209f;
       g.box(o+Y*2.46f,{w*2,4.91f,w*2},redRail);
       for(float k:{-1.f,1.f}){
          panel(g,o+Y*2.76f+Z*(k*(w+.024f)),X*(w*.922f),Y*1.74f,34,1.51f);
          panel(g,o+Y*2.76f+X*(k*(w+.024f)),Z*(w*.922f),Y*1.74f,34,1.51f);
       }
       hip(g,o+Y*4.91f,w+1.65f,w+1.65f,2.41f,0,6,2.73f);
    }
 }
 // Distant buildings and the other bank give the open lake a skyline.
 g.box({0,-.54f,624},{2920,2.44f,37},basalt);
 Rng gen{2325};
 for(int i=0;i<98;i++){
    float x=gen.range(-540,540),h=gen.range(11,69),z=gen.range(634,777);
    V o{x,h*.5f,z};
    float a=gen.range(6,18);
    g.box(o,{2*a,h,29},roofMat);
    for(int j=0;j<3;j++)
       panel(g,o+V{0,(j-1)*h/3,-14.51f},X*(a*.976f),Y*(h*.156f),50+i%4,.329f);
    g.box(o+Y*h*.5f,{2*a,.117f,29},lit(i%3?warm:Teal,.711f));
 }
 for(int i=0;i<14;i++){
    V p={-190.f+29*i,0,609};
    g.pole(p,p+Y*9.61f,.141f,iron,6);
    sc.points.push_back({p+Y*9.61f,warm,1.46f});
 }
}

void build(Scene& sc){
 auto& g=sc.mesh;
 g.points.reserve(1510000);g.indices.reserve(2210000);
 g.box({0,paving*.5f-.189f,(south+waterStart)*.5f},{front*2,paving+.378f,waterStart-south},pavingMat,0,2.81f);
 // A long stone pavement, a thin marble curb and recessed wet granite at the waterline.
 for(float side:{-1.f,1.f}){
    g.box({side*(edge+front)*.5f,paving*.5f-.19f,(waterStart+north)*.5f},{front-edge,paving+.38f,north-waterStart},pavingMat,0,2.8f);
    for(float z=waterStart;z<north;z+=14){
       g.box({side*18.041f,.43f,z+7},{.24f,1.732f,14},brick,0,2.11f);
       g.box({side*18.03f,1.27f,z+7},{.216f,.176f,14},basalt);
       g.box({side*18.023f,1.2f,z+7},{.276f,.053f,14},lit(warm,1.22f));
       for(float x:{22.f,27.f})g.box({side*x,paving+.001f,z+7},{.217f,.01f,14},basalt);
    }
    float start=waterStart;
    for(float z=waterStart;z<north+.1f;z+=.25f){
       if(crossing(z,-.06f)>=0||(side<0&&quay(z,-.07f)>=0)||z>=north){
          if(z-start>.49f)streetRail(g,{side*edge,paving,start},{side*edge,paving,z},garnet);
          start=z+.25f;
       }
    }
    streetRail(g,{side*edge,paving,north},{side*front,paving,north},basalt,true);
    for(int i=0;i<towerCount;i++){
       float z=towerZ(i);
       tower(sc,side,z,i);
       if(stall(int(side),i))food(sc,{side*30.65f,paving,z},side,i+(side>0?9:0));
       else if(!reservedBay(int(side),z))
          screenTree(sc,{side*30.65f,paving,z},i,false);
       // Pair strings of lamps over the promenade instead of an opaque ceiling.
       if(i%2==0&&fabsf(z-treeZ)>14&&fabsf(z-stageZ)>13){
          V a={side*post,10.1f,z},b={side*front,8.72f,z-5};
          g.rope(a,b,1.34f,.026f,ebony,11);
          for(int k=0;k<8;k++){
             float u=(k+1)/9.f;V q=lerp(a,b,u)-Y*(.361f+1.34f*4*u*(1-u));
             g.pole(q,q+Y*.374f,.015f,honey,4);
             ball(g,q,.289f,(k+i)%3==1);
          }
       }
    }
    for(int i=0;i<37;i++){
       float z=-30+i*14.f;
       if(side>0&&fabsf(z-stageZ)<14)continue;
       int seed=76+i+(side>0?19:1);
       house(sc,{side*front,paving,z},side*pi*.5f,6.84f,8+(seed*5)%16,seed%5<2?3:2,seed);
       float h=13+unit(seed+38)*10;
       g.box({side*49,h*.5f,z},{13,h,15},brick,0,2.43f);
       panel(g,{side*42.467f,h*.5f,z},-Z*(side*7),Y*(h*.49f),50+i%4,.42f);
       hip(g,{side*49,h,z},8.04f,7.48f,2.49f,side*pi*.5f,3,1.71f);
    }
    // Long rows of stalls facing the entrance aisle.
    for(int j=0;j<6;j++){
       float z=-28.f+5.34f*j;
       food(sc,{side*23.386f,paving,z},side,j+4);
       food(sc,{side*24.93f,paving,z},-side,j+11);
    }
    for(int j=0;j<4;j++)house(sc,{side*(4.25f+j*8.5f),paving,south},pi,4.19f,j==2?5:17+j,2,j+6);
    for(float x:{6.f,11.f,16.f}){
       V q{side*x,paving,waterStart};
       g.box(q+Y*.68f,{.409f,1.41f,.41f},basalt);
       g.box(q+Y*1.78f,{.534f,.85f,.487f},lit(warm,1.04f));
       g.box(q+Y*2.234f,{.776f,.1f,.726f},garnet);
       sc.lamps.push_back({q+Y*1.79f-Z*.361f,warm,8.58f});
       sc.points.push_back({q+Y*1.78f,warm,.592f});
    }
 }
 streetRail(g,{-edge,paving,waterStart},{edge,paving,waterStart},garnet);
 for(int i=0;i<4;i++)arch(sc,i);
 for(int i=0;i<3;i++)pier(sc,i);
 gate(sc);theatre(sc);screenTree(sc,{-30.65f,paving,treeZ},782,true);
 for(float k:{-1.f,1.f}){
    V p{k*10.94f,.393f,stageZ};
    g.box(p,{3.14f,.68f,17.8f},garnet);
    for(float s:{-1.f,1.f})g.box(p+X*(s*1.55f),{.121f,.133f,17.8f},lit(Peach,2.14f));
 }
 sc.nearCount=unsigned(g.indices.size());
 outskirts(g);lake(sc);
}
} // namespace hetou
void Scene::oldStreet(){hetou::build(*this);}
#include "hetou_life.inl"
