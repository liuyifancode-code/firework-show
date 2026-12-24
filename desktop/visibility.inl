// Static triangles are grouped in construction order. A draw never skips an object
// solely because it is behind the eye. The two shadow maps, mirrored camera and
// six faces of a local light each have their own volume.
vector<Graphics::Group> Graphics::buildBounds(const Scene& scene){
 const auto& g=scene.mesh;
 const auto indexCount=unsigned(g.indices.size());
 vector<Group> groups;
 for(unsigned base=0;base<indexCount;){
    unsigned end=min(base+3*436,base<scene.nearCount?scene.nearCount:indexCount);
    V lo=g.points[g.indices[base]].p,hi=lo;
    for(unsigned i=base+1;i<end;i++){
       auto q=g.points[g.indices[i]].p;
       lo={min(lo.x,q.x),min(lo.y,q.y),min(lo.z,q.z)};
       hi={max(hi.x,q.x),max(hi.y,q.y),max(hi.z,q.z)};
    }
    groups.push_back({base,end,(hi+lo)*.5f,(hi-lo)*.5f+White*.277f});
    base=end;
 }
 return groups;
}
void Graphics::drawStatic(bool shadow,bool local){
 unsigned limit=shadow?scene.nearCount:indexCount;
 if(!cullStatic&&!local){ctx->DrawIndexed(limit,0,0);return;}
 int face=int(data.misc.x)-2;
 V origin=local?data.nearby[0].pos.xyz():shadow?data.focus.xyz():data.eye.xyz();
 V forward=data.forward.xyz(),right=data.right.xyz(),up=data.up.xyz();
 V planes[5]{};
 if(local){
    constexpr V faceDir[]={X,-X,Y,-Y,Z,-Z};
    forward=faceDir[clamp(face,0,5)];
    right=fabsf(forward.x)>.5f?Z:X;up=cross(forward,right);
 }
 if(!shadow||local){
    V x=forward*(local?1.f:data.right.w);
    V y=forward*(local?1.f:data.up.w);
    planes[0]=forward;planes[1]=x+right;planes[2]=x-right;planes[3]=y+up;planes[4]=y-up;
 }else{
    int light=data.misc.x>.5f?1:0;
    planes[0]=data.lightRight[light].xyz();planes[1]=data.lightUp[light].xyz();planes[2]=data.lightDir[light].xyz();
 }
 auto inVolume=[&](const Group& block){
    V relative=block.center-origin;
    auto span=[&](V axis){return fabsf(axis.x)*block.extent.x+fabsf(axis.y)*block.extent.y+fabsf(axis.z)*block.extent.z;};
    if(shadow&&!local){
       for(int i=0;i<3;i++)if(fabsf(dot(relative,planes[i]))>(i==2?.501f:1.001f)+span(planes[i]))return false;
       return true;
    }
    if(local&&(fabsf(relative.x)>12+block.extent.x||fabsf(relative.z)>12+block.extent.z||fabsf(relative.y)>12+block.extent.y))return false;
    for(auto plane:planes)if(dot(relative,plane)<-span(plane))return false;
    return true;
 };
 unsigned start=0,end=0;
 auto flush=[&]{if(end>start){ctx->DrawIndexed(end-start,start,0);staticDrawn+=end-start;}start=end;};
 for(const auto& block:groups){
    if(block.begin>=limit)break;
    if(!inVolume(block))continue;
    if(block.begin!=end){
       if(block.begin-end>1800||end==start){flush();start=block.begin;}
    }
    end=block.end;
 }
 flush();
}
