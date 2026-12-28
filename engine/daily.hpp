#pragma once
#include "qa.hpp"
#include <fcntl.h>
#include <io.h>
namespace trail {
// A mix of ordinary pointer movements including hesitations and corrections.
// All units are logical desktop pixels. These are inputs, not animation keys.
inline V everyday(float t){
 V p{111,166};
 auto go=[&](float start,float end,V to,float bend=0.f){
  if(t<=start)return;
  float u=smooth(start,end,t);
  p=mix(p,to,u);p.y+=sin(u*pi)*bend;
 };
 go(.16f,.54f,{164,161},-4);
 go(.62f,1.25f,{449,156},-25);
 go(1.42f,1.72f,{373,181},0);
 go(1.71f,2.05f,{191,130},19);
 go(2.05f,2.64f,{98,187},-24);
 go(3.24f,3.4f,{103,184});
 go(3.47f,3.65f,{115,186});
 go(3.71f,3.98f,{107,188});
 if(t>4.10f){
  float u=smooth(4.10f,5.29f,t);
  p.x+=334.f*u;
  p.y-=80.f*sin(u*pi*1.16f);
 }
 go(5.36f,5.74f,{444,104},4);
 go(5.76f,6.08f,{386,210},-12);
 go(6.12f,6.52f,{467,151});
 go(6.99f,7.36f,{102,166},-2);
 go(7.355f,7.935f,{450,174},-15);
 go(7.99f,8.12f,{441,178});
 go(8.19f,8.33f,{454,174});
 go(8.64f,9.27f,{111,166},24);
 return p;
}
// Both columns are recorded by their own executables. Only the mouse
// samples, timestamps and card layout are shared between builds.
inline void dailyFilm(bool baseline,bool samples){
 Paint g;Surface s;s.create(g,570,530);
 Pet pets[2];
 for(int row=0;row<2;row++){
  Pet& m=pets[row];m.cfg.size=72;m.cfg.theme=row?Pika:Mew;
  m.screen=rect(8,33.f+row*265,554,225);
  m.reset(everyday(0)+V{0,265.f*row});
 }
 if(!samples)_setmode(_fileno(stdout),_O_BINARY);
 for(int f=0;f<1200;f++){
  V q=everyday(f/120.f);q={round(q.x),round(q.y)};
  for(int row=0;row<2;row++)pets[row].advance(q+V{0,265.f*row},1.f/120);
  if(f%2)continue;
  if(samples&&f%24)continue;
  g.begin();g.clear(0xffffff,1);
  for(int row=0;row<2;row++){
   Pet& m=pets[row];auto& theme=themes[m.id];float y=row*265.f;
   g.fill(rect(5,5+y,560,255),row?0xfff4ce:0xffebf3,1,20);
   g.text(wstring(theme.cn)+L"   /   "+(baseline?L"1.2":L"1.3"),{26,32+y},17,theme.ink,1,Paint::Title);
   g.clip(rect(7,7+y,556,251));m.paint(g,false,row);g.unclip();
  }
  check(g.end());
  if(samples)snap((L"../checks/day"+std::to_wstring(f)+L".png").c_str(),s);
  else if(fwrite(s.bits,1,s.w*s.h*4,stdout)!=s.w*s.h*4)throw std::runtime_error("frame transfer");
 }
}
}
