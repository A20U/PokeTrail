#pragma once
#include "pointer.hpp"
#include <shobjidl.h>
#pragma comment(lib,"uuid")
namespace trail {
// Registration is opt-in from a visible setting. Use a single normal shortcut,
// scoped to the current user, with no elevated privileges or registry edits.
struct LoginLink {
 enum State { Absent, Here, Moved, Foreign };
 wstring dir,exe;
 static constexpr const wchar_t *flag=L"--login";
 static constexpr const wchar_t *label=L"PokéTrail · 登录时自动启用桌面指针";
 static wstring startup(){
  PWSTR path=nullptr;
  if(FAILED(SHGetKnownFolderPath(FOLDERID_Startup,KF_FLAG_DEFAULT,nullptr,&path)))return {};
  wstring out=path;CoTaskMemFree(path);return out;
 }
 explicit LoginLink(wstring folder=startup(),wstring target=module()):dir(move(folder)),exe(move(target)){}
 wstring path()const{return dir+L"\\PokeTrail.lnk";}
 static bool make(ComPtr<IShellLinkW>& link,ComPtr<IPersistFile>& file){
  return SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))&&
         SUCCEEDED(link.As(&file));
 }
 State inspect()const{
  if(dir.empty()||exe.empty())return Foreign;
  auto dest=path();auto attr=GetFileAttributesW(dest.c_str());
  if(attr==INVALID_FILE_ATTRIBUTES)return GetLastError()==ERROR_FILE_NOT_FOUND?Absent:Foreign;
  if(attr&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))return Foreign;
  ComPtr<IShellLinkW> link;ComPtr<IPersistFile> file;
  wchar_t target[32768]{},args[256]{},title[256]{};
  if(!make(link,file)||FAILED(file->Load(dest.c_str(),STGM_READ))||
     FAILED(link->GetDescription(title,int(std::size(title))))||wcscmp(title,label)||
     FAILED(link->GetArguments(args,int(std::size(args))))||wcscmp(args,flag)||
     FAILED(link->GetPath(target,int(std::size(target)),nullptr,SLGP_RAWPATH))||!target[0])return Foreign;
  return _wcsicmp(target,exe.c_str())?Moved:Here;
 }
 bool enabled()const{return inspect()==Here;}
 bool set(bool turnOn)const{
  auto state=inspect();auto dest=path();
  if(state==Foreign)return false;
  if(!turnOn)return state==Absent||(state==Here&&DeleteFileW(dest.c_str()));
  if(state==Here)return true;
  auto work=exe.substr(0,exe.find_last_of(L"\\/"));
  if(exe.size()>=MAX_PATH||dest.size()>=MAX_PATH||work.empty()||
     GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES)return false;
  ComPtr<IShellLinkW> link;ComPtr<IPersistFile> file;
  if(!make(link,file)||FAILED(link->SetPath(exe.c_str()))||
     FAILED(link->SetArguments(flag))||FAILED(link->SetWorkingDirectory(work.c_str()))||
     FAILED(link->SetDescription(label))||FAILED(link->SetIconLocation(exe.c_str(),0)))return false;
  wchar_t tmp[MAX_PATH]{};
  if(dir.size()+16>=MAX_PATH||!GetTempFileNameW(dir.c_str(),L"PTL",0,tmp))return false;
  bool saved=SUCCEEDED(file->Save(tmp,FALSE));
  file.Reset();link.Reset();
  bool done=saved&&state==inspect()&&MoveFileExW(tmp,dest.c_str(),
           MOVEFILE_WRITE_THROUGH|(state==Moved?MOVEFILE_REPLACE_EXISTING:0));
  if(!done)DeleteFileW(tmp);
  return done&&enabled();
 }
};
}
