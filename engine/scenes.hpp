#pragma once
#include "scroll.hpp"
namespace trail {
inline void inspectPose(){
 for(int id:{Pika,Ember,Mew}){
  auto& m=model(id);PoseEditor e(m);
  int t=id==Pika?55:id==Ember?53:41;
  Vec pt=id==Pika?Vec{.244f,.271f,.304f}:id==Ember?Vec{0,.45f,.427f}:Vec{-.209f,.219f,.062f};
  auto src=e.w[t];
  e.q=forms(id).ball;e.solve();
  printf("shape #%d ",id);
  for(int i=2;i<=t;i++){
   if(i>6&&m.bones[i].tag!=13&&m.bones[i].tag!=7&&i<t-(id==Pika?2:id==Ember?8:6))continue;
   if(i>=14&&i<26&&id==Ember&&i!=17)continue;
   Vec p=e.pivot(i);
   printf("%d=%.0f,%.0f,%.0f  ",i,p.x*1000,p.y*1000,p.z*1000);
  }
  Vec n=(pt-src.point({})).unit();
  auto k=[&](Vec p){return src.normal(p).unit().dot(n);};
  n=e.w[t].normal({k({1,0,0}),k({0,1,0}),k({0,0,1})}).unit()*(pt-src.point({})).len()+e.pivot(t);
  printf("end=%.0f,%.0f,%.0f\n",n.x*1000,n.y*1000,n.z*1000);
 }
}
inline void poses14(int mode){
 if(!mode)inspectPose();
 Paint g;Surface s;
 const int w=157,h=141,n=8;
 s.create(g,n*w,Count*h);g.begin();g.clear(White,1);
 Body b;
 for(int i=0;i<Count;i++)for(int j=0;j<n;j++){
  auto& m=model(i);Pose q;View v;
  const auto& t=themes[i];
  V center{w*(j+.5f),h*(i+.5f)};g.fill(around(center,w/2.f,h/2.f),j%2?t.paper:blend(t.paper,White,.44f));
  m.sample(q,0,i==Karp?j/8.f:0);
  v.rim=2;v.yaw=-1.24f;v.pitch=.16f;
  if(i==Karp){fishView(v);v.yaw=-(.73f+.11f*j);}
  float f=sat((j-1)/3.f),a=0;
  if(mode==1){v.yaw=-(j/7.f)*pi;f=1;}
  else if(mode==2){f=1;a=j/8.f*tau;}
  else if(mode==3&&i==Mew){f=0;if(j%3)q=forms(i).kick[(j%3)-1];}
  else {if(j>4)a=(j-4)/4.f*tau;v.yaw=mix(-.71f,-1.34f,f);}
  rollPose(i,q,v,f,a,-1);
  b.render(i,q,v,116);b.draw(g,center,j);
 }
 check(g.end());snap((L"../checks/compact14-"+std::to_wstring(mode)+L".png").c_str(),s);
}
}
