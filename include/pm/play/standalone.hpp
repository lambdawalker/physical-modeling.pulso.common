// SPDX-License-Identifier: MIT
#pragma once
#include "execution.hpp"
#include <filesystem>
#include <fstream>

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
}
