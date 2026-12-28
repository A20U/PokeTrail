#pragma once
#include "flow.hpp"
namespace trail {
inline void inkBoard(){
 Paint g;Surface s;s.create(g,1000,432);g.begin(4.f);g.clear(0xf9f8f4,1);
 for(int j=0;j<3;j++){
  C bg=j?j==1?0x25232c:0xffedc9:White;
  float y=18.f+j*36.f;
  g.fill(rect(0,y-18,250,36),bg);
  for(int i=0;i<=9;i++){
   V p{12.5f+25*i,y};
   g.line({p.x-11,y},{p.x+11,y},j==1?White:Black,.09f,.26f);
   inkShape(g,p,themes[j==2?0:j==1?4:1].accent,i/9.f);
  }
 }
 check(g.end());snap(L"../checks/type14.png",s);
 Surface preview;preview.create(g,int(W),int(H));
 for(int id:{0,4,5}){
  Studio u;u.cfg.theme=id;u.cfg.night=id!=0;
  u.point({536,288});
  for(int i=0;i<92;i++)u.tick(.00833333f);
  require(u.onText()&&u.pet.letter.frame()==Letter::frames,"preview text region");
  g.begin();u.render(g);check(g.end());
  snap((L"../checks/textUI"+std::to_wstring(id)+L".png").c_str(),preview);
 }
}
inline void inkQA(){
 DWORD start=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
 {
  WindowDots dots;double time=seconds();dots.prepare();
  float duration=float((seconds()-time)*1000.);
  for(int i=0;i<Count;++i){
   for(int f=0;f<=Letter::frames;f++){
    auto c=probe::getCenter(dots.get(i,false,f),true);
    if(c!=themes[i].accent)printf("center %d f=%d expected %x got %x\n",i,f,themes[i].accent,c);
    require(c==themes[i].accent,"native beam changed colour");
   }
  }
  printf("%d native shapes, hotspot and centre colour verified, %.1f ms once\n",Count*(Letter::frames+1),duration);
 }
 DWORD end=GetGuiResources(GetCurrentProcess(),GR_USEROBJECTS);
 printf("user objects %lu -> %lu\n",start,end);
 require(end<=start+2,"leaked private cursor");
}
}
