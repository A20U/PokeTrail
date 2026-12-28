#pragma once
#include "precision.hpp"
namespace trail{
// Time-varying speed, irregular frame intervals and integer reports on
// a mixed-DPI desktop. Test a curve entered directly from a long stroke.
inline void strokes(){
 for(float period:{.32f,.42f,.54f,.73f,1.23f,2.42f}){
  int nearest=-1,total=0,miss=0,swirl=0,wrongTop=0,erratic=0,n=0,head=0,badPlacement=0;
  float avg=0,peak=0,travel=0,drift=0,maxTurn=0,topGap=100.f,side=0;
  for(int id=0;id<Count;++id)for(int hz:{60,120,165})for(int spin:{-1,1})
   for(int k=0;k<4;++k)for(int display=0;display<2;display++){
    Rng rng{12480u+unsigned(k*7+display*29+spin*15+hz*id)};
    Pet p;p.cfg.theme=id;
    V c{-548,680};float start=pi*.5f*k,S=p.currentSize,scale=display?1.5f:1.f;
    auto center=[&](float t){ return c+V{.027f*S,-.018f*S}*t; };
    auto point=[&](float u){
     float a=tau*u;
     float theta=start+spin*(a+.09f*sin(2*a)+.046f*sin(3*a));
     float r=S*(.5f+.032f*sin(a*1.7f)+.018f*sin(a*3.3f));
     V v=dir(theta)*r;v.y*=.962f;
     V q=(center(u)+v)*scale;
     return V{round(q.x),round(q.y)}/scale;
    };
    V axis=dir(start).perp()*float(spin);
    p.reset(point(0)-axis*285.f);
    // Exercise a full three laps of uninterrupted pursuit during the
    // normal post-tumble cooldown. orbitQA tests the actual fall.

    for(int i=1;i<=hz/2;i++)p.advance(point(0)-axis*(285.f*(1-float(i)/(hz/2))),1.f/hz);
    float t=0,spinSum=0,actual=0,maxR=0;
    bool dizzy=false,broken=false,top=false;
    V prev{},oldRoot{};int local=0;
    while(t<3){
     float dt=rng.range(.75f,1.25f)/hz;
     t+=dt/period;V dot=point(t);V ray=dot-center(t);
     float old=p.path.yaw.a;
     bool link=display&&ray.x>.22f*S,beam=display&&ray.x<-.22f*S;
     if(period<.88f)p.dizzy.age=Dizzy::duration+.01f;
     p.advance(dot,dt,link,beam);
     if(p.tip.x!=dot.x||p.tip.y!=dot.y)badPlacement++;
     float step=wrap(p.path.yaw.a-old);
     if(t<1.05f)continue;
     if(p.anim.type==Act::Dizzy||p.dizzy.active())dizzy=true;
     if(local){
      actual+=wrap(Pursuit::face(ray)-Pursuit::face(prev));spinSum+=step;
      maxTurn=max(maxTurn,abs(step/dt));
      if(step*spin>rad*1.8f)broken=true;
      travel=max(travel,(p.anchor-oldRoot).len()/S);
     }
     prev=ray;oldRoot=p.anchor;local++;
     float err=abs(wrap(p.view.yaw-Pursuit::face(ray)))/rad;
     avg+=err;++n;peak=max(peak,err);
     V norm=p.path.feet-center(t);
     maxR=max(maxR,norm.len()/S);
     side=max(side,abs((p.anchor-center(t)).x)/S);
     if(ray.y<0&&abs(ray.x)<S*.093f){
      head++;float room=(p.anchor.y-p.tip.y)/S;
      if(room<topGap){topGap=room;nearest=id;}
      if(p.tip.y>=p.anchor.y||cos(p.view.yaw)>-.735f)top=true;
     }
    }
    drift=max(drift,maxR);
    if(abs(actual-spinSum)>rad*37.f)miss++;
    if(dizzy)swirl++;if(broken)erratic++;if(top)wrongTop++;
    total++;
   }
  printf("stroke %.2fs x%d: miss %d stutter %d dizzy %d wrongTop %d (%d) minGap %.3f | mean %.1f deg peak %.1f | centre drift %.3f, side %.3f, step %.3f | yaw %.1frad/s, wrong hot %d\n",period,total,miss,erratic,swirl,wrongTop,head,topGap,avg/n,peak,drift,side,travel,maxTurn,badPlacement);
  if(topGap<.07f)printf("closest clearance on %d\n",nearest);
  require(n>0 && head>0 && !miss && !swirl && !erratic && !wrongTop && !badPlacement,"turn direction, gesture or pointer regression");
  // Bound motion relative to the requested speed and the longest frame.
  // A 0.32 second turn on a 60 Hz display can move over 23 degrees at once.
  float allowance=.038f+.040f/period;
  require(avg/n<12.f&&peak<(period<.40f?53.f:32.f)&&drift<.23f&&side<.22f&&topGap>.045f&&travel<allowance,"irregular turn drift");
 }
}
}
