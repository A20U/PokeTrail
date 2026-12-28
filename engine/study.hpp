#pragma once
#include "render.hpp"
#include "check.hpp"
namespace trail {
void sheet(int i, const wchar_t* file,bool extras=false){
 auto& rig=model(i);
 vector<int> codes=extras?vector<int>{0,1,10,11,150,151,152,153,155,270,271,280,281,282,291,520,521,8000,8100}:vector<int>{0,30,100,320,340,400,410,450,460,461,462,500,511,550,560,563};
 if(i==Karp)for(int k:{10000,10030,10100,10281,10400,10410,10450,10550,10560})codes.push_back(k);
 int h=0;for(int k:codes)if(rig.has(k))h++;
 Paint g;Surface s;s.create(g,928,h*84);g.begin();g.clear(0xf9fafb,1);
 int y=42;Body body;
 for(int k:codes)if(rig.has(k)){
  if(y%168==42)g.fill(rect(0,float(y-42),928,84),0xdedfe5);
  g.text(std::to_wstring(k),{8,float(y)},14,0x223344,1,Paint::Number);
  for(int j=0;j<9;++j){
   float phase=(j+.5f)/9;
   Pose pose;rig.sample(pose,k,phase);
   View v;v.yaw=((i==Karp&&k<10000)?(j%2?55:-55):-40)*rad;v.vines=true;v.rim=1.5f;
   body.render(i,pose,v,63);
   body.draw(g,{105.f+96*j,float(y)+3},0);
  }
  y+=84;
 }
 check(g.end());snap(file,s);
}
void gallery(){
 for(int i=0;i<6;++i){
  sheet(i,(L"../checks/poses"+std::to_wstring(i)+L".png").c_str());
  sheet(i,(L"../checks/misc"+std::to_wstring(i)+L".png").c_str(),true);
 }
}
}
