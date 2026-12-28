#pragma once
#include "pursuit.hpp"
#include "rig.hpp"
namespace trail {
// Contact schedule for the slow side step and the two small braking steps.
// Positions are in units of one pet diameter, independent of DPI and zoom.
struct Footwork{
 struct Foot{
  Damped x,y,z,flex;
  void drive(Vec target,float angle,float dt){
   x.to(target.x,104.f,.96f,dt);y.to(target.y,104.f,.96f,dt);
   z.to(target.z,89.f,.94f,dt);flex.to(angle,82.f,.95f,dt);
  }
 } foot[4];
 Damped support,weight,sway,bob,anticipation;
 float landing=0,lead=1,clock=2;
 static float toeX(int id,int limb,float yaw){
  constexpr float half[]={.127f,.18f,.2f,.165f};
  constexpr float depth[]={.026f,-.013f,.242f,.013f};
  float u=half[id]*(limb%2?-1.f:1.f),v=limb<2?depth[id]:-.25f;
  return cos(yaw)*u-sin(yaw)*v;
 }
 static float plantedX(const Pursuit& p,int id,int limb,float at){
  return p.plan(id,at).x+toeX(id,limb,p.angleAt(at));
 }
 // Only deliberate travel can initiate a braking pair. The first step
 // finishes on the foot opposite the last high point of the walk cycle.
 void track(const Pursuit& p,int id,float size,float gait,float dt,bool engaged,float tightness){
  if(id>Ember)return;
  if(p.stillAge<.001f){
   landing=max(landing*exp(-7.f*dt),smooth(1.15f,6.1f,p.steps)*p.focus);
   lead=sin(tau*gait)>0?1.f:-1.f;clock=0;
  }else if(clock<1.f)clock+=dt;
  if(engaged||clock>.54f)landing=0;
  support.to(p.movingHome?1.f:0.f,p.movingHome?55.f:26.f,.98f,dt);
  float preparing=smooth(.52f,.73f,p.stillAge)*p.attention;
  anticipation.to(max(p.plant,.86f*preparing),42.f,.98f,dt);
  float ground=0,shift=0,pass=0;
  // Match the support phase to the lag of the actual body spring, even
  // with the follow speed slider at either end.
  float delay=.825f*(1.73f/mix(19.f,57.f,tightness))-.010f;
  float u=p.movingHome?(p.parkTime-delay)/p.parkDuration:0.f;
  int steps=2+int((id==Bulb?4.6f:3.5f)*p.stepAmount);
  float bar=u*steps;
  int first=p.landing.x>p.stance.x?0:1;
  for(int j=0;j<(id==Bulb?4:2);++j){
   Vec ds{};float tilt=0;
   float s=(j%2?-1.f:1.f);
   bool front=j>=2;
   if(p.movingHome&&p.stepAmount>.005f){
    // The supporting leg aims at a fixed patch until its mate lands.
    // Diagonal pairs move together on Bulbasaur.
    int off=(j%2)^first^int(front);
    float a=bar-(front?.107f:0);
    int k=off+2*int(floor((a-off)*.5f));
    float f=sat(a-k),phase=smooth(.034f,.948f,f);
    float lo=k<2?0.f:(k-.5f)/steps,hi=k<0?0:k>=steps-2?1.f:(k+1.5f)/steps;
    float goal=mix(plantedX(p,id,j,lo),plantedX(p,id,j,hi),phase);
    float contact=(p.feet.x-p.origin.x)/size+toeX(id,j,p.yaw.a);
    float dx=goal-contact,limit=front?.079f:(id==Bulb?.140f:.152f);
    float r=sq(sq(dx/limit));
    dx=dx/sqrt(sqrt(sqrt(1+r*r)));
    float envelope=smooth(.008f,.29f,p.stepAmount)*(1-smooth(.975f,1.185f,u));
    float lift=k<0||k>=steps?0:sq(sin(pi*f))*p.stepAmount;
    float height=front?.042f:id==Bulb?.069f:.077f;
    float raise=lift*height;
    float toe=lift*cos(pi*f);
    tilt=lift*(-.174f+.219f*cos(pi*f));
    float yaw=p.yaw.a;
    ds=Vec{dx*cos(yaw)+.012f*lift*s,-dx*sin(yaw)-.025f*lift,raise}*envelope;
    if(!front){
     ground+=lift;shift-=s*lift;pass+=s*toe;
    }
   }else if(landing>.001f){
    float f=sat((clock-(lead*s*(front?-1.f:1.f)>0?.102f:.257f)-(front?.021f:0))/.199f);
    float lift=landing*sq(sin(pi*f));
    float power=lift*(front?.56f:1.f);
    ds={.018f*power*s,-.038f*power,.057f*power};
    tilt=-.195f*power;
    if(!front){ground+=lift*.64f;shift-=s*lift*.6f;pass+=s*lift*.74f;}
   }
   foot[j].drive(ds,tilt,dt);
  }
  bob.to(ground,69.f,.92f,dt);sway.to(shift,55.f,.95f,dt);weight.to(pass,58.f,.9f,dt);
 }
 float walking()const{return sat(support.x);}
 void apply(Articulation& a,float strength)const{
  for(int i=0;i<4;i++){
   const auto& f=foot[i];
   a.toe[i]=Vec{f.x.x,f.y.x,f.z.x}*strength;a.flex[i]=f.flex.x*strength;
  }
  a.step=anticipation.x*strength;
  a.beat=weight.x*strength;
 }
};
}
