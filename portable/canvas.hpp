#pragma once
// Lightweight display list: one premultiplied 3D sprite plus vector effects.
// The same commands are consumed by Core Graphics and Canvas 2D.
namespace trail {
enum OpCode:int {Ellipse, Ring, Fill, Stroke, Closed, Bolt, Sprite};
struct Op{
 int code;C color;float alpha,pen,x,y,w,h;int offset,count;
};
static_assert(sizeof(Op)==40&&sizeof(V)==8);
struct Paint{
 float scale=1,opacity=1;
 vector<Op> ops;vector<V> vertices;
 const C* image=nullptr;int w=0,h=0;
 struct Offset{float _31=0,_32=0;};
 Offset origin;
 Offset transform()const{return origin;}
 void begin(float s=1,float ox=0,float oy=0){
  scale=s;origin={ox,oy};opacity=1;ops.clear();vertices.clear();image=nullptr;w=h=0;
 }
 void stamp(int,const C* data,int px,int py,R dest,float alpha,bool){
  image=data;w=px;h=py;
  ops.push_back({Sprite,0,sat(alpha*opacity),0,dest.left,dest.top,width(dest),height(dest),0,0});
 }
 void ellipse(V p,float x,float y,C c,float a){
  if(a>.0001f&&x>0&&y>0)ops.push_back({Ellipse,c,sat(a*opacity),0,p.x,p.y,x,y,0,0});
 }
 void dot(V p,float r,C c,float a=1){ellipse(p,r,r,c,a);}
 void circle(V p,float r,C c,float a=1,float w=1){
  if(a>.001f&&w>0&&r>0)ops.push_back({Ring,c,sat(a*opacity),w,p.x,p.y,r,r,0,0});
 }
 void add(int op,const V* p,size_t n,C c,float a,float w){
  if(n<2||a<.001f||w<=0)return;
  ops.push_back({op,c,sat(a*opacity),w,0,0,0,0,int(vertices.size()),int(n)});
  vertices.insert(vertices.end(),p,p+n);
 }
 void shape(const V* p,size_t n,C c,float a=1,float w=1,bool full=false,bool closed=false){
  add(full?Fill:closed?Closed:Stroke,p,n,c,a,w);
 }
 void bolt(const V* p,size_t n,C c,float a,float w){add(Bolt,p,n,c,a,w);}
 void line(V a,V b,C c,float alpha=1,float w=1,bool=true){V q[]={a,b};add(Stroke,q,2,c,alpha,w);}
 void path(std::initializer_list<V> p,C c,float a=1,float w=1,bool closed=false){shape(p.begin(),p.size(),c,a,w,false,closed);}
 void poly(std::initializer_list<V> p,C c,float a=1){shape(p.begin(),p.size(),c,a,1,true);}
 void star(V p,float r,C c,float a=1,float t=0,float ratio=.8f,float inner=.18f){
  if(r<=.2f||a<.002f)return;
  V x=dir(t)*(r*ratio),y=dir(t).perp()*r;
  poly({p-x,p-(x+y)*inner,p-y,p+(x-y)*inner,p+x,p+(x+y)*inner,p+y,p-(x-y)*inner},c,a);
 }
};
}
