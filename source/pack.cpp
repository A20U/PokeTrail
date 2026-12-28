// One-time material bake. The native Windows version decodes the source
// PNGs with WIC. Ship those same resolved materials to macOS and WebAssembly.
#include "../engine/rig.hpp"
using namespace trail;
static FILE* fp;
static void put(const void* p,size_t n){if(fwrite(p,1,n,fp)!=n)throw std::runtime_error("pack write error");}
static void num(int a){put(&a,4);}
int main(){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 library.load();
 for(int i=0;i<Count;i++){
  auto& rig=model(i);Reader r(i);
  char target[80];sprintf_s(target,"../bin/model%d.bin",i);fp=fopen(target,"wb");if(!fp)return 2;
  r.take(8);put("TRAIL2M1",8);auto header=r.pos;
  int dex=r.next<int>(),nb=r.next<int>(),nv=r.next<int>(),nt=r.next<int>(),nm=r.next<int>(),ni=r.next<int>(),nc=r.next<int>();
  r.take(nb*sizeof(Bone)+nv*sizeof(Vertex)+nt*sizeof(Triangle));put(header,r.pos-header);
  r.take(nm*sizeof(Shader));
  for(int t=0;t<ni;t++){auto n=r.next<UINT>();r.take(n);}
  for(auto& m:rig.surfaces){
   int n=0;while(std::max(m.levels[n].w,m.levels[n].h)>512)++n;
   auto& p=m.levels[n];num(m.kind);num(p.w);num(p.h);put(p.pixels.data(),p.w*p.h*4);
  }
  put(r.pos,r.left);printf("%03d %d bones, %d faces, %d clips, %ld bytes\n",dex,nb,nt,nc,ftell(fp));
  if(fclose(fp))return 3;
 }
 CoUninitialize();
}
