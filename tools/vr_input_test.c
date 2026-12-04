#include <assert.h>
#include <stdio.h>
#include "../runtime/nvn/vulkan/vr_input_state.h"
int main(void){VrControllerRaw r={0};VrControllerState s=vr_controller_convert(&r);assert(s.buttons==0&&s.lx==0&&s.ry==0);
 r.primary[1]=true;s=vr_controller_convert(&r);assert(s.buttons==1);r.primary[1]=false;r.primary[0]=true;s=vr_controller_convert(&r);assert(s.buttons==2);
 r.primary[0]=r.primary[1]=r.secondary[0]=true;s=vr_controller_convert(&r);assert(s.buttons==7);
 r.secondary[1]=true;s=vr_controller_convert(&r);assert((s.buttons&(1ull<<10))&&!(s.buttons&12));
 memset(&r,0,sizeof r);r.trigger[0]=.9f;r.grip[0]=r.grip[1]=1;r.click[0]=r.click[1]=true;s=vr_controller_convert(&r);assert((s.buttons&(1ull<<11))&&!(s.buttons&192)&&((s.buttons&48)==48)&&(s.buttons&256));
 memset(&r,0,sizeof r);r.grip[0]=1;r.stick[1][0]=1;s=vr_controller_convert(&r);assert(s.buttons==(1ull<<14)&&s.rx==0);
 int32_t x,y;vr_controller_stick(.1f,.05f,&x,&y);assert(!x&&!y);vr_controller_stick(0,1,&x,&y);assert(!x&&y==32767);vr_controller_stick(NAN,0,&x,&y);assert(!x&&!y);
 x=24000;y=0;vr_merge_stick(&x,&y,0,1000);assert(x==24000&&y==0);vr_merge_stick(&x,&y,0,32767);assert(x==0&&y==32767);
 assert(vr_controller_fresh(100,200));assert(!vr_controller_fresh(100,99));assert(!vr_controller_fresh(1,250000002));assert(!vr_controller_fresh(0,10));
 // VR motion shake detection: rest, gentle motion, linear flick, angular flick, position fallback, and pause immunity.
 VrShakeTracker tr={0};float acc[3]={0},gyr[3]={0},score=-1;
 const float z3[3]={0,0,0},v_slow[3]={0.2f,0,0},v_flick[3]={1.2f,0,0},w_flick[3]={0,5.5f,0};
 vr_shake_sample(&tr,0,1000000000ull,true,z3,true,z3,true,z3,acc,gyr,&score);
 assert(!vr_shake_active(&tr,1000000000ull));
 score=-1;vr_shake_sample(&tr,0,1016000000ull,true,z3,true,v_slow,true,z3,acc,gyr,&score);
 assert(!vr_shake_active(&tr,1016000000ull));
 score=-1;vr_shake_sample(&tr,0,1032000000ull,true,z3,true,v_flick,true,z3,acc,gyr,&score);
 assert(vr_shake_active(&tr,1032000000ull));
 assert(vr_shake_active(&tr,1100000000ull));
 assert(!vr_shake_active(&tr,1200000000ull));
 memset(&tr,0,sizeof tr);score=-1;
 vr_shake_sample(&tr,1,2000000000ull,true,z3,false,z3,true,w_flick,acc,gyr,&score);
 assert(vr_shake_active(&tr,2000000000ull));
 memset(&tr,0,sizeof tr);score=-1;
 const float p0[3]={0,0,0},p1[3]={0.01f,0,0},p2[3]={-0.02f,0,0};
 vr_shake_sample(&tr,0,3000000000ull,true,p0,false,z3,false,z3,acc,gyr,&score);
 score=-1;vr_shake_sample(&tr,0,3016000000ull,true,p1,false,z3,false,z3,acc,gyr,&score);
 assert(!vr_shake_active(&tr,3016000000ull));
 score=-1;vr_shake_sample(&tr,0,3032000000ull,true,p2,false,z3,false,z3,acc,gyr,&score);
 assert(vr_shake_active(&tr,3032000000ull));
 // Long gap (>100ms) must not produce a false shake.
 memset(&tr,0,sizeof tr);score=-1;
 vr_shake_sample(&tr,0,4000000000ull,true,p0,true,z3,false,z3,acc,gyr,&score);
 score=-1;vr_shake_sample(&tr,0,4500000000ull,true,p2,true,v_flick,false,z3,acc,gyr,&score);
 assert(!vr_shake_active(&tr,4500000000ull));
 puts("VR button/chord mapping, deadzone, motion shake, gamepad coexistence and stale-input release checks passed");}
