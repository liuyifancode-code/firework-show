#pragma once
#include "core.h"
// The eye and the feet have independent transforms. Orbiting at rest never rotates the entire world.
struct Ignition;
struct Walker{
 V feet{0,1.45f,1.f},velocity{};
 float facing=.13f,walkPhase=0,walk=0,run=0,clock=0,spring=0;
 float yaw=0,pitch=.139f,zoom=1,arm=6.11f;
 int steps=0;
 bool airborne=false;
 float riseSpeed=0,flight=0,landing=0;
 int landings=0;
 bool jump();
 V targetEye{},hand{};
 Lens camera;
 void reset(int id);
 void move(const Settings& s,float dt,float forward,float strafe,bool sprint);
 void updateCamera(const Settings& s,float dt,float aspect);
 void pose(Frame& f,const Settings& s,bool sparkler,const Ignition* local=nullptr);
 void castBody(Frame& f,const Settings& s,float lean);
 void look(float dx,float dy,bool overhead=false);
 static float floor(int id,V p);
 static V allowed(int id,V from,V to);
 static bool sight(int id,V p);
};
