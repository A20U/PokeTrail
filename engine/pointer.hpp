#pragma once
#include "draw.hpp"
namespace trail {
inline HCURSOR duplicateCursor(HCURSOR c){
 return static_cast<HCURSOR>(CopyImage(c,IMAGE_CURSOR,0,0,0));
}
struct Stencil {
 Paint g;Surface canvas;
 int n=clamp(GetSystemMetrics(SM_CXCURSOR),32,128);
 static constexpr int samples=4;
 Stencil(){canvas.create(g,n*samples,n*samples);}
 HCURSOR make(bool link,const Theme& theme,int code=0){
 int h=n/2;float unit=n/32.f;
 g.begin(unit*samples);g.clear();
 V center{(h+.5f)/unit,(h+.5f)/unit};
 if(link)contact(g,center,4.55f,theme.accent,1,true);
 else pointerShape(g,center,theme.accent,Letter::type(code),Letter::amount(code));
 check(g.end());
 BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=n;bi.bmiHeader.biHeight=-n;
 bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 uint32_t* bits=nullptr;
 HBITMAP b=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
 if(!b||!bits)return nullptr;
 vector<BYTE> mono(((n+15)/16)*2*n,0);
 HBITMAP mask=CreateBitmap(n,n,1,1,mono.data());
 if(!mask){DeleteObject(b);return nullptr;}
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
  int b=0,g=0,r=0,a=0;
  for(int y=j*samples;y<(j+1)*samples;y++)for(int x=i*samples;x<(i+1)*samples;x++){
   auto src=canvas.bits+4*(y*canvas.w+x);
   b+=src[0];g+=src[1];r+=src[2];a+=src[3];
  }
  constexpr int d=samples*samples;
  bits[i+j*n]=(uint32_t((a+d/2)/d)<<24)|(((r+d/2)/d)<<16)|(((g+d/2)/d)<<8)|((b+d/2)/d);
 }
 ICONINFO info={FALSE,(DWORD)h,(DWORD)h,mask,b};
 auto cursor=CreateIconIndirect(&info);
 DeleteObject(b);DeleteObject(mask);return cursor;
}
};
// Cache each contour as a native, centre-hotspot cursor. Neither window
// nor desktop needs to draw shapes on the input thread during a transition.
struct InkFrames {
 HCURSOR dot[Letter::cacheCount]{},link=nullptr;
 bool complete=false;
 InkFrames()=default;
 InkFrames(const InkFrames&)=delete;
 bool prepare(const Theme& theme){
  if(complete)return true;
  Stencil stencil;
  if(!link)link=stencil.make(true,theme);
  if(!link)return false;
  for(int j=0;j<Letter::cacheCount;j++){
   if(!dot[j])dot[j]=stencil.make(false,theme,j);
   if(!dot[j])return false;
  }
  return complete=true;
 }
 HCURSOR at(bool hover,int frame=0)const{
  return hover?link:dot[clamp(frame,0,Letter::cacheCount-1)];
 }
 ~InkFrames(){
  auto dispose=[](HCURSOR h){
   if(!h)return;
   if(GetCursor()==h)SetCursor(LoadCursorW(nullptr,IDC_ARROW));
   DestroyCursor(h);
  };
  dispose(link);for(auto h:dot)dispose(h);
 }
};
struct WindowDots {
 InkFrames shapes[Count];
 void prepare()noexcept{
  try{for(int i=0;i<Count;i++)shapes[i].prepare(themes[i]);}catch(...){}
 }
 HCURSOR get(int theme,bool link,int frame=0)const{
  return shapes[clamp(theme,0,Count-1)].at(link,frame);
 }
};
inline LPCWSTR resizeResource(int i){
 static const LPCWSTR ids[edgeKinds]={IDC_SIZEWE,IDC_SIZENS,IDC_SIZENWSE,IDC_SIZENESW,IDC_SIZEALL};
 return ids[i];
}
inline DWORD resizeRole(int i){
 static constexpr DWORD ids[edgeKinds]={OCR_SIZEWE,OCR_SIZENS,OCR_SIZENWSE,OCR_SIZENESW,OCR_SIZEALL};
 return ids[i];
}
inline Pin systemEdge(HCURSOR h){
 if(h)for(int i=0;i<edgeKinds;i++)if(h==LoadCursorW(nullptr,resizeResource(i)))return edgePin(i);
 return Pin::Dot;
}
struct CursorPair{
 HCURSOR arrow=nullptr,link=nullptr,beam=nullptr,edges[edgeKinds]{};
 CursorPair(){load();}
 CursorPair(const CursorPair&)=delete;
 void load(){
  release();
  arrow=duplicateCursor(LoadCursorW(nullptr,IDC_ARROW));
  link=duplicateCursor(LoadCursorW(nullptr,IDC_HAND));
  beam=duplicateCursor(LoadCursorW(nullptr,IDC_IBEAM));
  for(int i=0;i<edgeKinds;i++)edges[i]=duplicateCursor(LoadCursorW(nullptr,resizeResource(i)));
 }
 void release(){
  auto freeShape=[](HCURSOR& h){if(h)DestroyCursor(h);h=nullptr;};
  freeShape(arrow);freeShape(link);freeShape(beam);for(auto& h:edges)freeShape(h);
 }
 bool ok()const{
  for(auto h:edges)if(!h)return false;
  return arrow&&link&&beam;
 }
 void restore(){
  bool good=true;
  auto restoreRole=[&](HCURSOR h,DWORD role){
   auto copy=duplicateCursor(h);
   if(!copy||!SetSystemCursor(copy,role))good=false;
  };
  restoreRole(arrow,OCR_NORMAL);restoreRole(link,OCR_HAND);restoreRole(beam,OCR_IBEAM);
  for(int i=0;i<edgeKinds;i++)restoreRole(edges[i],resizeRole(i));
  if(!good)SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0);
 }
 ~CursorPair(){release();}
};
struct Handle {
 HANDLE h=nullptr;
 Handle()=default;
 Handle(HANDLE hi):h(hi){}
 Handle(const Handle&)=delete;
 Handle& operator=(const Handle&)=delete;
 ~Handle(){reset();}
 void reset(HANDLE hi=nullptr){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);h=hi;}
 operator HANDLE()const{return h;}
};
inline wstring module(){
 wstring path(32768,0);DWORD n=GetModuleFileNameW(nullptr,path.data(),(DWORD)path.size());path.resize(n);return path;
}
inline wstring guardName(DWORD id,DWORD salt){
 return L"Local\\PokeTrail.Cursor."+std::to_wstring(id)+L"."+std::to_wstring(salt);
}
// This small, windowless instance holds a copy of all eight prior shapes while
// the normal pointer is leased. It exits on release or restores after a crash.
inline int watchCursor(DWORD id,DWORD token){
 Handle parent(OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id));if(!parent.h)return 5;
 wstring original(32768,0);DWORD len=DWORD(original.size());
 if(!QueryFullProcessImageNameW(parent,0,original.data(),&len))return 6;
 original.resize(len);if(_wcsicmp(original.c_str(),module().c_str()))return 7;
 auto base=guardName(id,token);
 Handle done(OpenEventW(SYNCHRONIZE,FALSE,(base+L".Done").c_str()));
 Handle ready(OpenEventW(EVENT_MODIFY_STATE,FALSE,(base+L".Ready").c_str()));
 if(!done.h||!ready.h)return 4;
 CursorPair backup;if(!backup.ok())return 3;
 if(!SetEvent(ready))return 2;
 HANDLE h[]={done,parent};
 DWORD code=WaitForMultipleObjects(2,h,FALSE,INFINITE);
 if(code==WAIT_OBJECT_0+1)backup.restore();
 return 0;
}
class PointerLease {
 CursorPair saved;
 InkFrames library[Count];int contour=-1,themeID=0,resizeFrame[edgeKinds]{};
 Handle done,helper;
 bool owns=false;
 bool startBackup(){
  DWORD id=GetCurrentProcessId(),salt=GetTickCount()^GetCurrentThreadId();
  auto base=guardName(id,salt);
  done.reset(CreateEventW(nullptr,TRUE,FALSE,(base+L".Done").c_str()));
  if(!done.h||GetLastError()==ERROR_ALREADY_EXISTS)return false;
  Handle ready(CreateEventW(nullptr,TRUE,FALSE,(base+L".Ready").c_str()));
  if(!ready.h||GetLastError()==ERROR_ALREADY_EXISTS)return false;
  auto exe=module();
  auto args=L"\""+exe+L"\" --restore-on-exit "+std::to_wstring(id)+L" "+std::to_wstring(salt);
  STARTUPINFOW startup={sizeof(startup)};PROCESS_INFORMATION proc={};
  if(!CreateProcessW(exe.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&proc))return false;
  helper.reset(proc.hProcess);CloseHandle(proc.hThread);
  HANDLE h[]={ready,helper};return WaitForMultipleObjects(2,h,FALSE,3500)==WAIT_OBJECT_0;
 }
public:
 bool acquire(const Theme& theme){
  if(!owns){
   saved.load();
   if(!saved.ok()||!startBackup()){release();return false;}
  }
  int idx=0;while(idx<Count-1&&themes[idx].dex!=theme.dex)++idx;
  try{
   if(!library[idx].prepare(theme)){release();return false;}
  }catch(...){release();return false;}
  themeID=idx;contour=-1;owns=true;
  for(auto& f:resizeFrame)f=-1;
  auto hover=duplicateCursor(library[idx].link);
  if(!hover||!SetSystemCursor(hover,OCR_HAND)||!shape(0)){release();return false;}
  return true;
 }
 bool shape(int frame,Pin hovered=Pin::Dot){
  if(!owns)return true;
  auto swap=[&](int f,DWORD role){
   auto cursor=duplicateCursor(library[themeID].at(false,f));
   return cursor&&SetSystemCursor(cursor,role);
  };
  // Keep a departing contour on the normal arrow. Change only the
  // resize role actually under the mouse and clear the previous one.
  if(contour!=frame){
   if(!swap(frame,OCR_NORMAL)||!swap(frame,OCR_IBEAM)){release();return false;}
   contour=frame;
  }
  for(int i=0;i<edgeKinds;i++){
   int target=edgePin(i)==hovered?frame:0;
   if(resizeFrame[i]==target)continue;
   if(!swap(target,resizeRole(i))){release();return false;}
   resizeFrame[i]=target;
  }
  return true;
 }
 bool safe()const{return !owns||(helper.h&&WaitForSingleObject(helper,0)==WAIT_TIMEOUT);}
 void release(){
  if(owns){saved.restore();owns=false;}
  if(done.h)SetEvent(done);done.reset();
  if(helper.h)WaitForSingleObject(helper,350);helper.reset();
 }
 bool inUse()const{return owns;}
 ~PointerLease(){release();}
};
inline Handle preciseTimer(){
 HANDLE h=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);
 if(!h)h=CreateWaitableTimerExW(nullptr,nullptr,0,TIMER_ALL_ACCESS);
 return Handle(h);
}
inline void armTimer(HANDLE h,double dt){
 LARGE_INTEGER due;due.QuadPart=-max((long long)1,(long long)(dt*1.e7));SetWaitableTimer(h,&due,0,nullptr,nullptr,FALSE);
}
}
