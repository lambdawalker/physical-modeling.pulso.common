// SPDX-License-Identifier: MIT
// Build-time UI metadata from the same mappings used by the native controls.
#include <cstdio>
#include <map>
#include "Controls.hpp"
#if defined(PULSO_CHISPA)
using namespace chispa;
#elif defined(PULSO_SEMILLA)
using namespace semilla;
#elif defined(PULSO_SURCO)
using namespace surco;
#endif
int main(){
    std::map<int,int> pairs;
    auto pair=[&](int base,int depth){if(base>=0&&depth>=0&&base!=depth)pairs.emplace(base,depth);};
#if defined(PULSO_FOUNDRY) || defined(PULSO_MADERA)
    for(int slot=0;slot<maxSlots;++slot)
        for(int id=0;id<parameterCount;++id)pair(id,variationFor(slot,id));
#elif defined(PULSO_CUERO) || defined(PULSO_DUETO)
    for(int slot=0;slot<maxSlots;++slot){
        for(int field=0;field<stride;++field)pair(baseFor(slot)+field,variationId(slot,field));
        pair(aimId(slot,0),Depths::id(StrikeX,slot));
        pair(aimId(slot,1),Depths::id(StrikeY,slot));
    }
#elif defined(PULSO_CHISPA) || defined(PULSO_SEMILLA) || defined(PULSO_SURCO)
    for(int id=0;id<count;++id)pair(id,depthId(id));
#if defined(PULSO_SEMILLA)
    pair(BrakeA,depthId(BrakeA));pair(BrakeB,depthId(BrakeB));
#elif defined(PULSO_SURCO)
    pair(Lateral,depthId(Lateral));pair(Lean,depthId(Lean));
#endif
#else
#error Unsupported Pulso product
#endif
    std::printf("export default {");bool comma=false;
    for(auto [base,depth]:pairs){std::printf("%s\"%d\":\"%d\"",comma?",":"",base,depth);comma=true;}
    std::puts("};");
}
