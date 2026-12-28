#pragma once
#include "bearings.hpp"
namespace trail{
inline void driveReport(){
 auto sweep=[](V axis,float speed,int style){
  Pet p;p.cfg.theme=0;p.reset({0,0});
  if(style==1)for(int t=0;t<120;t++)p.advance(p.tip-axis*(speed/120),1/120.f);
  V start=p.tip,before=p.anchor,prev=before;
  printf("input %gx%g at %g/s  | at 50 ms intervals | initial %.0f %.0f\n",axis.x,axis.y,speed,p.anchor.x-p.tip.x,p.anchor.y-p.tip.y);
  for(int i=1;i<=84;i++){
   V dot=start+axis*(i*speed/120.f);p.advance(dot,1/120.f);
   if(i%6)continue;
   V rel=p.anchor-dot;
   printf("%3d abs(%4.0f%4.0f) dot%4.0f rel(%4.0f%4.0f) v%5.0f yaw%4.0f orbit%4.0f pace%.2f\n",
    i,(p.anchor-start).x,(p.anchor-start).y,(dot-start).dot(axis),rel.x,rel.y,(p.anchor-prev).dot(axis)*20,
    p.view.yaw/rad,p.path.offset().angle()/rad,p.pace);
   prev=p.anchor;
  }
 };
 sweep({1,0},85,0);sweep({1,0},420,0);sweep({0,-1},420,0);sweep({-1,0},420,1);sweep({0,1},420,1);
}
inline void trackingQA(){
 int paths=0;
 float backwards[6]{};
 float maxOmega=0,spin=0,largestOffset=0,settle=0,maxBack=0,maxStopStep=0;
 for(int id=0;id<Count;id++)for(int rate:{30,60,90,120,144,165,240}){
  float dt=1.f/rate;V home{745,510};
  Pet p;p.cfg.theme=id;p.cfg.size=62;
  auto tick=[&](V pos){
   float old=p.path.yaw.a;p.advance(pos,dt);
   require(pos.x==p.tip.x&&pos.y==p.tip.y,"drifting marker");
   float a=wrap(p.path.yaw.a-old);
   spin+=a;
   maxOmega=max(maxOmega,abs(a/dt));
   require(std::isfinite(a)&&abs(a)<22.f*dt,"angular discontinuity");
   largestOffset=max(largestOffset,(p.anchor-pos).len()/p.currentSize);
  };
  auto march=[&](V direction,float speed,float time){
   // Measure ground travel independently of head height and camera pitch.
   V start=p.tip,prev=p.path.feet;float pulled=0;
   for(int i=1;i<=int(time*rate+.5f);i++){
    V at=start+direction*(i*dt*speed);tick(at);
    V onGround=p.path.feet;
    float reverse=-(onGround-prev).dot(direction);
    pulled=max(0.f,pulled+reverse);maxBack=max(maxBack,pulled);backwards[id]=max(backwards[id],pulled);prev=onGround;
   }
   if(abs(wrap(p.path.yaw.a-Pursuit::face(direction)))>=.056f)printf("bearing #%d %d Hz dir %.2f %.2f yaw%.1f\n",id,rate,direction.x,direction.y,p.path.yaw.a/rad);
   require(abs(wrap(p.path.yaw.a-Pursuit::face(direction)))<.056f,"missed bearing");
   float minPace=speed<120&&(id==Mew||id==Karp)?.23f:.68f;
   require(p.pace>minPace&&p.speed>speed*.78f&&p.speed<speed*1.25f,"missing steps");
   if(speed>280&&(p.anchor-p.tip).dot(direction)>=-25)printf("short gap #%d %d Hz dir %.2f %.2f body %.1f %.1f\n",id,rate,direction.x,direction.y,p.anchor.x-p.tip.x,p.anchor.y-p.tip.y);
   if(speed>280)require((p.anchor-p.tip).dot(direction)<-25,"not behind marker");
  };
  auto stop=[&](int side){
   float when=0;V prev=p.anchor;bool walked=false;
   for(int i=1;i<=rate*2;i++){
    tick(p.tip);
    V difference=p.path.offset()-Pursuit::home(id,p.aim);
    if(i*dt>.71f&&p.pace>.55f&&(p.anchor-prev).len()>.35f)walked=true;
    if(i*dt>.07f)maxStopStep=max(maxStopStep,(p.anchor-prev).len()/dt);
    if(difference.len()>.02f||abs(wrap(p.path.yaw.a-p.path.restYaw))>.055f)when=i*dt;
    prev=p.anchor;
   }
   settle=max(settle,when);
   require(p.pace<.005f&&!p.path.chasing&&!p.path.marching,"feet never settle");
   require(when<1.76f&&side*(p.anchor.x-p.tip.x)>23,"did not reach resting side");
   require(sin(p.path.yaw.a)*side<0,"did not look at marker");
   return walked;
  };
  for(int k=0;k<8;k++){
   V d=dir(k*pi/4);
   p.reset(home);march(d,480,.63f);bool walked=stop(1);
   if(k==0&&!walked)printf("no movement #%d at %d Hz\n",id,rate);
   if(k==0)require(walked,"no follow-through to right");
   p.reset(home);march(d,340,.64f);march(-d,340,.68f);
   stop(1);
   p.reset(home);march(d,370,.59f);for(int i=0;i<int(rate*.19f);i++)tick(p.tip);
   march(d.perp(),425,.71f);stop(1);
   paths+=3;
  }
  for(int s:{-1,1}){
   p.reset(home+V{142,0});
   for(int i=1;i<=3*rate;i++){
    if(i==rate+1)spin=0;
    tick(home+dir(s*tau*i*dt*.5f)*142);
   }
   require(abs(spin+s*tau)<.064f,"full circle lost a turn");
   stop(1);paths++;
  }
  p.screen=rect(0,0,1000,850);
  p.reset({658,405});march({1,0},450,.73f);stop(-1);
  p.reset(home);
  for(int i=0;i<rate;++i){
   tick(home+V{float(i%3)-1,float(i%2)});
   require(!p.path.chasing&&abs(wrap(p.path.yaw.a-p.path.restYaw))<.1f,"chasing jitter");
  }
  p.reset(home);march({1,0},85,1.4f);
  stop(1);
  paths+=3;
 }
 printf("maxBack=%.2f largestOffset=%.2f\n",maxBack,largestOffset);
 require(maxBack<.33f*62&&largestOffset<2.2f,"excessive turn displacement");
 for(float v:backwards)printf(" %.1f",v);printf(" : ground projection in px\n");
 printf("PASS %d paths. Peak turn %.0f deg/s, stop and face %.0f ms, distance %.2f body lengths, backwards %.1f px, stop speed %.0f px/s\n",
   paths,maxOmega/rad,settle*1000,largestOffset,maxBack,maxStopStep);
}
}
