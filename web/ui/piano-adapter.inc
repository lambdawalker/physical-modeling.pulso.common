// SPDX-License-Identifier: MIT
// Included in the browser Editor, beside the CC adapter.
void browserPiano() override {
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI) || defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
    auto& panel=wk;
    const int selected=
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI)
        wk.bell;
#else
        wk.current;
#endif
#else
    const int selected=panel.selected;
#endif
    auto book=panel.book();
    for(int n=0;n<128;++n){
        auto label=panel.pianoLabel(n);
        char code[16]{};
        auto route=book.route(label.midi);
        if(route.assigned()){
            label.part=route.part;label.unused=label.phrase=false;label.chosen=label.part==selected;
            if(label.shortcut=='+')label.shortcut=0;
            std::snprintf(code,sizeof code,"%02d",route.index+1);label.stroke=code;
        }else if(route.silent()){label.unused=true;label.part=-1;label.stroke=nullptr;label.shortcut=0;}
        int flags=label.phrase|(label.unused<<1)|(label.lit<<2)|(label.chosen<<3);
        EM_ASM({Module.onPiano($0,$1,$2,$3,$4,$5,UTF8ToString($6));},
            n,label.midi,int(label.shortcut),label.part,pm::ui::partColor(label.part),flags,label.stroke?label.stroke:"");
    }
}
bool browserPianoSelect(unsigned note) override {
    if(note>=128)return false;
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI) || defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
    auto& panel=wk;
#endif
    auto label=panel.pianoLabel(note);auto route=panel.book().route(label.midi);
    if(route.silent())return false;
    if(label.unused&&!route.assigned()){
        if(label.shortcut!='+')return false;
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI)
        commit(slotsId,label.part+1);
#elif defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
        write(slotsId,label.part+1);
#else
        return false;
#endif
    }
    int part=route.assigned()?route.part:label.part;
    if(part>=0){
#if defined(FOUNDRY_PORTABLE_UI) || defined(MADERA_PORTABLE_UI)
        wk.bell=part;wk.clampSelection();values=wk.values();active=-1;preview();
#elif defined(CUERO_PORTABLE_UI) || defined(DUETO_PORTABLE_UI)
        wk.select(part);
#else
        panel.selected=part;panel.dirty=true;
#endif
    }
    repaint();return true;
}
