// SPDX-License-Identifier: MIT
// Included after the last released parameter. The gaps for inapplicable
// fields are reserved so host sessions can never change index meaning.
namespace mdl=pm::model;
const unsigned j=i-modelStart;
auto& o=engine.studio.options;
char symbol[64],label[80];
if(j>=mdl::fields){
    std::snprintf(symbol,sizeof symbol,"pulso_meter_%u",j-mdl::fields);
    std::snprintf(label,sizeof label,"Spectrum %u",j-mdl::fields+1);
    control.symbol=symbol;
    control.name=j==mdl::peakHz?"Peak frequency":j==mdl::irReady?"Impulse loaded":label;
    control.ranges.min=control.ranges.def=0;control.ranges.max=j==mdl::peakHz?24000:1;
    control.hints=kParameterIsOutput|kParameterIsHidden;
    return;
}
const auto& item=mdl::specs[j];
std::snprintf(symbol,sizeof symbol,"pulso_model_%s",item.symbol);
std::snprintf(label,sizeof label,"Pulso %s",item.label);
control.name=label;control.symbol=symbol;control.unit=item.unit;
control.ranges.min=item.low;control.ranges.def=item.initial;
control.ranges.max=j==mdl::restSlot?float(mdl::parts(o.kind)):item.high;
control.hints=kParameterIsAutomatable;
if(!mdl::applies(o.kind,j)||((j==mdl::routing||j==mdl::independentOut)&&!o.multi))control.hints=kParameterIsHidden;
if(mdl::toggle(j))control.hints|=kParameterIsBoolean;
if(j==mdl::restSlot||j==mdl::mode)control.hints|=kParameterIsInteger;
if(item.choices){
    control.hints|=kParameterIsInteger;
    unsigned n=1+unsigned(item.high);
    control.enumValues.count=n;control.enumValues.restrictedMode=true;
    auto* entries=new ParameterEnumerationValue[n];control.enumValues.values=entries;
    for(unsigned k=0;k<n;++k){entries[k].value=float(k);entries[k].label=item.choices[k];}
}
return;
