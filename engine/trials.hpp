#pragma once
#include "desktop.hpp"
#include "check.hpp"
#include <io.h>
#include <fcntl.h>
namespace trail {
inline V demoPoint(float t){
 V p{111,136};
 auto to=[&](float a,float b,V target,float bow=0.f){
  if(t<a)return;
  float s=smooth(a,b,t);p=mix(p,target,s);p.y+=sin(s*pi)*bow;
 };
 to(.15f,.95f,{315,136},-8);
 to(1.64f,2.19f,{96,151},7);
 to(2.76f,3.73f,{306,123},-6);
 to(4.6f,5.12f,{111,136},-8);
 return p;
}
inline void play(Pet& m,int i){
 constexpr float rate=120.f;
 V p=demoPoint(i/rate);
 if(!i){m.screen=rect(0,0,408,225);m.reset(p);return;}
 m.advance(p,1/rate);
 switch(i){
  case 128:case 284:case 303:case 347: m.event(Event::Down);break;
  case 136:case 293:case 311:case 453:m.event(Event::Up);break;
  case 477:m.event(Event::Wheel,-1);break;
 }
}
inline bool occupied(Pet& p,V target){
 auto& b=p.body;R box=b.at(p.placed);
 if(!contains(box,target))return false;
 int x=int((target.x-box.left)*b.W/width(box)),y=int((target.y-box.top)*b.H/height(box));
 return x>=0&&x<b.W&&y>=0&&y<b.H&&(b.pixels[y*b.W+x]>>24)>100;
}
inline void trial(bool stills=true){
 if(!stills)_setmode(_fileno(stdout),_O_BINARY);
 std::array<Pet,6> team;
 for(int i=0;i<Count;++i)team[i].cfg.theme=i;
 Paint g;Surface s;s.create(g,1224,450);
 int overlaps[Count]={},n=0,badColor=0;
 float minGap[6]={1e3f,1e3f,1e3f,1e3f,1e3f,1e3f};
 double start=seconds();
 for(int t=0;t<=660;t++){
  for(auto& p:team)play(p,t);
  if(t%2==1)continue;
  ++n;
  g.begin();g.clear(0xffffff,1);
  for(int id=0;id<Count;id++){
   auto& p=team[id];auto& th=themes[id];
   g.rt->SetTransform(Matrix3x2F::Translation(float(408*(id%3)),float(225*(id/3))));
   g.clip(rect(0,0,408,225));
   g.fill(rect(0,0,408,225),th.paper);
   p.paint(g,false,id);g.unclip();
   float dist=(p.anchor-p.tip).len();
   minGap[id]=min(minGap[id],dist);
   if(occupied(p,p.tip))overlaps[id]++;
  }
  check(g.end());
  for(int id=0;id<Count;id++){
   V q=team[id].tip;
   int px=int(408*(id%3)+q.x),py=int(225*(id/3)+q.y);
   if(px<0||py<0||px>=s.w||py>=s.h||(reinterpret_cast<const C*>(s.bits)[py*s.w+px]&0xffffff)!=themes[id].accent)badColor++;
  }
  if(stills){
   for(int frame:{0,38,72,120,140,232,268,290,342,380,410,480,508,560,632,658}){
    if(frame==t){snap((L"../checks/trial"+std::to_wstring(frame)+L".png").c_str(),s);break;}
   }
  }else if(fwrite(s.bits,1,s.w*s.h*4,stdout)!=s.w*s.h*4)throw std::runtime_error("Broken pipe");
 }
 fprintf(stderr,"Frames %d (%.2fms for six)\n",n,(seconds()-start)*1000/n);
 for(int i=0;i<Count;++i)fprintf(stderr,"#%d min distance %.2f, body behind marker %d\n",i,minGap[i],overlaps[i]);
 if(badColor)throw std::runtime_error("marker hidden during interaction");
}

inline void gestures(){
 Paint g;Surface s;s.create(g,1200,872);
 g.begin();g.clear(White,1);
 for(int i=0;i<Count;++i){
  Pet p;p.cfg.theme=i;p.cfg.size=79;
  for(int j=0;j<7;j++){
   p.reset({60,98});
   switch(j){
    case 0:break;
    case 1:p.event(Event::Down);break;
    case 2:case 3:p.event(Event::Down);p.event(Event::Up);p.event(Event::Down);p.event(Event::Up);break;
    case 4:p.event(Event::Wheel,1);break;
    case 5:p.event(Event::Right);break;
    case 6:p.idle=14;p.nap=2;break;
   }
   int times[]={1,13,16,31,36,32,1};
   for(int a=0;a<times[j];++a)p.advance(p.tip,.00833333f);
   g.rt->SetTransform(Matrix3x2F::Translation(float(200*i),float(124*j)));
   g.fill(rect(0,0,200,124),j%2?themes[i].paper:0x24252a);
   p.paint(g,false);
  }
 }
 check(g.end());snap(L"../checks/interact.png",s);
}
}
