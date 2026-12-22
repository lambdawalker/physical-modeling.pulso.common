// SPDX-License-Identifier: MIT
// Shared by DPF and SDL. Handles only the new pages of StudioPanel.
    pm::model::Options options;
    bool expanded=false,loadIR=false,standalone=false;
    double phase=0;
    int sectionIndex=0;
    Rect modelButton()const{const auto launcher=button();return {launcher.x+93,launcher.y,106,26};}
    static constexpr const char* modelTabs[]={"Bodies","Contact","Player","Outputs","Inspect"};
    bool inspecting()const{return open&&expanded&&sectionIndex==4;}
    bool modelChange(unsigned i,float v){
        if(options.base<0||i<unsigned(options.base)||i>=unsigned(options.base+pm::model::count))return false;
        options.set(i-options.base,v);return true;
    }
    int knobField(int j)const{
        namespace md=pm::model;
        constexpr int lists[5][8]={
            {md::humidity,md::temperature,md::wear,md::grainAngle,md::thickness,md::tension,-1,-1},
            {md::mass,md::elasticity,md::diameter,md::angle,md::duration,md::rebound,-1,-1},
            {md::leftPower,md::rightPower,md::leftSpread,md::rightSpread,-1,-1,-1,-1},
            {-1,-1,-1,-1,-1,-1,-1,-1},
            {-1,-1,-1,-1,-1,-1,-1,-1}
        };
        if(j<0||j>=8)return -1;
        int k=lists[sectionIndex][j];
        if(k<0||!options.exposes(k))return -1;
        return k;
    }
    Dial modelDial(int j)const{
        int x=724+105*(j%4),y=267+(j/4)*113+(sectionIndex==2?50:0);
        return {{x-22,y-22,44,44},{x-44,y+24,88,22},{}};
    }
    // Rest position and load use surface coordinates, independent of the
    // next strike or an existing MIDI pressure/choke gesture.
    static constexpr Rect restArea{900,330,177,115};
    bool holdRest=false;
    template<class Write>
    void dragRest(int x,int y,Write write){
        auto v=[](int d,int n){return std::clamp(100.f*d/n,0.f,100.f);};
        write(options.base+pm::model::restX,v(x-restArea.x,restArea.w-1));
        write(options.base+pm::model::restY,v(y-restArea.y,restArea.h-1));
    }
    bool membraneMode()const{
        namespace md=pm::model;
        return options.kind==md::steel||options.kind==md::conga||(options.kind==md::bongo&&options.v[md::restSlot]<3);
    }
    // One approximate mode surface for both native and HTML Inspect views.
    // This illustrates a mode; it is not a measured reconstruction of the mesh.
    std::array<double,3> modePoint(double a,double b)const{
        namespace md=pm::model;
        int k=std::clamp(int(options.v[md::mode])-1,0,15);
        double x=b*2-1,y=a*2-1,z=0;
        if(membraneMode()){
            auto& radial=pm::dsp::modes[k%std::size(pm::dsp::modes)];
            double az=6.28318531*b;
            x=a*std::cos(az);y=a*std::sin(az);
            z=radial.shape[std::clamp(int(a*64),0,64)]*std::cos(radial.m*az+(k==2?1.5708:0));
        }else{
            z=std::cos((k%5+1)*3.14159*b)*std::cos((k/5+1)*3.14159*a);
            if(options.kind==md::bell)x*=.62+.38*a;
        }
        return {x,y,z};
    }
    template<class Write>
    void recordingPreset(const MicStrip& m,int j,Write write){
        if(j<0||j>2)return;
        constexpr float distance[]={8,90,38},el[]={16,76,24},az[]={0,18,-32};
        write(m.model,float((j==0?1:2)-m.first));
        write(m.cm,std::clamp(distance[j],m.minCm,m.maxCm));write(m.axis,j==0?6.f:18.f);
        write(local(m,fx::polarA),j==1?1.f:2.f);write(local(m,fx::azA),az[j]);
        write(local(m,fx::elA),el[j]);write(local(m,fx::backA),0.f);
        write(local(m,fx::muteA),0.f);write(local(m,fx::muteB),0.f);
        write(local(m,fx::polarB),j==2?2.f:0.f);
        if(j==2){write(local(m,fx::azB),54);write(local(m,fx::elB),62);write(local(m,fx::cmB),104);}
    }
    void plot(theme::Brush& g)const{
        using namespace theme;
        namespace md=pm::model;
        const auto& v=options.v;
        g.frame({672,194,420,110},well,7);
        if(options.enabled(md::analyzer)){
            char label[48];
            std::snprintf(label,sizeof label,"Peak  %.0f Hz",v[md::peakHz]);
            g.text(683,212,label,sand,tiny);
            for(int j=0;j<md::bands;j++){
                auto level=v[md::fields+j];
                int h=int(level*66);
                bool local=level>.12&&(j==0||level>v[md::fields+j-1])&&(j==md::bands-1||level>=v[md::fields+j+1]);
                g.fill({681+j*12,282-h,9,h+1},local?amber:teal,2);
            }
            g.text(683,298,"30 Hz",muted,tiny);g.text(866,298,"1 kHz",muted,tiny);g.text(1039,298,"20 kHz",muted,tiny);
        }
        if(!options.enabled(md::modes))return;
        bool disk=membraneMode();
        g.frame({672,314,420,174},well,7);
        g.text(684,334,disk?"MEMBRANE  /  SLOW MOTION":"BODY  /  APPROXIMATE MODE",sand,tiny);
        for(int j=0;j<=18;++j){
            int lx=0,ly=0;
            for(int i=0;i<=64;++i){
                auto point=modePoint(j/18.,double(i)/64.);
                double x=point[0],y=point[1],z=point[2];
                double dz=z*std::sin(phase);
                int px=int(882+130*x+42*y),py=int(411+42*y-12*x-21*dz);
                if(i)g.line(lx,ly,px,py,dz>=0?teal:amber,1.);
                lx=px;ly=py;
            }
        }
    }
    void drawModel(theme::Brush& g)const{
        namespace md=pm::model;
        using namespace theme;
        const auto& v=options.v;
        for(int i=0;i<5;++i)g.button(tab(i),modelTabs[i],sectionIndex==i);
        auto toggle=[&](int n,int i,int j,int y){
            if(options.exposes(j))g.button(cell(n,i,y),md::specs[j].label,v[j]!=0);
        };
        auto label=[&](int y,const char* text){g.center({672,y,420,22},text,sand,tiny);};
        if(sectionIndex==0){
            toggle(3,0,md::sources,155);toggle(3,1,md::matter,155);toggle(3,2,md::sympathy,155);
            toggle(3,0,md::persist,191);toggle(3,1,md::damper,191);
            if(md::applies(options.kind,md::damper)){
                char part[24];std::snprintf(part,sizeof part,"Part %d",int(v[md::restSlot]));
                g.button(cell(3,2,191),part);
                g.frame(restArea,well,7);
                int x=restArea.x+int((restArea.w-1)*.01*v[md::restX]);
                int y=restArea.y+int((restArea.h-1)*.01*v[md::restY]);
                g.line(restArea.x,y,restArea.x+restArea.w,y,edge);
                g.line(x,restArea.y,x,restArea.y+restArea.h,edge);
                g.fill({x-5,y-5,10,10},v[md::damper]?teal:muted,5);
                g.center({895,449,188,19},options.instrumentOwned?"AUXILIARY PAD   /   DRAG X & Y":"DAMPER   /   DRAG X & Y",sand,tiny);
                char t[32];std::snprintf(t,sizeof t,"Pressure   %.0f%%",v[md::pressure]);
                g.button({680,447,195,26},t,v[md::pressure]>0);
            }else{
                label(455,options.kind==md::grain?"Grain flight and shell grip follow each stroke.":"Grip and tool lift damp the ridge contacts.");
            }
        }else if(sectionIndex==1){
            toggle(2,0,md::contact,155);
            label(194,options.instrumentOwned?"Mallet properties are in the Mallet panel.":options.kind==md::grain?"EFFECTIVE GRAIN CONTACT":options.kind==md::ridge?"SCRAPER CONTACT":"IMPACT   /   EFFECTIVE CONTACT");
        }else if(sectionIndex==2){
            toggle(2,0,md::hands,155);toggle(2,1,md::alternate,155);
            toggle(2,0,md::human,190);toggle(2,1,md::profiles,190);
            g.button({678,231,408,32},md::styles[int(v[md::style])],v[md::profiles]!=0);
            if(md::applies(options.kind,md::hands)){
                for(int j=0;j<2;++j){
                    char t[32];std::snprintf(t,sizeof t,"%s   /   %s",j?"Right":"Left",md::touches[int(v[md::leftTouch+j])]);
                    g.button(cell(2,j,390),t,v[md::hands]!=0);
                }
            }
            label(444,"Click the style or touch to cycle through the choices.");
        }else if(sectionIndex==3){
            if(options.multi){
                toggle(2,0,md::independentOut,155);
                g.button(cell(2,1,155),md::routes[int(v[md::routing])],v[md::independentOut]!=0);
            }else label(158,"Stereo mix   /   Open the Multi edition for separate buses.");
            label(205,"RECORDING PRESETS   /   CURRENT STRIP");
            const char* presets[]={"Close","Overhead","Live stage"};
            for(int j=0;j<3;++j)g.button(cell(3,j,234),presets[j]);
            toggle(2,0,md::polar,281);toggle(2,1,md::customIR,281);
            if(!standalone)g.button(cell(2,0,325),"Import WAV");
            else g.center(cell(2,0,325),"Drop WAV on window",sand,tiny);
            char level[28];std::snprintf(level,sizeof level,"%s   %.0f%%",options.instrumentOwned?"Room level":"IR level",options.instrumentOwned?values.global[fx::impulse]:v[md::irLevel]);
            g.button(cell(2,1,325),level);
            label(366,v[md::irReady]?"Measured IR ready   /   Enable Custom IR to hear it.":"Choose a mono or stereo PCM or float WAV.");
            label(400,"The B pickup is active when its pattern is set in Mics.");
            label(427,"Click the route to cycle. Split modes keep a room pair.");
        }else{
            toggle(4,0,md::analyzer,155);toggle(4,1,md::modes,155);
            char labelText[24];std::snprintf(labelText,sizeof labelText,"Mode %d",int(v[md::mode]));
            g.button(cell(4,2,155),labelText);g.button(cell(4,3,155),"Next");
            plot(g);
        }
        for(int j=0;j<8;++j){
            int key=knobField(j);if(key<0)continue;
            auto d=modelDial(j);auto& k=md::specs[key];
            g.center({d.value.x,d.knob.y-21,88,20},k.label,paper,tiny);
            d.paint(g,input,options.base+key,v[key],k.low,k.high,{k.unit,key==md::duration?2:0},-1,amber);
        }
    }
    template<class Write>
    void modelClick(const MicStrip& m,int x,int y,Write write){
        namespace md=pm::model;
        auto hit=[&](int n,int j,int top){return cell(n,j,top).contains(x,y);};
        auto& v=options.v;
        auto cycle=[&](int key,int delta=1){
            if(!options.exposes(key))return;
            auto& s=md::specs[key];
            float max=key==md::restSlot?float(md::parts(options.kind)):s.high;
            float next=v[key]+delta;
            write(options.base+key,next>max?s.low:next<s.low?max:next);
        };
        auto slide=[&](int key){
            drag=options.base+key;turn={y,v[key]};low=0;high=100;
        };
        for(int i=0;i<5;i++)if(tab(i).contains(x,y)){sectionIndex=i;return;}
        if(sectionIndex==0){
            if(hit(3,0,155))cycle(md::sources);
            if(hit(3,1,155))cycle(md::matter);
            if(hit(3,2,155))cycle(md::sympathy);
            if(hit(3,0,191))cycle(md::persist);
            if(hit(3,1,191))cycle(md::damper);
            if(md::applies(options.kind,md::damper)){
                if(hit(3,2,191))cycle(md::restSlot);
                if(restArea.contains(x,y)){holdRest=true;dragRest(x,y,write);}
                if(Rect{680,447,195,26}.contains(x,y))slide(md::pressure);
            }
        }else if(sectionIndex==1){
            if(hit(2,0,155))cycle(md::contact);
        }else if(sectionIndex==2){
            if(hit(2,0,155))cycle(md::hands);
            if(hit(2,1,155))cycle(md::alternate);
            if(hit(2,0,190))cycle(md::human);
            if(hit(2,1,190))cycle(md::profiles);
            if(Rect{678,231,408,32}.contains(x,y))cycle(md::style);
            for(int j=0;j<2;++j)if(hit(2,j,390))cycle(md::leftTouch+j);
        }else if(sectionIndex==3){
            if(options.multi&&hit(2,0,155))cycle(md::independentOut);
            if(options.multi&&hit(2,1,155))cycle(md::routing);
            for(int j=0;j<3;++j)if(hit(3,j,234))recordingPreset(m,j,write);
            if(hit(2,0,281))cycle(md::polar);
            if(hit(2,1,281))cycle(md::customIR);
            if(!standalone&&hit(2,0,325))loadIR=true;
            if(hit(2,1,325)){if(options.instrumentOwned){drag=global(fx::impulse);turn={y,values.global[fx::impulse]};low=0;high=100;}else slide(md::irLevel);}
        }else{
            if(hit(4,0,155))cycle(md::analyzer);
            if(hit(4,1,155))cycle(md::modes);
            if(hit(4,2,155))cycle(md::mode,-1);
            if(hit(4,3,155))cycle(md::mode);
        }
        for(int j=0;j<8;++j){
            int key=knobField(j);if(key<0)continue;
            auto d=modelDial(j);if(!d.contains(x,y))continue;
            auto& s=md::specs[key];low=s.low;high=s.high;
            if(!d.start(input,options.base+key,x,y,{s.unit,key==md::duration?2:0})){
                drag=options.base+key;turn={y,v[key]};
            }
            break;
        }
    }
