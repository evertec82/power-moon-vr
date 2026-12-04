#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
// Game vibration threads publish here; only the render owner calls OpenXR.
void vr_input_vibration(int side,float low,float high);
void vr_input_stop_vibration(void);
typedef struct {
 uint64_t buttons;
 int32_t lx,ly,rx,ry;
 float accel[3],gyro[3];
 bool shake,has_motion;
 uint64_t stamp;
} VrControllerState;
typedef struct {
 float prev_pos[2][3],prev_vel[2][3];
 uint64_t prev_ns[2],shake_until_ns;
 bool has_pos[2],has_vel[2];
} VrShakeTracker;
static void vr_shake_sample(VrShakeTracker *tr,int h,uint64_t now_ns,bool pos_ok,const float pos[3],
                            bool vel_ok,const float vel[3],bool ang_ok,const float ang[3],
                            float out_accel[3],float out_gyro[3],float *out_score){
 float dt=(tr->prev_ns[h]&&now_ns>tr->prev_ns[h])?(float)((now_ns-tr->prev_ns[h])*1e-9):0;
 bool dt_ok=dt>=0.002f&&dt<=0.1f;
 float v[3]={0,0,0};bool have_v=false;
 if(vel_ok&&isfinite(vel[0])&&isfinite(vel[1])&&isfinite(vel[2])){v[0]=vel[0];v[1]=vel[1];v[2]=vel[2];have_v=true;}
 else if(pos_ok&&tr->has_pos[h]&&dt_ok&&isfinite(pos[0])&&isfinite(pos[1])&&isfinite(pos[2])){
  for(int i=0;i<3;i++)v[i]=(pos[i]-tr->prev_pos[h][i])/dt;have_v=true;
 }
 float a_g[3]={0,0,0},a_mag=0,v_mag=0;
 if(have_v){
  v_mag=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
  if(tr->has_vel[h]&&dt_ok){
   for(int i=0;i<3;i++)a_g[i]=(v[i]-tr->prev_vel[h][i])/(dt*9.80665f);
   a_mag=sqrtf(a_g[0]*a_g[0]+a_g[1]*a_g[1]+a_g[2]*a_g[2]);
  }
  for(int i=0;i<3;i++)tr->prev_vel[h][i]=v[i];
  tr->has_vel[h]=true;
 }else tr->has_vel[h]=false;
 if(pos_ok&&isfinite(pos[0])&&isfinite(pos[1])&&isfinite(pos[2])){
  for(int i=0;i<3;i++)tr->prev_pos[h][i]=pos[i];
  tr->has_pos[h]=true;
 }else tr->has_pos[h]=false;
 if(pos_ok||vel_ok)tr->prev_ns[h]=now_ns;
 float w[3]={0,0,0},w_mag=0;
 if(ang_ok&&isfinite(ang[0])&&isfinite(ang[1])&&isfinite(ang[2])){
  for(int i=0;i<3;i++)w[i]=ang[i];
  w_mag=sqrtf(w[0]*w[0]+w[1]*w[1]+w[2]*w[2]);
 }
 if(a_mag>=2.2f||w_mag>=4.8f||(a_mag>=1.4f&&v_mag>=1.1f))tr->shake_until_ns=now_ns+UINT64_C(90000000);
 float score=a_mag+w_mag*0.35f;
 if(score>*out_score){
  *out_score=score;
  for(int i=0;i<3;i++){
   float ag=a_g[i];if(ag>8.0f)ag=8.0f;if(ag<-8.0f)ag=-8.0f;
   out_accel[i]=ag;
   float gr=w[i]*0.15915494f;if(gr>5.0f)gr=5.0f;if(gr<-5.0f)gr=-5.0f;
   out_gyro[i]=gr;
  }
 }
}
static bool vr_shake_active(const VrShakeTracker *tr,uint64_t now_ns){
 return tr->shake_until_ns&&now_ns<=tr->shake_until_ns&&tr->shake_until_ns-now_ns<=UINT64_C(200000000);
}
typedef struct {bool primary[2],secondary[2],menu[2],click[2];float trigger[2],grip[2],stick[2][2];} VrControllerRaw;
static void vr_controller_stick(float x,float y,int32_t *ox,int32_t *oy){
 *ox=*oy=0;if(!isfinite(x)||!isfinite(y))return;float r=sqrtf(x*x+y*y);if(r<=.18f)return;
 float k=fminf((r-.18f)/.82f,1)/r;*ox=(int32_t)lroundf(x*k*32767);*oy=(int32_t)lroundf(y*k*32767);
}
static VrControllerState vr_controller_convert(const VrControllerRaw *r){
 VrControllerState s={0};
 if(r->primary[0])s.buttons|=1ull<<1;if(r->primary[1])s.buttons|=1ull<<0;
 if(r->secondary[0])s.buttons|=1ull<<2;if(r->secondary[1])s.buttons|=1ull<<3;
 for(int h=0;h<2;h++){if(r->click[h])s.buttons|=1ull<<(4+h);if(r->trigger[h]>.55f)s.buttons|=1ull<<(8+h);if(r->grip[h]>.65f)s.buttons|=1ull<<(6+h);if(r->menu[h])s.buttons|=1ull<<10;}
 if(r->secondary[0]&&r->secondary[1]){s.buttons&=~((1ull<<2)|(1ull<<3));s.buttons|=1ull<<10;}
 vr_controller_stick(r->stick[0][0],r->stick[0][1],&s.lx,&s.ly);vr_controller_stick(r->stick[1][0],r->stick[1][1],&s.rx,&s.ry);
 if(r->grip[0]>.65f&&r->grip[1]>.65f){s.buttons&=~((1ull<<6)|(1ull<<7));s.buttons|=1ull<<11;}
 else if(r->grip[0]>.65f&&(abs(s.rx)>20000||abs(s.ry)>20000)){
  if(s.rx< -20000)s.buttons|=1ull<<12;if(s.ry>20000)s.buttons|=1ull<<13;if(s.rx>20000)s.buttons|=1ull<<14;if(s.ry< -20000)s.buttons|=1ull<<15;
  s.buttons&=~(1ull<<6);s.rx=s.ry=0;}
 return s;
}
static void vr_merge_stick(int32_t *x,int32_t *y,int32_t vx,int32_t vy){
 int64_t ax=*x,ay=*y;int64_t a=ax*ax+ay*ay,b=(int64_t)vx*vx+(int64_t)vy*vy;if(b>a){*x=vx;*y=vy;}
}
static bool vr_controller_fresh(uint64_t stamp,uint64_t now){return stamp&&now>=stamp&&now-stamp<=UINT64_C(250000000);}
void vr_input_read(VrControllerState *out);
