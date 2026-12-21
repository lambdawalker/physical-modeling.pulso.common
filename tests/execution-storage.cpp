// SPDX-License-Identifier: MIT
#include <pm/play/standalone.hpp>
#include <cassert>
#include <chrono>
#include <map>
using Legacy=pm::play::Library<pm::play::Surco,10>;
constexpr int first=Legacy::end+30,end=first+3;
int main(){
 auto folder=std::filesystem::temp_directory_path()/("pulso-execution-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directory(folder);
 auto clean=[](int id,float value){return std::clamp(value,0.f,id==first?1.f:100.f);};
 auto path=folder.string();
 pm::play::LocalExecution<Legacy,first,end> state;
 std::map<int,float> data;int writes=0;auto write=[&](int id,float value){data[id]=value;writes++;};auto read=[&](int id){return data[id];};
 assert(state.load(path.c_str(),write,clean));assert(writes==0);
 data[first]=1;data[first+1]=.25;data[first+2]=99;assert(state.save(read,clean));
 data.clear();assert(state.load(path.c_str(),write,clean));assert(data[first]==1&&data[first+1]==.25&&data[first+2]==99);assert(writes==Legacy::end-Legacy::first+3);
 data[first+2]=55;assert(state.save(read,clean));data.clear();assert(state.load(path.c_str(),write,clean));assert(data[first+2]==55);
 // Reject a corrupt suffix without writing any prefix or overwriting the file.
 {std::ofstream out(folder/"execution-v2.txt",std::ios::app);out<<"junk";}
 int before=writes;assert(!state.load(path.c_str(),write,clean));assert(writes==before&&state.file.empty());assert(!state.save(read,clean));
 std::filesystem::remove(folder/"execution-v2.txt");
 {std::ofstream out(folder/"execution-v1.txt");for(int id=Legacy::first;id<Legacy::end;id++)out<<(id==Legacy::first?2:0)<<'\n';}
 data.clear();assert(state.load(path.c_str(),write,clean));assert(data[Legacy::first]==2&&data.find(first)==data.end());assert(state.save(read,clean));assert(std::filesystem::exists(folder/"execution-v2.txt"));
 // Test mode never accesses the old destination after a previous load.
 assert(state.load(nullptr,write,clean));assert(state.file.empty());assert(state.save(read,clean));
 std::filesystem::remove_all(folder);
}
