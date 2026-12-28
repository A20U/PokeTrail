#pragma once
#include "qa.hpp"
#include "daily.hpp"
namespace trail {
// Use the production thread and clock. Only the OS input, cursor writes
// and publication of the transparent window are replaced in sandbox.hpp.
// Read the visible silhouette from our own outgoing DIB, never the desktop.
struct FrameAudit{
 double begin=0,at=0,prior=0;
 std::atomic<bool> finished{false};
 V c{},pin{};
 float factor=1;
 int count=0,above=0,top=0,through=0,empty=0,faults=0;
 V lo{1e5f,1e5f},hi{-1e5f,-1e5f};
 vector<float> steps;
 static constexpr float period=1.08f;
 POINT next(){
  if(begin==0)begin=seconds();
  at=seconds()-begin;
  float turns=max(0.f,float((at-.23)/period));
  V q=c+dir(pi+tau*turns)*(31.f*factor);
  pin={round(q.x),round(q.y)};
  return {LONG(pin.x),LONG(pin.y)};
 }
 void see(POINT where,HDC source,int w,int h){
  if(at<.23+period)return;
  if(at>.23+period*2.35){finished=true;return;}
  if(prior)steps.push_back(float(1000*(at-prior)));
  prior=at;
  BITMAP b{};
  if(!GetObjectW(GetCurrentObject(source,OBJ_BITMAP),sizeof(b),&b)||!b.bmBits||b.bmBitsPixel!=32||
     b.bmWidth!=w||b.bmHeight!=h||b.bmWidthBytes!=4*w){faults++;return;}
  const C* px=static_cast<const C*>(b.bmBits);
  int area=0,tx=0,ty=0;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(px[y*w+x]>>24>160){
   area++;tx+=x;ty+=y;
  }
  if(!area){empty++;return;}
  V centroid=(V{where.x+float(tx)/area,where.y+float(ty)/area}-c)/factor;
  lo.x=min(lo.x,centroid.x);lo.y=min(lo.y,centroid.y);
  hi.x=max(hi.x,centroid.x);hi.y=max(hi.y,centroid.y);
  int x=int(pin.x)-where.x,y=int(pin.y)-where.y;
  if(x>=0&&y>=0&&x<w&&y<h&&px[y*w+x]>>24>160)through++;
  if(pin.y<c.y-29.f*factor){
   top++;
   if((pin.y-c.y)/factor<centroid.y)above++;
  }
  count++;
 }
};
inline FrameAudit* auditFrame=nullptr;
inline void realtime(){
 POINT origin{0,0};auto mon=MonitorFromPoint(origin,MONITOR_DEFAULTTOPRIMARY);
 UINT dpi=96,y=96;GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dpi,&y);
 MONITORINFO info{sizeof(info)};GetMonitorInfoW(mon,&info);
 auto r=info.rcMonitor;
 for(int id=0;id<Count;id++){
  FrameAudit audit;
  audit.c={float((r.left+r.right)/2),float((r.top+r.bottom)/2)};
  audit.factor=dpi/96.f;
  auditFrame=&audit;probe::syntheticMouse=[](){return auditFrame->next();};
  probe::overlayFrame=[](POINT a,HDC h,int w,int y){auditFrame->see(a,h,w,y);};
  Desktop d;Settings s;s.theme=id;
  d.configure(s);d.start(nullptr);d.enable(true);
  double end=seconds()+7;
  while(!audit.finished&&seconds()<end)Sleep(4);
  d.shutdown();
  probe::overlayFrame=nullptr;probe::syntheticMouse=nullptr;auditFrame=nullptr;
  require(audit.finished&&audit.count>=18&&audit.steps.size()>8&&!audit.empty&&!audit.faults,"hidden overlay frame delivery");
  std::sort(audit.steps.begin(),audit.steps.end());
  auto spread=audit.hi-audit.lo;
  printf("desktop %d: %d frames, p50 %.2f / p95 %.2f ms | silhouette X %.1f Y %.1f | pointer above silhouette centre %d/%d, through body %d\n",
   id,audit.count,audit.steps[audit.steps.size()/2],audit.steps[audit.steps.size()*95/100],spread.x,spread.y,audit.above,audit.top,audit.through);
  require(audit.top&&audit.above==audit.top&&audit.through>0,"overlay top/occlusion regression");
  require(spread.x<31&&spread.y<31,"overlay is orbiting");
 }
}
}

