// SPDX-License-Identifier: MIT
#include <pm/engines/strike/contact.hpp>
#include <cassert>
#include <cmath>
#include <limits>
using namespace pm::engines::strike;
int main(){
 ContactMotion m; m.normalSpeed=2;m.restitution=.6;m.followThrough=0;
 auto direct=resolveContacts(m);
 assert(direct.count==1);assert(direct.contacts[0].time==0);
 // A freely departing mallet cannot acquire a hidden delayed second pulse.
 m.followThrough=100;auto bounce=resolveContacts(m);
 assert(bounce.count>1&&bounce.count<=ContactSequence::capacity);
 assert(std::abs(bounce.contacts[1].time-.024)<1e-9);
 double impulse=0;
 for(unsigned i=0;i<bounce.count;i++){
  const auto c=bounce.contacts[i];assert(std::isfinite(c.normalSpeed));
  if(i){assert(c.time>bounce.contacts[i-1].time);assert(c.normalSpeed<bounce.contacts[i-1].normalSpeed);}
  impulse+=c.normalSpeed;
 }
 assert(impulse<=5.+1e-9); // 2 + 1.2 + .72 + ... <= 2/(1-.6).
 // Friction changes travel, never the anchor of the first impact.
 m.tangentialSpeed=1;m.direction=0;m.friction=0;
 auto free=resolveContacts(m);m.friction=.1;auto drag=resolveContacts(m);
 assert(free.contacts[0].x==0&&drag.contacts[0].x==0);
 assert(free.contacts[1].x>drag.contacts[1].x);
 m.direction=std::acos(-1.)/2;auto along=resolveContacts(m);
 assert(std::abs(along.contacts[1].x)<1e-9&&along.contacts[1].y>0);
 // Bounds include malformed host/automation input and extreme follow-through.
 for(double speed:{0.,.1,10.,std::numeric_limits<double>::infinity()}){
  m.normalSpeed=speed;m.restitution=4;m.followThrough=10000;
  auto q=resolveContacts(m);assert(q.count<=ContactSequence::capacity);
  for(unsigned i=0;i<q.count;i++)assert(std::isfinite(q.contacts[i].time)&&q.contacts[i].time<=.12);
 }
}
