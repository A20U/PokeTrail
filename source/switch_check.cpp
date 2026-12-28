// Tests only an inert, hidden copy of this fixture on a private,
// non-input desktop. The user's app, cursor and settings are not accessed.
#include "../engine/upgrade.hpp"
using namespace trail;
static LRESULT CALLBACK fixture(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_CLOSE){PostQuitMessage(0);return 0;}
 if(msg==WM_TIMER){PostQuitMessage(10);return 0;}
 return DefWindowProcW(h,msg,wp,lp);
}
struct Child{DWORD pid;HWND found=nullptr;};
static BOOL CALLBACK checkId(HWND w,LPARAM data){
 auto& child=*reinterpret_cast<Child*>(data);
 DWORD pid=0;GetWindowThreadProcessId(w,&pid);
 wchar_t type[96]{};
 if(pid==child.pid&&GetClassNameW(w,type,96)&&earlier(type)){
  child.found=w;return FALSE;
 }
 return TRUE;
}
int wmain(int argc,wchar_t** args){
 if(argc==3&&!wcscmp(args[1],L"--fixture")){
  const wchar_t* types[]={L"PokeTrail.Desktop.1",L"PokeTrail.Desktop.1.1",
   L"PokeTrail.Desktop.1.2",L"PokeTrail.Desktop.1.3",L"PokeTrail.Desktop.1.4",L"PokeTrail.Desktop.1.5",L"PokeTrail.Desktop.1.6",L"PokeTrail.Desktop.1.7",L"PokeTrail.Desktop.1.8",L"PokeTrail.Desktop.1.9"};
  int version=_wtoi(args[2])-10;
  if(version<0||version>=int(std::size(types)))return 6;
  auto app=types[version];
  WNDCLASSW wc{};wc.lpfnWndProc=fixture;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=app;
  if(!RegisterClassW(&wc))return 4;
  HWND h=CreateWindowExW(WS_EX_NOACTIVATE,app,L"Fixture",WS_POPUP,0,0,12,12,nullptr,nullptr,wc.hInstance,nullptr);
  if(!h||!SetTimer(h,1,9000,nullptr))return 5;
  MSG m{};while(GetMessageW(&m,nullptr,0,0)>0)DispatchMessageW(&m);
  return int(m.wParam);
 }
 wstring name=L"PT-Upgrade-Check-"+std::to_wstring(GetCurrentProcessId());
 HDESK desk=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
 if(!desk)return 1;
 bool ok=true;
 for(int version:{0,1,2,3,4,5,6,7,8,9})for(bool same:{false,true}){
  wstring path=module();
  wstring file=version?L"PokeTrail-1."+std::to_wstring(version)+L".exe":L"PokeTrail.exe";
  path=path.substr(0,path.find_last_of(L"\\/")+1)+(same?file:L"Other.exe");
  wstring cmd=L"\""+path+L"\" --fixture "+std::to_wstring(10+version);
  STARTUPINFOW si{sizeof(si)};si.lpDesktop=name.data();PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return 2;
  Handle process(pi.hProcess),thread(pi.hThread);
  Child c{pi.dwProcessId};
  for(int i=0;i<90&&!c.found;i++){
   EnumDesktopWindows(desk,checkId,LPARAM(&c));
   if(!c.found&&WaitForSingleObject(process.h,45)!=WAIT_TIMEOUT)break;
  }
  if(!c.found)return 3;
  auto result=leaveEarlierVersion(c.found);
  if(!same){
   bool stillOpen=WaitForSingleObject(process.h,50)==WAIT_TIMEOUT;
   ok=ok&&result==OldExit::Other&&stillOpen;
   if(stillOpen)PostMessageW(c.found,WM_CLOSE,0,0);
  }else ok=ok&&result==OldExit::Done;
  WaitForSingleObject(process.h,3300);DWORD rc=0;GetExitCodeProcess(process.h,&rc);
  ok=ok&&rc==0;
  printf("isolated compatibility test for 1.%d: %s, exit %lu, status %s\n",version,same?"expected sibling":"different executable",rc,ok?"PASS":"FAIL");
 }
 CloseDesktop(desk);
 return ok?0:7;
}
