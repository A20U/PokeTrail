#pragma once
#include "forms.hpp"
#include "wheel.hpp"
#include "render.hpp"
namespace trail {
inline void fishView(View& v,float strength=1){
 v.pitch=.601f+.031f*strength;
 v.pivot={0,.079f,-.155f};v.zoom=1.13f;
}
inline void rollPose(int id,Pose& pose,View& v,float fold,float angle,float side){
 float a=sat(fold),still=1-a;
 auto& m=model(id);
 if(id==Karp){
  // A flop goes over the long axis of the fish, not around the cursor.
  v.flip=angle;v.pitch+=.16f*a;v.roll*=1-.77f*a;
  return;
 }
 auto& q=forms(id).ball;
 if(id==Bulb){
  float pulse=.5f-.5f*cos(angle);
  m.sample(pose,550,.353f+.039f*pulse,.70f*a);
  v.pitch=mix(v.pitch,.42f+.067f*pulse,a);
  v.yaw+=angle;v.roll=mix(v.roll,.051f*sin(angle),a);
  v.stretch=mix(v.stretch,-.066f+.04f*pulse,a);
  v.vines*=still;
 }else{
  for(int i=0;i<m.nb;i++)pose[i]=mix(pose[i],q[i],a);
  // A little slack is taken up before the long tail reaches the head.
  if(id==Mew)pose[35].scale=pose[35].scale*(1-.326f*sq(sin(pi*a)));
  v.stretch*=still;v.roll*=still;
  if(id==Turtle){
   v.detail.withdraw=a;
   v.pivot={0,-.021f*a,-.042f*a};
   v.tumble=1.13f*a;v.yaw+=angle;
   v.pitch=mix(v.pitch,.635f+.046f*sin(angle),a);
   v.zoom+=.20f*a;
  }else{
   Vec focus=id==Pika?Vec{0,-.041f,-.051f}:id==Ember?Vec{0,-.056f,-.028f}:Vec{0,-.064f,.034f};
   v.pivot=focus*a;
   v.tumble=angle*side;
   v.pitch=mix(v.pitch,.172f,a);
   v.zoom+=a*(id==Mew?.109f:-.081f);
  }
 }
 v.headYaw*=still;v.tailYaw*=still;v.tailLift*=still;
 auto& d=v.detail;
 d.headPitch*=still;d.headRoll*=still;d.hips*=still;
 d.earPitch*=still;d.earTilt*=still;d.earEnd*=still;d.earBend*=still;
 for(int i=0;i<7;i++){d.curl[i]*=still;d.lift[i]*=still;}
}
}
