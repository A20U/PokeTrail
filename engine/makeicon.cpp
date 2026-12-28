#include "check.hpp"
#include "studio.hpp"
using namespace trail;
#pragma pack(push,1)
struct IcoEntry {
 BYTE w,h,palette,reserved;
 WORD planes,bits;
 DWORD size,offset;
};
#pragma pack(pop)
int main(){
 CoInitialize(nullptr);
 Paint g;
 vector<IcoEntry> entries;vector<vector<BYTE>> chunks;
 const int sizes[]={16,20,24,32,40,48,64,128,256};
 DWORD offset=6+sizeof(IcoEntry)*ARRAYSIZE(sizes);
 for(int n:sizes){
  Surface s;s.create(g,n*3,n*3);g.begin(n*3/64.f);g.clear();
  g.dot({30,30},29,White);
  ball(g,{30,30},26.8f,0x241f26,0xff5145,White,-.31f);
  if(n>=20){
   g.poly({{35,31},{62,45},{51,50},{46,62}},White);
   g.path({{35,31},{62,45},{51,50},{46,62}},White,1,3.6f,true);
   g.poly({{35,31},{62,45},{51,50},{46,62}},0x252229);
  }
  check(g.end());
  vector<C> v(n*n);
  auto src=(C*)s.bits;
  for(int y=0;y<n;y++)for(int x=0;x<n;x++){
   int b=0,gr=0,r=0,a=0;
   for(int j=0;j<3;j++)for(int i=0;i<3;i++){auto z=src[(y*3+j)*3*n+x*3+i];b+=z&255;gr+=(z>>8)&255;r+=(z>>16)&255;a+=z>>24;}
   if(a)v[y*n+x]=rgb(255.f*r/a,255.f*gr/a,255.f*b/a)|((UINT32)((a+4)/9)<<24);
  }
  writeImage(L"..\\bin\\icon.png",n,n,(BYTE*)v.data(),true);
  auto in=fopen("..\\bin\\icon.png","rb");if(!in)return 4;
  fseek(in,0,SEEK_END);auto len=ftell(in);rewind(in);vector<BYTE> blob(len);fread(blob.data(),1,len,in);fclose(in);
  entries.push_back({BYTE(n),BYTE(n),0,0,1,32,(DWORD)len,offset});offset+=len;chunks.push_back(move(blob));g.set(nullptr);
 }
 auto out=fopen("poketrail.ico","wb");if(!out)return 5;
 WORD hdr[]={0,1,(WORD)entries.size()};fwrite(hdr,sizeof(hdr),1,out);
 fwrite(entries.data(),sizeof(IcoEntry),entries.size(),out);
 for(auto& v:chunks)fwrite(v.data(),1,v.size(),out);
 fclose(out);return 0;
}
