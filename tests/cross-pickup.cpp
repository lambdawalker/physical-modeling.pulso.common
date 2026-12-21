// SPDX-License-Identifier: MIT
#include <pm/dsp/cross_pickup.hpp>
#include <cassert>
#include <cmath>
using namespace pm::acoustic;
int main(){
 CrossPickup<2> network;network.begin(48000,2);
 Scene scene{{5,10,3},{{0,0,3},{0,0,1}},{{0,0,0},{0,0,1}},.65};
 Placement p;p.set(pattern,cardioid);
 network.place(0,{0,0,0},scene,p,10,0,false);
 network.place(1,{20,0,0},scene,p,10,0,false);
 double sum=0;unsigned first=0;
 for(unsigned t=0;t<2000;t++){
  double x[]={t==0?1.:0.,0.};network.push(x);
  const auto y=network.receive(1,false);
  assert(std::isfinite(y));if(std::abs(y)>1e-12&&!first)first=t;
  sum+=y*y;
  assert(network.receive(0,false)==0); // own source is processed by its local pickup
 }
 assert(sum>1e-7&&first>20); // another bell arrives after acoustic flight time
 network.clear();network.begin(48000,2);
 double silent[]={0,0};network.push(silent);assert(network.receive(1,false)==0);
 // Increasing source-to-mic distance attenuates the same pressure event.
 auto energy=[&](double spacing){network.clear();network.begin(48000,2);
  network.place(0,{0,0,0},scene,p,10,0,false);network.place(1,{spacing,0,0},scene,p,10,0,false);
  double e=0;for(int t=0;t<2000;t++){double x[]={t==0?1.:0.,0.};network.push(x);double y=network.receive(1,false);e+=y*y;}return e;
 };
 assert(energy(200)<energy(20)*.1);
 // Removing and readding a bell must not resurrect its old delay history.
 network.clear();network.begin(48000,2);
 for(int t=0;t<8;t++){double x[]={0.,1.};network.push(x);}
 network.begin(48000,1);network.push(silent);network.begin(48000,2);
 for(int t=0;t<500;t++){network.push(silent);assert(network.receive(0,false)==0);}

}
