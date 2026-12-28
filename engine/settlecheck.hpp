#pragma once
#include "flow.hpp"
namespace trail {
inline V surfaceCenter(const Pet& p,int a,int b=-1){
 auto& rig=model(p.id);Mat bones[maxBones];auto& v=p.view;
 rig.skin(p.rig.pose,bones,v.headYaw,v.tailYaw,v.tailLift,v.detail);
 int n=0;
 Vec center{};
 for(auto& vert:rig.vertices){
  if(vert.bone[0]!=a&&vert.bone[0]!=b)continue;
  Vec value{};
  for(int k=0;k<4&&vert.w[k];k++)value+=bones[vert.bone[k]].point(vert.pos)*vert.w[k];
  center+=value;++n;
 }
 require(n>0,"support sample is empty");
 return projected(center*(1.f/n),p);
}
inline V supportCenter(const Pet& p,bool front){
 int tags[][2]={{39,47},{17,29},{20,52},{17,39},{22,29},{3,24}};
 int other[][2]={{43,51},{23,33},{25,57},{28,43},{25,33},{3,24}};
 int a=tags[p.id][front?0:1],b=other[p.id][front?0:1];
 return surfaceCenter(p,a,b);
}
inline void kicksQA(){
 // Measure the travel of each skinned foot relative to the hips. Subtract
 // idle motion, including the breathing loop which continues while kicking.
 for(int hz:{60,120,240})for(float gap:{0.f,.106f,.204f,.335f,.412f}){
  Pet p,base;p.cfg.theme=base.cfg.theme=Mew;p.reset({430,320});base.reset(p.tip);
  float dt=1.f/hz;int wait=int(hz*gap+.5f),up=max(1,int(hz*.063f));
  float reach[2]={},single=0,body=0;int peaks[2]={},when[2]={};bool raised[2]={};
  for(int frame=-hz;frame<hz;frame++){
   if(frame==0||(gap>0&&frame==wait))p.event(Event::Down);
   if(frame==up||(gap>0&&frame==wait+up))p.event(Event::Up);
   p.advance(p.tip,dt);base.advance(p.tip,dt);
   if(frame<0)continue;
   V a=surfaceCenter(p,2,26),b=surfaceCenter(base,2,26);
   body=max(body,(a-b).len()/p.drawSize());
   for(int j=0;j<2;j++){
    int foot=j?29:33;
    V x=surfaceCenter(p,foot)-a,y=surfaceCenter(base,foot)-b;
    float d=(x-y).len()/p.drawSize();
    if(frame<wait&&j==1)single=max(single,d);
    if(d>reach[j]){reach[j]=d;when[j]=frame;}
    if(!raised[j]&&d>.147f){raised[j]=true;peaks[j]++;}
    else if(raised[j]&&d<.091f)raised[j]=false;
   }
  }
  printf("Mew %dHz %.0fms: %d/%d kicks, extent %.2f/%.2f, at %.3f/%.3f single %.3f body %.3f\n",hz,gap*1000,
   peaks[0],peaks[1],reach[0],reach[1],dt*when[0],dt*when[1],single,body);
  require(peaks[0]==1&&peaks[1]==int(gap>0)&&when[0]*dt<.21f&&(gap==0||when[1]*dt-when[0]*dt>.19f)&&body<.215f,"kick count or oversized double click");
 }
}
inline void settlingQA(){
 for(int id=0;id<Count;id++){
  Gauge drift,rotation,hold,ratio,front,rear,start,finish,whole;
  for(int hz:{60,120,240})for(int size:{32,62,112}){
   float dt=1.f/hz;V pt{500,340};
   Pet p;p.cfg.theme=id;p.cfg.size=size;p.reset(pt);
   for(int j=1;j<=hz;j++)p.advance(pt+V{size*8.5f*j*dt,0},dt);
   V initial{};float first=4,last=0,yaw=0,frontLo=1e5f,frontHi=-1e5f,backLo=1e5f,backHi=-1e5f;
   float aMin=1e5f,aMax=-1e5f,bMin=1e5f,bMax=-1e5f;
   V prev=p.path.feet;
   for(int j=0;j<2*hz;j++){
    p.advance(p.tip,dt);float t=float(j+1)/hz;
    if(t<=.344f){initial=p.path.feet;yaw=p.path.yaw.a;}
    if(t>.35f&&t<=.651f){
     drift.add((initial-p.path.feet).len()/size,t);
     rotation.add(abs(wrap(p.path.yaw.a-yaw))/rad,t);
     require(p.path.feet.x<p.tip.x-.25f*size,"moved to the right before pausing");
    }
    if(t>.46f&&(p.path.feet-prev).len()/(dt*size)>.14f){first=min(first,t);last=t;}
    if(t>.70f&&t<1.57f){
     float a=supportCenter(p,true).x,b=supportCenter(p,false).x;
     aMin=min(aMin,a);aMax=max(aMax,a);bMin=min(bMin,b);bMax=max(bMax,b);
     if(t>.754f&&t<1.24f){
      frontLo=min(frontLo,a);frontHi=max(frontHi,a);backLo=min(backLo,b);backHi=max(backHi,b);
     }
    }
    prev=p.path.feet;
   }
   whole.add((aMax-aMin)/(bMax-bMin),0);
   start.add(first,0);finish.add(last,0);
   front.add((frontHi-frontLo)/size,0);rear.add((backHi-backLo)/size,0);
   ratio.add((frontHi-frontLo)/(backHi-backLo),0);
   require(first>.67f&&first<.89f&&last<1.78f&&p.path.feet.x>p.tip.x+.45f*size,"stop, delay and step timing");
  }
  printf("pivot #%d pause drift %.3f, yaw %.2f first %.3fs finish %.3fs / fore %.3f back %.3f ratio %.2f, overall %.2f\n",
    id,drift.peak,rotation.peak,start.peak,finish.peak,front.peak,rear.peak,ratio.peak,whole.peak);
  if(id<=Ember)require(ratio.peak<.75f&&whole.peak<1.f,"rear feet should lead the pivot");
  require(drift.peak<.025f&&rotation.peak<3.f,"creeping during stop");
 }
}
}
