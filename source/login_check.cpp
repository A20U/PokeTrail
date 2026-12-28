#include "../engine/login.hpp"
#include "../engine/studio.hpp"
#include <filesystem>
using namespace trail;
namespace fs=std::filesystem;
#define MUST(test) if(!(test)) { printf("FAIL %d %s\n",__LINE__,#test); return __LINE__; }
int wmain(){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 auto root=fs::absolute(fs::path(L"../checks")/(L"Login QA 空格 "+std::to_wstring(GetCurrentProcessId())));
 MUST(fs::create_directory(root))
 auto other=root/L"测试 2.0.exe";
 fs::copy_file(module(),other);
 LoginLink l(root.wstring(),module()),b(root.wstring(),other.wstring());
 auto studio=std::make_unique<Studio>();
 studio->onLogin=[&]{if(l.set(!studio->login))studio->login=l.enabled();};
 MUST(l.inspect()==LoginLink::Absent)
 MUST(studio->which(middle(studio->box(ToggleLogin)))==ToggleLogin)
 for(int i=0;i<18&&! (studio->focus==ToggleLogin);++i)studio->keyboardStep(false);
 MUST(studio->focus==ToggleLogin)
 studio->act(ToggleLogin);
 MUST(studio->login&&l.enabled()&&l.set(true))
 MUST(b.inspect()==LoginLink::Moved&&!b.set(false))
 MUST(b.set(true)&&b.enabled()&&!l.enabled())
 MUST(b.set(false)&&l.inspect()==LoginLink::Absent)
 auto out=_wfopen(l.path().c_str(),L"wb");MUST(out)
 fwrite("leave me alone",1,14,out);fclose(out);
 MUST(l.inspect()==LoginLink::Foreign&&!l.set(false)&&!l.set(true))
 MUST(fs::file_size(l.path())==14)
 fs::remove(l.path());fs::remove(other);MUST(fs::remove(root))
 puts("PASS panel control + tab, current user link arguments, read-back, move, removal and unrelated-file protection");
 CoUninitialize();
}
