#pragma once
#include "qa.hpp"
#include "reel.hpp"
namespace trail{
inline void verticalQA(){
 for(int id=0;id<Count;id++){
  int paths=0,wrong=0,wrongDir=0,skips=0;
  float worst=2,deg=0;
  for(float v:{.33f,.60f,1.f,1.35f,2.f,3.f,6.5f})for(int size:{32,62,112})for(int hz:{60,144})for(int setting:{0,56,100}){
   Pet p;p.cfg.theme=id;p.cfg.size=size;p.cfg.power=setting;
   float dt=1.f/hz,total=std::max(1.f,3.25f/v);
   p.reset({412,510});
   for(int i=1;i<=int(total*hz);i++){
    V dot{412,510-round(i*dt*size*v)};
    p.advance(dot,dt);
    if(i*dt<total*.74f)continue;
    if(!p.path.chasing){skips++;continue;}
    float gap=(p.anchor.y-dot.y)/size;
    worst=min(worst,gap);
    if(gap<=0)wrong++;
    float err=abs(wrap(p.view.yaw-pi))/rad;
    if(err>12)wrongDir++;
    deg=max(deg,err);
   }
   paths++;
  }
  printf("vertical #%d x%d | min gap %.3f, %.2f deg off back | below %d wrong angle %d paused %d\n",id,paths,worst,deg,wrong,wrongDir,skips);
  require(paths>0 && !wrong && !wrongDir && !skips && worst>.085f,"slow upward chase misaligned");
 }
}
inline void dragQA(){
 Paint g;Surface s;s.create(g,360,260);
 for(int id=0;id<Count;id++){
  Pet m;m.cfg.size=80;m.cfg.theme=id;
  m.screen=rect(4,31,292,186);V last{};
  float peak=0,peakTime=0,relative=0,peakRTime=0;
  for(int i=0;i<=485;i++){
   simulate(m,i,120.f);
   if(i<346||i%2)continue;
   g.begin();g.clear(White,1);m.paint(g,false,0);check(g.end());
   if(i>346){
    V rel=m.placed-m.tip;
    float diff=(last-rel).len(),sec=i/120.f;
    if(diff>peak){peak=diff;peakTime=sec;}
    if(diff>relative&&i>390&&i<450){relative=diff;peakRTime=sec;}
   }
   last=m.placed-m.tip;
  }
  printf("drag #%d peak relative step %.1f px at %.2f, side change %.1f px at %.2f\n",id,peak,peakTime,relative,peakRTime);
  require(peak<14.f && relative<12.f,"abrupt drag side change");
 }
}
}
