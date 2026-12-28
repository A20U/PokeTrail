#pragma once
#include "flow.hpp"
namespace trail {
// Start and end a tumble at many phases of the underlying animation.
// Track all joint rotations to catch sudden shortest-arc flips in long tails.
inline void phaseQA(){
 constexpr int hz=120;
 for(int id=0;id<Count;id++)for(int task=0;task<4;++task){
  float peak=0,jerk=0,spike=0,needle=0;int joint=-1,index=0,moment=0,wi=0;
  auto& rig=model(id);
  for(int k=0;k<24;k++){
   Pet p;p.cfg.theme=id;p.reset({370,390});
   float dt=1.f/hz;p.time=k*.111f;p.gait=k/24.f;
   Pulse q;
   for(int i=-33;i<143;i++){
    V next=p.tip;
    if(task==1)next=next+dir(k*.443f)*((k%3+1)*2.7f);
    if(task==2)next=everyday(i*dt+k*.41f+1);
    if(i==-20){
     if(task==3){p.event(Event::Down);p.event(Event::Up);p.event(Event::Down);}
    }
    if(i==-12&&task==3)p.event(Event::Up);
    if(i==0||i==27||i==48)p.event(Event::Wheel,(k%2)?1.f:-1.f);
    Pose prev=p.rig.pose;
    p.advance(next,dt);q.add(p,i*dt+.114f);
    if(i>=0){
     for(int j=1;j<rig.nb;j++){
      auto a=prev[j].rot,b=p.rig.pose[j].rot;
      float d=2.f*acos(min(1.f,abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w)))/rad;
      if(d>peak){peak=d;joint=j;index=k;moment=i;}
     }
    }
   }
   if(q.ddd.peak>jerk){jerk=q.ddd.peak;wi=k;spike=q.ddd.stamp-.114f;}
   needle=max(needle,q.peakTail.peak);
  }
  printf("phase %d/%d joint %d, %.2f deg at %d/%d, jerk %.2f at %d/%.3f, tip %.2f\n",id,task,joint,peak,index,moment,jerk,wi,spike,needle);
  require(peak<34.f&&jerk<2.4f,"discontinuous roll entry or exit");
 }
}
inline void heroQA(){
 Paint g;Surface surf;surf.create(g,int(W),int(H));Studio u;
 for(int i=0;i<Count;i++){
  u.cfg.theme=i;float t=999,b=999,r=999;int top=-1,bottom=-1;
  for(int k=0;k<121;k++){
   u.bounce=k>=108?.52f*(120-k)/12.f:0;
   u.heroTime=k<108?k/13.f:(k-108)*.52f/12;
   u.idleLife.tick(i,u.heroTime,k<108?1/13.f:.52f/12,0);g.begin();
   V pos=u.heroView(g,palette(i,false));check(g.end());
   auto bounds=u.hero.outlineBox;float y=pos.y;
   if(y+bounds.top-56<t){t=y+bounds.top-56;top=k;}
   if(314-y-bounds.bottom<b){b=314-y-bounds.bottom;bottom=k;}
   r=min(r,696-pos.x-bounds.right);
  }
  printf("hero #%d top %.1f / %d, bottom %.1f / %d, right %.1f \n",i,t,top,b,bottom,r);
  require(min(min(t,b),r)>4.f,"preview clipping");
 }
}
}