namespace trail {
// Run the same production timer, monitor scaling, overlay rendering,
// and DIB upload used in desktop mode against a clocked input source.
struct EverydayAudit{
 double start=0,now=0,previous=0;
 std::atomic<bool> done{false};
 V origin{};float scale=1;
 int frames=0,failed=0;
 vector<float> intervals;
 POINT next(){
  double stamp=seconds();if(!start)start=stamp;
  now=stamp-start;
  V p=origin+everyday(float(now))*scale;
  return {LONG(round(p.x)),LONG(round(p.y))};
 }
 void capture(POINT where,HDC dc,int w,int h){
  if(now>=9.9){done=true;return;}
  if(now<.15)return;
  BITMAP bmp{};
  if(!GetObjectW(GetCurrentObject(dc,OBJ_BITMAP),sizeof(bmp),&bmp)||!bmp.bmBits||bmp.bmWidth!=w||bmp.bmHeight!=h||bmp.bmBitsPixel!=32){failed++;return;}
  const C* image=static_cast<C*>(bmp.bmBits);
  int area=0;
  for(int i=0;i<w*h;i+=5)area+=(image[i]>>24)>125;
  if(area<12)failed++;
  if(previous)intervals.push_back(float(1000*(now-previous)));
  previous=now;frames++;
 }
};
inline EverydayAudit* realTimeSequence=nullptr;
inline void everydayRuntime(){
 POINT p{0,0};auto mon=MonitorFromPoint(p,MONITOR_DEFAULTTOPRIMARY);
 MONITORINFO info{sizeof(info)};GetMonitorInfoW(mon,&info);
 UINT dpi=96,y=96;GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dpi,&y);
 for(int id:{Mew,Pika}){
  EverydayAudit audit;
  auto r=info.rcMonitor;
  audit.scale=dpi/96.f;
  audit.origin=V{(r.left+r.right)*.5f,(r.top+r.bottom)*.5f}-V{285,159}*audit.scale;
  realTimeSequence=&audit;
  probe::syntheticMouse=[](){return realTimeSequence->next();};
  probe::overlayFrame=[](POINT a,HDC h,int w,int y){realTimeSequence->capture(a,h,w,y);};
  Desktop d;Settings s;s.theme=id;
  d.configure(s);d.start(nullptr);d.enable(true);
  double deadline=seconds()+15;
  while(!audit.done&&seconds()<deadline)Sleep(5);
  d.shutdown();
  probe::overlayFrame=nullptr;probe::syntheticMouse=nullptr;realTimeSequence=nullptr;
  require(audit.done&&audit.frames>250&&audit.failed==0,"normal overlay frame continuity");
  auto& a=audit.intervals;std::sort(a.begin(),a.end());
  double hz=monitorHz(mon),budget=1000/hz;
  int late=int(a.end()-std::upper_bound(a.begin(),a.end(),budget*1.5));
  printf("Daily #%d, %.0fHz %.2fx | %d frames, fps %.1f | p50/p95/p99 %.2f/%.2f/%.2fms max %.2fms over 1.5x budget %d | malformed %d\n",
    id,hz,audit.scale,audit.frames,1000*a.size()/std::accumulate(a.begin(),a.end(),0.0),
    a[a.size()/2],a[95*a.size()/100],a[99*a.size()/100],a.back(),late,audit.failed);
 }
}
}
