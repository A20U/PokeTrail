#pragma once
#include "core.hpp"
namespace trail {
// Position and velocity for a closed-form damped oscillator. Frequency is in rad/s.
struct Damped {
 float x=0,v=0;
 void to(float target,float frequency,float damping,float dt) {
  float h=frequency*dt,z=clamp(damping,.01f,.9998f),b=sqrt(1-z*z);
  float c=cos(h*b),s=sin(h*b)/b,k=exp(-z*h),p=x-target;
  x=target+k*((c+z*s)*p+s*v/frequency);
  v=k*(-frequency*s*p+(c-z*s)*v);
 }
 // Integrate a linearly moving goal for a whole display interval.
 // x is displacement relative to the goal and v is absolute velocity.
 // Integrating the ramp avoids refresh-dependent lag or stair steps.
 void track(float ds,float dt,float frequency,float damping){
  float speed=ds/dt;
  v-=speed;
  to(-2*damping*speed/frequency,frequency,damping,dt);
  v+=speed;
 }
};
struct Chase{
 Damped x,y;
 V sample(V dp,float dt,float speed,float size){
  float w=mix(19.f,57.f,speed),d=.865f;
  x.track(dp.x,dt,w,d);y.track(dp.y,dt,w,d);
  V e{x.x,y.x};
  // A continuous compression of long lags prevents a visible crease as
  // the pointer accelerates through the normal trailing distance.
  float limit=size*mix(2.23f,1.08f,speed);
  float stretch=e.len2()/sq(limit);
  if(stretch>16){ // OS warp, well beyond the visible response
   float f=4/sqrt(stretch);e*=f;x.x=e.x;y.x=e.y;x.v*=f;y.v*=f;stretch=16;
  }
  return e/sqrt(sqrt(1+stretch*stretch));
 }
};
}
