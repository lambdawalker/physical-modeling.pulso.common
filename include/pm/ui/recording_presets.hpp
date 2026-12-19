// SPDX-License-Identifier: MIT
#pragma once
#include "../dsp/studio.hpp"
#include "storage.hpp"
#include <cmath>

namespace pm::ui {
namespace fx=pm::dsp::studio;
struct RecordingPreset {
    enum Section {all,mics,inserts,room};
    static constexpr const char* names[]={"All","Mics","Inserts","Space"};
    static constexpr int globals=int(fx::microphone)+int(fx::globalCount);
    static constexpr int size=globals+3+int(fx::localCount);
    float data[size]{};
    bool valid=false;
    static bool include(int i,int section){
        if(section==all)return true;
        if(i>=globals)return section==mics;
        if(i==fx::bypass)return false;
        if(i<fx::microphone)return section==(i>=fx::reverb?room:inserts);
        int j=i-fx::microphone;
        return section==(j==fx::syncNote||j==fx::space||j==fx::early||j==fx::impulse?room:inserts);
    }
    // One bank shared by DPF and SDL, with a separate namespace per section.
    // Text is versioned and bounded. Disk access only runs on an editor click.
    bool file(int section,int number,bool saving){
#ifdef _WIN32
        auto home=std::getenv("USERPROFILE");
#else
        auto home=std::getenv("HOME");
#endif
        if(!home||!*home)return false;
        char path[1024];
        int len=std::snprintf(path,sizeof path,"%s/.pulso-recording-v1-%d-%d.txt",home,section,number);
        if(len<0||len>=int(sizeof path))return false;
        std::FILE* stream=std::fopen(path,saving?"w":"r");
        if(!stream)return false;
        bool ok=true;
        if(saving){
            for(float x:data)if(std::fprintf(stream,"%.9g\n",x)<0){ok=false;break;}
        }else{
            for(float& x:data)if(std::fscanf(stream,"%f",&x)!=1||!std::isfinite(x)){ok=false;break;}
        }
        valid=std::fclose(stream)==0&&ok;
        return valid;
    }
};
} // namespace pm::ui
