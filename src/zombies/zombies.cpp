#include "zombies.h"
#include "body.h"
#include "kinds.h"
#include "pose.h"
#include "../tools/script.h"
#include "../game/snapshot.h"
#include "../people/life.h"
static int show=-1; static float sx,sy,sz;static ZomPose sp;
void Zombies::init() { zomBodies.init();
  tools::command("zshow",[](const tools::Args&a){ show=(int)a.num(0); sx=(float)a.num(1); sz=(float)a.num(2); sp=ZomPose(); sp.kind=(int)a.num(3,0); sp.move=(ZomMove)(int)a.num(4,0); sp.a=(float)a.num(5,0); sp.speed=(float)a.num(6,0); sp.reach=(float)a.num(7,0); sp.yaw=(float)a.num(8,0);sp.lost=(int)a.num(9,0); sp.phase=(float)a.num(10,1); return std::string();}); }
void Zombies::clear() {}
void Zombies::crumble() {}
void Zombies::step(float) {}
void Zombies::draw(MB &, const Snap &s, const View &) { if(show<0) return; int n=show>=100?1:8, b0=show>=100?show-100:show*8;
 for(int i=0;i<n;i++){ if(b0+i>=ZY_N) break; ZomPose q=sp; q.body=b0+i; q.seed=i*7+3; q.t=s.t; q.p={sx,W.ground(sx,sz+i*1.f,3).y,sz+i*1.0f}; q.phase+=i; ZomDress d; d.body=q.body; if(d.body<=ZY_GIRL){ Rng r(i*31+5); d=zomDress(d.body,r);} ZomLooks l; l.lost=q.lost; l.jaw=zomJaw(q); zomBodies.put(d,zomSkel(q,zomBodies.look[q.body]),q.p,1,l);} }
ZomHit Zombies::ray(vec3, vec3, float) const { return {}; }
bool Zombies::hit(int, ZomPart, vec3, vec3, float, int, int) { return false; }
void Zombies::blast(vec3, float, float, int) {}
void Zombies::burn(vec3, float, float, int) {}
void Zombies::shock(int, float) {}
int Zombies::nearest(vec3, float, vec3, float) const { return -1; }
vec3 Zombies::at(int) const { return {}; }
bool Zombies::alive(int) const { return false; }
void Zombies::noise(vec3, float) {}
int Zombies::count() const { return 0; }
