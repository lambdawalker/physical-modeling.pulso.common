// SPDX-License-Identifier: MIT
#include <pm/engines/strike/contact.hpp>
#include <cassert>
#include <cmath>
#include <limits>
#include <cstdio>
using pm::engines::strike::Contact;
int main(){
    for(double rate:{8000.,11025.,22050.,44100.,48000.,96000.,192000.})
      for(double mass:{.001,.008,.04,.2,2.})
       for(double stiffness:{100.,8000.,100000.,10000000.})
        for(double ratio:{0.,.2,.7,2.}){
            Contact c;c.mass=mass;c.stiffness=stiffness;
            c.damping=2*std::sqrt(mass*stiffness)*ratio;c.reset(0,4);
            double total=0,energy=.5*mass*c.velocity*c.velocity;
            for(int i=0;i<int(rate*.12);++i){
                double f=c.tick(1/rate);total+=c.impulse;
                assert(std::isfinite(c.z)&&std::isfinite(c.velocity));
                assert(f>=0&&f<=c.forceLimit+1e-9);
                assert(c.impulse>=0&&c.impulse<=c.forceLimit/rate+1e-9);
                // With no external work a passive, unsaturated contact cannot
                // add energy; the saturated spring stores a bounded potential.
                double d=std::max(0.,c.z),limit=c.forceLimit/stiffness;
                double potential=d<=limit?.5*stiffness*d*d:c.forceLimit*(d-.5*limit);
                double next=.5*mass*c.velocity*c.velocity+potential;
                assert(next<=energy+1e-8);energy=next;
            }
            assert(total>0);
        }
    Contact empty;empty.reset(-.1,-2);assert(empty.tick(1./48000)==0);
    Contact outside;outside.reset(.1,2);assert(outside.tick(1./48000,0,false)==0);
    Contact press;press.reset();double total=0;
    for(int i=0;i<4800;i++){press.tick(1./48000,i<2400?20:-60);total+=press.impulse;}
    assert(total>0&&press.velocity<0);
    Contact bad;bad.mass=0;assert(bad.tick(1./48000)==0);
    bad.mass=.04;bad.reset();assert(bad.tick(std::numeric_limits<double>::quiet_NaN())==0);
    assert(bad.tick(1./48000,std::numeric_limits<double>::infinity())==0);
    std::puts("bounded contact: force, passivity, withdrawal and invalid inputs passed");
}
