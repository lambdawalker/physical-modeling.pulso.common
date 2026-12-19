// SPDX-License-Identifier: MIT
// Included in the DPF adapter. Store the map in the session, not in a
// process-wide file. Integers up to 24 bits are exact in the host float.
if(i>=Executions::first){
    char text[64];
    std::snprintf(text,sizeof text,"Execution data %u",unsigned(i-Executions::first));
    executionParam.name=text;
    std::snprintf(text,sizeof text,"execution_%u",unsigned(i-Executions::first));
    executionParam.symbol=text;
    executionParam.hints=kParameterIsInteger|kParameterIsHidden;
    executionParam.ranges.min=0;executionParam.ranges.max=float(Executions::high(i));executionParam.ranges.def=0;
    return;
}
