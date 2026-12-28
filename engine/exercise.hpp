#pragma once
#include "flow.hpp"
namespace trail {
inline void wheelQA(){
 constexpr int hz=120;
 for(int id=0;id<Count;id++){
  Gauge step,change,abrupt;
  float slow=100,quick=0,turnCount=0,finish=0;
  int restarts=0;
  for(int count:{1,7,9,15,32,75,200}){
   Pet m;m.cfg.theme=id;m.reset({360,300});Pulse q;
   int gap=count==1?1:count==7?38:count==9?29:count==15?23:count==32?10:count==75?4:2;
   int end=gap*(count-1),n=end+147;
   float last=m.wheel.angle(),v=0,distance=0;
   for(int i=-40;i<n;i++){
    float t=i/float(hz);
    if(i>=0&&i<=end&&i%gap==0)m.event(Event::Wheel,count==200?.18f:1.f);
    m.advance(m.tip,1.f/hz);q.add(m,t+1);
    auto& w=m.wheel;
    float a=w.angle(),dv=wrap(a-last);last=a;
    distance+=dv/tau;
    if(i>=30&&i<=end){
     slow=min(slow,dv*hz/tau);
     quick=max(quick,dv*hz/tau);
     if(dv<.0001f||w.fold()<.946f)restarts++;
    }
    change.add(abs(dv-v),t);step.add(abs(dv),t);v=dv;
    if(w.active())finish=max(finish,float(i-end)/hz);
   }
   if(count==1)turnCount=distance;
   require(!m.wheel.active()&&abs(distance-round(distance))<.002f,"incomplete wheel landing");
   abrupt.add(q.ddd.peak,float(count));
  }
  // Repeated direction changes should give one smooth zero crossing each.
  for(int hz:{60,120,144,240}){
   WheelMotion w;int sign=1,crossings=0;float prev=0,maxAcc=0,minimum=1;
   for(int f=0;f<hz*5;f++){
    if(f%max(1,hz/8)==0&&f<hz*4)w.add((f/hz)%2?-1.f:1.f,.11f);
    w.advance(1.f/hz,id);
    if(f>hz/4&&f<hz*4){
     minimum=min(minimum,w.fold());
     if(sign*w.rate.x<-.02f){sign=-sign;++crossings;}
     maxAcc=max(maxAcc,abs(w.rate.x-prev)*hz);
    }
    prev=w.rate.x;
   }
   require(crossings==3&&!w.active()&&minimum>.95f&&maxAcc<145.f,"reverse discontinuity");
  }
  printf("wheel #%d 1 tick %.3f turns, sustained %.2f..%.2f Hz, pauses %d, coast %.3fs, jerk %.2f, step %.2f acc %.3f\n",
    id,turnCount,slow,quick,restarts,finish,abrupt.peak,step.peak,change.peak);
  require(turnCount>.99f&&turnCount<1.01f&&!restarts&&slow>1.3f&&finish<1.f,"roll did not join smoothly");
  require(change.peak<.05f&&abrupt.peak<3.4f,"roll discontinuity");
 }
}
inline void switchingQA(){
 for(int id=0;id<Count;id++){
  Gauge jerk,angular,turn;int where=0;float when=0;
  for(int k=0;k<12;k++){
   Pet m;m.cfg.theme=id;m.reset({210,192});Pulse q;
   constexpr int hz=120;
   for(int i=0;i<548;i++){
    if(i==k*3+37||i==82||i==111||i==121||i==145||i==166||i==167||i==321||i==402||i==419)
     m.event(Event::Wheel,((i<111||i>145)&&i<410)?1.f:-1.f);
    if(i==283||i==301||i==431)m.event(Event::Down);
    if(i==290||i==305||i==444)m.event(Event::Up);
    float t=i/120.f;
    float a=t*(k%4+2.15f)+k;V point=dir(a)*(k<4?38.f:117.f);
    V pos=k>=8?everyday(t+k*.082f):V{228,275}+point;
    m.advance(pos,1.f/hz);q.add(m,t);
   }
   if(q.ddd.peak>jerk.peak){where=k;when=q.ddd.stamp;}
   jerk.add(q.ddd.peak,float(k));angular.add(q.ddAngle.peak,float(k));turn.add(q.heading.peak,float(k));
  }
  printf("mixed #%d jerk %.2f in %d at %.3f, turn %.2f acc %.2f\n",id,jerk.peak,where,when,turn.peak,angular.peak);
  require(jerk.peak<3.4f&&turn.peak<23.f&&angular.peak<7.f,"mixed-input discontinuity");
 }
}
inline void sprintQA(){
 for(int id=0;id<Count;id++){
  float prior=0;printf("run #%d",id);
  for(float s:{140.f,310.f,490.f,870.f,1250.f,1750.f}){
   Pet p;p.cfg.theme=id;p.reset({12,400});
   for(int i=0;i<130;i++)p.advance(p.tip+V{s/120,0},1.f/120);
   printf(" %.0f:%.2f",s,p.beat.x);
   if(s>=490&&s<1750&&id<=Ember)require(p.beat.x>prior+.29f,"running cadence saturated");
   prior=p.beat.x;
  }
  printf("\n");
 }
}
inline void board14(int mode){
 constexpr int n=10,h=112,w=143;
 Paint g;Surface s;s.create(g,n*w,h*6);g.begin();g.clear(White,1);
 for(int id=0;id<Count;id++){
  Pet p;p.cfg.theme=id;p.cfg.size=80;p.cfg.effects=false;
  int col=0;
  p.reset({mode==1?-315.f:0.f,0});
  for(int i=-80;i<245&&col<n;i++){
   V tip{mode==1?min(0.f,i*4.0f):0,0};
   p.advance(tip,1.f/120);
   if(i==0&&(mode==0||mode==2))p.event(Event::Wheel,1);
   if((i==0||i==19)&&mode==3)p.event(Event::Down);
   if((i==7||i==25)&&mode==3)p.event(Event::Up);
   constexpr int pivot[]={0,22,73,91,104,117,130,142,161,194};
   constexpr int wheel[]={0,5,10,15,23,34,46,57,63,78};
   constexpr int turn[]={17,21,25,29,33,37,41,45,49,53};
   int moment=mode==1?pivot[col]:mode==2?turn[col]:mode==3?16+7*col:wheel[col];
   if(i!=moment)continue;
   V at{(col+.5f)*w,(id+.5f)*h};
   if(mode==1)at.y+=24;
   else at=at-p.anchor;
   g.rt->SetTransform(Matrix3x2F::Translation(at.x,at.y));
   auto& t=themes[id];
   R r=rect(w*col-at.x,h*id-at.y,w,h);
   g.clip(r);g.fill(r,col%2?t.paper:blend(t.paper,White,.48f));
   if(mode==1)g.line({-70,0},{70,0},t.ink,.12f,1);
   p.paint(g,false,col);g.unclip();col++;
  }
 }
 check(g.end());snap((L"../checks/board14-"+std::to_wstring(mode)+L".png").c_str(),s);
}
}
