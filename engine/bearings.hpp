#pragma once
#include "qa.hpp"
namespace trail{
// Compare the actual views of moving models to their landing pose, all at the
// same screen scale. No manual pose overrides: drive only the input point.
inline void verticalStudy(){
 Paint g;Surface s;s.create(g,1248,624);g.begin();g.clear(White,1);
 for(int k=0;k<4;k++){
  Pet p;p.cfg.size=105;p.reset({});
  V step{0,(k%2==0?-1.f:1.f)*(k<2?500.f:168.f)/120};
  for(int n=1;n<252;n++){
   p.advance(p.tip+step,1/120.f);
   if(n<180||(n-180)%9)continue;
   int i=(n-180)/9;
   auto center=V{78+i*156.f,78+k*156.f};
   g.rt->SetTransform(Matrix3x2F::Translation(center.x,center.y));
   g.fill(around({},77),0x33333b);g.clip(around({},77));
   g.rt->SetTransform(Matrix3x2F::Translation(center.x-p.anchor.x,center.y-p.anchor.y));p.paint(g,false,k);g.unclip();
  }
 }
 check(g.end());snap(L"../checks/vertical.png",s);
}
inline void bearings(){
 verticalStudy();
 Paint g;Surface s;s.create(g,1440,1140);
 g.begin();g.clear(White,1);
 V compass[]={{1,0},{1,-1},{0,-1},{-1,-1},{-1,0},{-1,1},{0,1},{1,1},{0,0}};
 for(int id=0;id<6;id++)for(int k=0;k<9;k++){
  Pet p;p.cfg.theme=id;p.cfg.size=76;
  V at{0,0},vel=compass[k].unit()*370;
  p.reset(at);
  for(int t=0;t<91;t++){at+=vel/120;p.advance(at,1/120.f);}
  V pos{80.f+160*k,95.f+190*id};
  g.rt->SetTransform(Matrix3x2F::Translation(pos.x,pos.y));
  g.clip(around({0,0},79,94));g.fill(around({0,0},79,94),themes[id].paper);
  auto center=mix(p.anchor,p.tip,.32f);
  g.rt->SetTransform(Matrix3x2F::Translation(pos.x-center.x,pos.y-center.y));
  p.paint(g,false,id);g.unclip();
 }
 check(g.end());snap(L"../checks/bearings.png",s);
 for(int sheet=0;sheet<2;++sheet){
  g.begin();g.clear(White,1);
  for(int j=0;j<6;j++){
   int id=sheet==0?Pika:j;
   Pet p;p.cfg.theme=id;p.cfg.size=75;
   V delta{1,0};
   if(!sheet){V dirs[]={{1,0},{-1,0},{0,-1},{0,1},{1,0},{0,-1}};delta=dirs[j];}
   V at{};p.reset(at);
   for(int t=0;t<95;t++){at+=delta*(443.f/120);p.advance(at,1/120.f);}
   for(int k=0;k<9;k++){
    V pos{80.f+160*k,95.f+190*j};
    int n=k?((sheet||j<4)?8:5):0;
    for(int t=0;t<n;t++){
     if(!sheet&&j>=4)at+=delta*(-443.f/120);
     p.advance(at,1/120.f);
    }
    g.rt->SetTransform(Matrix3x2F::Translation(pos.x,pos.y));
    g.clip(around({0,0},79,94));g.fill(around({0,0},79,94),themes[id].paper);
    V center=at-V{0,.035f*75};
    g.rt->SetTransform(Matrix3x2F::Translation(pos.x-center.x,pos.y-center.y));p.paint(g,false,id);g.unclip();
    if(!sheet)printf("%3d/%3d(%.1f) ",int(p.view.yaw/rad),int(p.path.offset().angle()/rad),p.pace);
   }
   if(!sheet)printf("\n");
  }
  check(g.end());snap(sheet?L"../checks/landing.png":L"../checks/turns.png",s);
 }
}
}
