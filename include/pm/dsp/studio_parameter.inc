// SPDX-License-Identifier: MIT
// DPF parameter setup, included inside initParameter after existing IDs.
// Appended after all pre-existing controls, including model and distance.
if(field>=fxCount){
    namespace rec=pm::dsp::studio;
    unsigned id=field-fxCount;
    bool local=id>=rec::globalCount;
    unsigned key=local?id-rec::globalCount:0;
    const auto& item=local?rec::strip[key%rec::localCount]:rec::extra[id];
    char label[80],code[80];
    if(local){
        unsigned number=1+key/rec::localCount;
        std::snprintf(label,sizeof label,"Pickup %u %s",number,item.name);
        std::snprintf(code,sizeof code,"pickup_%u_%s",number,item.symbol);
    }else{
        std::snprintf(label,sizeof label,"Studio %s",item.name);
        std::snprintf(code,sizeof code,"record_%s",item.symbol);
    }
    control.name=label;control.symbol=code;control.unit=item.unit;
    control.hints=kParameterIsAutomatable;
    if(item.toggle)control.hints|=kParameterIsBoolean;
    control.ranges.min=item.lo;control.ranges.max=item.hi;control.ranges.def=item.initial;
    if(item.choices){
        control.hints|=kParameterIsInteger;
        unsigned n=1+unsigned(item.hi);
        control.enumValues.count=n;control.enumValues.restrictedMode=true;
        auto* options=new ParameterEnumerationValue[n];control.enumValues.values=options;
        for(unsigned j=0;j<n;j++){
            options[j].value=float(j);options[j].label=item.choices[j];
        }
    }
    return;
}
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
