// SPDX-License-Identifier: MIT
// DPF parameter setup, included inside initParameter after existing IDs.
const auto& spec=pm::dsp::studio::specs[field];
control.name=spec.name;control.symbol=spec.symbol;control.unit=spec.unit;
control.hints=kParameterIsAutomatable;
control.ranges.min=spec.lo;control.ranges.max=spec.hi;control.ranges.def=spec.initial;
if(field==pm::dsp::studio::bypass)control.hints|=kParameterIsBoolean;
if(field==pm::dsp::studio::microphone){
    control.hints|=kParameterIsInteger;
    control.enumValues.count=4;control.enumValues.restrictedMode=true;
    auto* items=new ParameterEnumerationValue[4];control.enumValues.values=items;
    for(unsigned m=0;m<4;m++){
        items[m].value=float(m);items[m].label=pm::dsp::studio::models[m];
    }
}
