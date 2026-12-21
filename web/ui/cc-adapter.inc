// SPDX-License-Identifier: MIT
// Included inside each browser Editor: reuse native route display and entry.
// Desktop adapters and parameter/state formats are unchanged.
int browserCC(unsigned index) override {
    const int i=int(index);
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI)
    if(index>=parameterCount || meter(i))return -2;
    if(!Depths::depth(i) && learnTarget((learnKey(i)+1)*128)!=i)return -2;
    const int selected=wk.bell;
    if(slotOf(i)>=0)wk.bell=slotOf(i);
    else if(i>=gestureStart&&i<total)wk.bell=(i-gestureStart)/gestureFields;
    int cc=wk.controller(i);wk.bell=selected;return cc;
#elif defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
    if(index>=total || mapTarget((i+1)*128)!=i)return -2;
    const int selected=wk.current;
    if(slotOf(i)>=0)wk.current=slotOf(i);
    int cc=wk.controller(i);wk.current=selected;return cc;
#elif defined(CHISPA_PORTABLE_UI)
    if(index>=total || !(i<Body || Depths::depth(i)))return -2;
    return panel.depthCC(i);
#elif defined(SEMILLA_PORTABLE_UI)
    if(index>=total || !(isDepth(i)||std::find(std::begin(dials),std::end(dials),i)!=std::end(dials)))return -2;
    return panel.assignedCC(i);
#elif defined(SURCO_PORTABLE_UI)
    if(index>=total || !(Depths::depth(i)||std::find(assignable.begin(),assignable.end(),i)!=assignable.end()))return -2;
    return panel.depthCC(i);
#endif
}
void browserAssignCC(unsigned i,int cc) override {
    if(cc < -1 || cc>119 || browserCC(i)==-2)return;
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI)
    wk.assign(i,cc,[this](int id,float value){commit(id,value);});
#elif defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
    wk.assign(i,cc,[this](int id,float value){write(id,value);});
#else
    // Native Entry owns reset semantics and the panel owns collision handling.
    panel.input.begin(i,pm::ui::Entry::Controller);
    auto key=[&](unsigned c){panel.type(c,[this](int id,float value){write(id,value);});};
    if(cc<0)key(127);
    else {char text[4];std::snprintf(text,sizeof text,"%d",cc);for(char* c=text;*c;++c)key(*c);key(13);}
#endif
    repaint();
}
#include "piano-adapter.inc"
