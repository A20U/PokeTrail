#pragma once
#include "qa.hpp"
namespace trail{
inline void circleReport(){
 Paint g;Surface s;s.create(g,328,328);
 constexpr int frames=180;
 V c{164,182};
 for(int id=0;id<Count;id++){
  Pet m;m.cfg.theme=id;m.cfg.size=62;
  m.reset(c-V{31,0});V minpt{10000,10000},maxpt{-10000,-10000};
  float err=0,top=0,back=0,travel=0,speed=0,dist1=0;
  int intersects=0;V old{};
  for(int i=1;i<=2*frames;i++){
   float a=pi+float(i)*tau/frames;V rel=dir(a)*31;V p=c+rel;
   m.advance(p,1/120.f);if(i%2)continue;
   g.begin();g.clear(0xffffff,1);m.paint(g);check(g.end());
   if(i>frames){
    if(occupied(m,m.tip))intersects++;
    minpt.x=min(minpt.x,m.placed.x);minpt.y=min(minpt.y,m.placed.y);
    maxpt.x=max(maxpt.x,m.placed.x);maxpt.y=max(maxpt.y,m.placed.y);
    float difference=abs(wrap(m.view.yaw-Pursuit::face(rel)));
    err+=difference;speed=max(speed,m.fast);
    if(i==frames+46){top=m.placed.y-p.y;back=abs(wrap(m.view.yaw-pi))/rad;}
    travel+=(m.placed-old).len();
   }else if(i>=frames*.25f)dist1=max(dist1,abs(m.placed.x-c.x));
   old=m.placed;
  }
  printf("id=%d | width %.2f height %.2f travelled %.2f | mean bearing %.2f deg | top: pointer above root by %+.1f px, yaw off back %.1f | run %.2f | first arc max x %.1f | overlaps %d\n",
    id,maxpt.x-minpt.x,maxpt.y-minpt.y,travel,err/rad*2/frames,top,back,speed,dist1,intersects);
 }
}
}
