// SPDX-License-Identifier: MIT
#pragma once
#include "execution.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <vector>

namespace pm::play {
// Used by the three instruments without a numbered kit library. Never do
// file I/O on the audio thread. Test mode neither loads nor saves settings.
template<class Library>struct LocalMap {
    std::filesystem::path file;
    std::array<int,Library::end-Library::first> original{};
    template<class Write>void load(const char* folder,Write write){
        if(!folder)return;
        file=std::filesystem::path(folder)/"execution-v1.txt";
        std::ifstream in(file);
        if(!in)return;
        auto staged=original;
        for(int i=0;i<int(staged.size());i++){
            if(!(in>>staged[i])||staged[i]<0||staged[i]>Book::limit(i)){
                file.clear();return;
            }
        }
        original=staged;
        for(int i=0;i<int(original.size());i++)write(Library::first+i,float(original[i]));
    }
    bool save(Book b)const{
        if(file.empty())return true;
        if(std::equal(original.begin(),original.end(),b.data))return true;
        auto temporary=file;temporary+=".tmp";
        std::ofstream out(temporary);
        if(!out)return false;
        for(int i=0;i<int(original.size());i++)out<<int(b.data[i])<<'\n';
        out.close();
        if(!out)return false;
        std::error_code error;
        std::filesystem::rename(temporary,file,error);
        return !error;
    }
};
// Canonical physical executions plus legacy input needed for lossless migration.
// load() stages the entire document and never partly mutates a running session.
// The clean callback receives absolute canonical host IDs. Save reads absolute
// IDs too; callers can bridge atomics, a Book, or a UI parameter snapshot.
template<class Legacy,int First,int End>struct LocalExecution {
    static_assert(First>=Legacy::end&&End>First);
    static constexpr int legacySize=Legacy::end-Legacy::first,canonicalSize=End-First;
    std::filesystem::path file;
    mutable std::vector<float> original;
    bool rejected=false;
    static int id(int index){return index<legacySize?Legacy::first+index:First+index-legacySize;}
    template<class Clean>static bool valid(int index,float value,Clean clean){
        return std::isfinite(value)&&value==(index<legacySize?Legacy::clean(id(index),value):clean(id(index),value));
    }
    template<class Write,class Clean>bool load(const char* folder,Write write,Clean clean){
        file.clear();original.clear();rejected=false;if(!folder)return true;
        file=std::filesystem::path(folder)/"execution-v2.txt";
        std::error_code error;bool exists=std::filesystem::exists(file,error);
        if(error){file.clear();rejected=true;return false;}
        std::ifstream in(exists?file:std::filesystem::path(folder)/"execution-v1.txt");
        if(!in){if(exists){file.clear();rejected=true;return false;}return true;}
        int count=legacySize;
        if(exists){std::string version;int oldCount=0,newCount=0;if(!(in>>version>>oldCount>>newCount)||version!="pulso-execution-v2"||oldCount!=legacySize||newCount!=canonicalSize){file.clear();rejected=true;return false;}count+=canonicalSize;}
        std::vector<float> staged(count);
        for(int i=0;i<count;i++)if(!(in>>staged[i])||!valid(i,staged[i],clean)){file.clear();rejected=true;return false;}
        in>>std::ws;if(in.peek()!=std::char_traits<char>::eof()){file.clear();rejected=true;return false;}
        for(int i=0;i<count;i++)write(id(i),staged[i]);
        if(exists)original=std::move(staged);
        return true;
    }
    template<class Read,class Clean>bool save(Read read,Clean clean)const{
        if(file.empty())return !rejected;
        std::vector<float> staged(legacySize+canonicalSize);
        for(int i=0;i<int(staged.size());i++){staged[i]=read(id(i));if(!valid(i,staged[i],clean))return false;}
        if(staged==original)return true;
        auto temporary=file;temporary+=".tmp";std::ofstream out(temporary,std::ios::trunc);
        if(!out)return false;
        out<<"pulso-execution-v2 "<<legacySize<<' '<<canonicalSize<<'\n'<<std::setprecision(std::numeric_limits<float>::max_digits10);
        for(float value:staged)out<<value<<'\n';
        out.close();
        if(!out){std::error_code ignored;std::filesystem::remove(temporary,ignored);return false;}
        std::error_code error;std::filesystem::rename(temporary,file,error);
        if(error){std::error_code ignored;std::filesystem::remove(temporary,ignored);return false;}
        original=std::move(staged);return true;
    }
};
}
