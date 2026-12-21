// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace pm::engines::strike {
// Ballistic contact map for a mallet constrained toward a locally planar sheet.
// SI units. Restitution dissipates normal energy; Coulomb friction dissipates
// tangent motion. Follow-through is hand acceleration toward the sheet, not a
// requested bounce count or delay. The host supplies the actual surface bounds.
struct ContactMotion {
 double normalSpeed=1,tangentialSpeed=0,direction=0,restitution=0,friction=.2;
 double followThrough=0,contactTime=.001;
};
struct ContactEvent {double time=0,normalSpeed=0,tangentSpeed=0,x=0,y=0;};
struct ContactSequence {
 static constexpr unsigned capacity=8;
 std::array<ContactEvent,capacity> contacts{};
 unsigned count=0;
};
inline ContactSequence resolveContacts(ContactMotion m){
 auto finite=[](double x,double lo,double hi){return std::isfinite(x)?std::clamp(x,lo,hi):lo;};
 m.normalSpeed=finite(m.normalSpeed,0,10);m.tangentialSpeed=finite(m.tangentialSpeed,0,10);
 m.restitution=finite(m.restitution,0,.85);m.friction=finite(m.friction,0,1);
 m.followThrough=finite(m.followThrough,0,200);m.contactTime=finite(m.contactTime,.00005,.01);
 if(!std::isfinite(m.direction))m.direction=0;
 ContactSequence out;
 double t=0,x=0,y=0,v=m.normalSpeed,u=m.tangentialSpeed;
 const double dx=std::cos(m.direction),dy=std::sin(m.direction);
 while(out.count<ContactSequence::capacity&&v>=.001&&t<=.12){
  out.contacts[out.count++]={t,v,u,x,y};
  u=std::max(0.,u-m.friction*(1+m.restitution)*v);
  v*=m.restitution;
  if(!m.followThrough||v<.001)break;
  const double flight=2*v/m.followThrough;
  // End the impact sequence once flight no longer separates the two bodies
  // for at least one compression interval; this becomes sustained contact.
  if(flight<=m.contactTime)break;
  t+=flight;x+=u*flight*dx;y+=u*flight*dy;
 }
 return out;
}
} // namespace pm::engines::strike
