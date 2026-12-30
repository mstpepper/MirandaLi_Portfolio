// Off-robot sim of move_to_pose() (include/boomerang_controller.hpp) on a simple tank-drive model:
// 2.75" wheels at 450 rpm, 11.5" track, first-order wheel lag, a small deadband, perfect odom.
// It runs each leg of right_three_pin_move_to_pose with the constants from autons.cpp, then move_to_pose_ez_approach()'s
// hand-over from a few starting offsets.
// The model has no wheel slip, so it can't tell you the right drift; tune that on the robot.
//
//   g++ -std=c++17 -O2 -Iinclude tools/boomerang_sim.cpp -o boomerang_sim && ./boomerang_sim [drift]
#include <cstdlib>
#include <cstdio>
#include "boomerang_controller.hpp"
using namespace boom;
double DRIFT=2; const double DT=0.01, VMAX=2.75*M_PI*450/60, TRACK=11.5, TAU=0.12;
struct Robot{double x,y,t,vl=0,vr=0;
 void step(double ul,double ur){auto tg=[](double u){u=std::clamp(u,-127.0,127.0);return std::fabs(u)<8?0:u/127*VMAX;};
  vl+=(tg(ul)-vl)*DT/TAU; vr+=(tg(ur)-vr)*DT/TAU; double v=(vl+vr)/2,w=(vl-vr)/TRACK; double th=to_rad(t)+w*DT/2;
  x+=v*DT*sin(th); y+=v*DT*cos(th); t+=to_deg(w*DT);}};
const char* ex[]={"RUNNING","SETTLED","CROSSED","STOPPED","TIMEOUT","OVER_CURRENT"};
Robot R{0,0,0};
// Copy of what move_to_pose() reads from default_constants() in src/autons.cpp, in one place.  Keep it in step after
// retuning, or the sim runs old numbers.
Settings robot_settings(){ Settings s;
 s.lat_kp=8.7; s.lat_kd=35;   // pid_drive_constants_set(8.7, 0.0, 35.0)
 s.ang_kp=3.5; s.ang_kd=80;   // pid_odom_boomerang_constants_set(3.5, 0.0, 80)
 s.lat_small_time=90; s.lat_small_error=1; s.lat_big_time=250; s.lat_big_error=3; s.velocity_time=500;  // pid_odom_drive_exit_condition_set
 s.ang_small_time=90; s.ang_small_error=3; s.ang_big_time=250; s.ang_big_error=7;                       // pid_odom_turn_exit_condition_set
 s.timeout=5000;  // MoveToPoseParams::timeout default in include/move_to_pose.hpp: a leg slower than this times out on the robot
 s.drift=DRIFT; return s;}
// close_distance is the leg's MoveToPoseParams::close_distance in src/autons.cpp, 0 for the default
void mv(const char*n, Pose tg, bool fwd=true, double close_distance=0){ Settings s=robot_settings(); s.forwards=fwd;
 if(close_distance>0) s.close_distance=close_distance;
 R.vl=R.vr=0; Controller c; c.start({R.x,R.y,R.t},tg,s,10); int ms=0; Output o;
 while(true){o=c.step({R.x,R.y,R.t}); if(o.exit!=Exit::RUNNING)break; R.step(o.left,o.right); ms+=10;}
 printf("%-22s -> (%6.2f,%6.2f,%7.1f)  pos err %4.2f  heading err %5.1f  %4.2fs %s\n",n,R.x,R.y,wrap180(R.t),std::hypot(R.x-tg.x,R.y-tg.y),wrap180(R.t-tg.theta),ms/1000.0,ex[(int)o.exit]);}
void place(double x,double y,double t){R.x=x;R.y=y;R.t=t;}
// move_to_pose_ez_approach()'s ending: EZ's approach hands over just inside close_distance, `off_side` inches to the side
// of the target line, still driving at `speed` (out of 127), heading `head` (EZ arrives not yet lined up).  Outputs are rounded like drive_set() does.  With
// `alias`, odom misses an update every third pass, like EZ's task drifting out of step with the motion loop.
void handover(const char* n, Pose tg, double off_side, double head, double speed, bool alias=false){
 Settings s=robot_settings();
 const double d=s.close_distance-0.1, back=std::sqrt(d*d-off_side*off_side), a=to_rad(tg.theta);  // d from the target
 Robot r{tg.x-back*sin(a)+off_side*cos(a), tg.y-back*cos(a)-off_side*sin(a), head}; r.vl=r.vr=speed/127*VMAX;
 Controller c; c.start({r.x,r.y,r.t},tg,s,10,speed); int ms=0; Output o; Pose seen{r.x,r.y,r.t};
 while(true){ if(!alias||ms%30!=0) seen={r.x,r.y,r.t}; o=c.step(seen); if(o.exit!=Exit::RUNNING)break;
  r.step(std::lround(o.left),std::lround(o.right)); ms+=10;}
 printf("%-32s -> pos err %4.2f (reported %4.2f)  heading err %5.1f  %4.2fs %-8s%s\n",n,std::hypot(r.x-tg.x,r.y-tg.y),o.dist,wrap180(r.t-tg.theta),ms/1000.0,ex[(int)o.exit],
   o.dist>s.lat_big_error?"  <- off to the side, move_to_pose.cpp warns":"");}
int main(int c,char**v){ if(c>1)DRIFT=atof(v[1]);
 mv("goal",{23,14.5,45});
 { double t=R.t; place(R.x-12*sin(to_rad(t)),R.y-12*cos(to_rad(t)),135);} mv("wall pin",{23.86,-4.64,180});
 place(35.16,0.36,-45); mv("goal (-45)",{24.55,10.96,-45});
 mv("back off rev (45)",{35,2.5,45},false,4);
 mv("corner pin (45)",{49.14,16.64,45});
 mv("goal (-90)",{23.6,14,-90});
 place(R.x+10,R.y,-90); mv("last pin (-45)",{24,37,-45});
 place(R.x,R.y,180); mv("goal (180)",{24,14,180});
 place(R.x,R.y+10,180); mv("loader (180)",{58.5,-4.1,180});
 printf("\nmove_to_pose_ez_approach hand-over at the edge of close_distance:\n");
 handover("in line, 100 power",{23,14.5,45},0,45,100);
 handover("1 in to the side, 15 deg off",{23,14.5,45},1,30,100);
 handover("3 in to the side, 30 deg off",{23,14.5,45},3,15,100);
 handover("1 in to the side, odom aliasing",{23,14.5,45},1,30,100,true);
 handover("2 in to the side, heading away",{23,14.5,45},2,60,100);
 handover("4 in to the side, heading away",{23,14.5,45},4,60,100);
}
