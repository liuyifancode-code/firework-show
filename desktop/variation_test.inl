void Audit::variations(bool samples){
 std::ofstream stats(folder/"styles.csv",std::ios::binary);stats<<"\xEF\xBB\xBF"<<"id,name,design,description,duration,stars,haze,lights,spatial_sum,colour_sum,second_colour,clean\n";
 for(int id=0;id<FX_COUNT;id++){
    std::array<double,4> spatial{},chromatic{};
    int distinct=0;
    for(int k=0;k<4;k++){
       fx::Engine e;
       e.rng.seed=8804018+id;
       Lens cam;
       cam.preset(1);cam.eye.z=110;cam.eye.y=3.45f;cam.pitch=.19f;cam.yaw=-.028f;
       e.design=k;e.launch(id,cam,.5f,id==E_wand?.5f:.35f,1);
       Frame frame;
       double peak=cueTime[id];
       int layered=0;
       bool valid=true;
       for(int j=0;j<5;j++){
          double goal=peak*(j+1)/5;
          while(e.now<goal-.00001)e.step(min(.113,goal-e.now));
          for(auto& p:e.stars){
             auto age=float(e.now-p.born);
             V q=p.position(min(p.life,age),e.wind),rgb=p.burn(age/p.life);
             if(!q.finite()||!rgb.finite()||!p.tail.finite()||age<-.001f)valid=false;
             spatial[k]+=q.x*q.x+.73*q.y*q.y+.0061*q.z*q.z+q.y*1.32+q.x*.461;
             chromatic[k]+=rgb.x*5.23+rgb.y*3.23+rgb.z+1.132;
             layered+=p.change<1.f;probes++;
          }
          for(auto& p:e.puffs)if(p.colored){
             spatial[k]+=p.p.x*p.p.x+.116*p.p.y*p.p.y;
             chromatic[k]+=p.col.x+2.5*p.col.y+3.76*p.col.z;
          }
       }
       e.render(frame,app.cfg,cam);
       if(samples){
          app.g.draw(app.cfg,cam,frame,27.25f);capture(L"v"+to_wstring(id)+L"-"+to_wstring(k));
       }
       bool expressive=frame.sparks.size()+frame.smoke.size()>5;
       if(k>0&&layered<1&&id!=E_wall)valid=false;
       if(id==E_peony)for(auto& p:e.stars)if(p.path==fx::Ballistic&&p.length>0)valid=false;
       for(int j=0;j<80&&(!e.future.empty()||!e.stars.empty()||!e.glows.empty()||!e.jets.empty()||!e.puffs.empty()||!e.platforms.empty()||e.wandUntil>e.now);j++){
          if(id==E_long&&j==8)e.stopSources();
          e.step(.84);
       }
       bool clean=e.stars.empty()&&e.puffs.empty()&&e.jets.empty()&&e.glows.empty()&&e.future.empty()&&e.platforms.empty()&&e.wandUntil<=e.now;
       bool unique=true;
       for(int j=0;j<k;j++)if(abs(spatial[j]-spatial[k])<.01||abs(chromatic[j]-chromatic[k])<.0001)unique=false;
       if(unique)distinct++;
       stats<<id<<","<<utf8(items[id].name)<<","<<k<<","<<utf8(styleName(id,k))<<","<<peak<<","<<frame.sparks.size()<<","<<frame.smoke.size()<<","<<frame.emit.size()<<","<<std::setprecision(13)<<spatial[k]<<","<<chromatic[k]<<","<<layered<<","<<clean<<"\n";
       if(!valid||!unique||!expressive||!clean)report<<"DIAG "<<id<<" version "<<k<<" finite+colour "<<valid<<" geometry+palette "<<unique<<" lit "<<expressive<<" clean "<<clean<<"\n";
       checkThat(valid&&unique&&expressive&&clean,"Edition "+std::to_string(id+1)+"/"+std::to_string(k)+" "+utf8(items[id].name)+" "+utf8(styleName(id,k)));
    }
    fx::Engine w;w.design=4;
    bool rotates=true;
    for(int i=0,last=-1;i<12;i++){
       w.launch(id,Lens{},.5f,.31f);
       if(last==w.lastStyle[id])rotates=false;
       last=w.lastStyle[id];w.clear();
    }
    checkThat(rotates&&distinct==4,"Automatic rotation, no adjacent repeats and four physically different arrangements "+std::to_string(id+1));
    stats.flush();
 }
 fx::Engine w;w.design=1;w.accent=4;
 w.launch(E_chrys,{},.21f,.33f,1,2);w.design=2;w.accent=1;
 w.launch(E_chrys,{},.77f,.33f,1,5);w.step(1.83);
 int left=0,right=0,other=0,curled=0;
 for(auto& s:w.stars)if(s.path!=fx::Launch){
    auto matches=[&](V u,V v){return len(s.head-u)+len(s.second-v)<.001f;};
    if(s.p.x<0&&(matches(Red,Ice)||matches(Ice,Red)))left++;
    else if(s.p.x>0&&(matches(Jade,Gold)||matches(Gold,Jade))){right++;if(s.path==fx::Curl)curled++;}
    else other++;
 }
 report<<"Simultaneous bursts | red and blue "<<left<<" | jade and gold "<<right<<" | curled "<<curled<<" | unexpected "<<other<<"\n";
 checkThat(left>=400&&right>=500&&curled>150&&other==0&&w.art.id==-1,"Simultaneous different styles retain their own delayed burn colours");
}

