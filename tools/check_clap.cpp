// SPDX-License-Identifier: MIT
// Minimal real CLAP host: discovery, ports, MIDI render and state recall.
#include <clap/entry.h>
#include <clap/plugin-factory.h>
#include <clap/ext/audio-ports.h>
#include <clap/ext/params.h>
#include <clap/ext/state.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
struct Events {
    std::vector<const clap_event_header_t*> values;
    clap_input_events_t input{this,[](const clap_input_events_t* e){return uint32_t(static_cast<Events*>(e->ctx)->values.size());},
        [](const clap_input_events_t* e,uint32_t i){return static_cast<Events*>(e->ctx)->values.at(i);}};
};
int main(int argc,char** argv){
    assert(argc>=2);
#ifdef _WIN32
    auto lib=LoadLibraryA(argv[1]);assert(lib);
    auto entry=reinterpret_cast<const clap_plugin_entry_t*>(GetProcAddress(lib,"clap_entry"));
#else
    auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!lib){std::cerr<<dlerror()<<'\n';return 1;}
    auto entry=static_cast<const clap_plugin_entry_t*>(dlsym(lib,"clap_entry"));
#endif
    assert(entry&&entry->init(argv[1]));
    auto factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    assert(factory&&factory->get_plugin_count(factory)==1);
    auto descriptor=factory->get_plugin_descriptor(factory,0);assert(descriptor&&descriptor->id&&descriptor->name);
    clap_host_t host{CLAP_VERSION,nullptr,"Pulso verification","Pulso","https://github.com/lambdawalker/physical-modeling.pulso","1",[](const clap_host_t*,const char*)->const void*{return nullptr;},[](const clap_host_t*){},[](const clap_host_t*){},[](const clap_host_t*){}};
    auto plugin=factory->create_plugin(factory,&host,descriptor->id);assert(plugin&&plugin->init(plugin));
    auto ports=static_cast<const clap_plugin_audio_ports_t*>(plugin->get_extension(plugin,CLAP_EXT_AUDIO_PORTS));
    auto params=static_cast<const clap_plugin_params_t*>(plugin->get_extension(plugin,CLAP_EXT_PARAMS));
    auto state=static_cast<const clap_plugin_state_t*>(plugin->get_extension(plugin,CLAP_EXT_STATE));
    assert(ports&&params&&state&&ports->count(plugin,true)==0);
    const unsigned n=ports->count(plugin,false);assert(n>0);
    std::vector<clap_audio_buffer_t> buses(n);
    std::vector<std::vector<std::vector<float>>> audio(n);
    std::vector<std::vector<float*>> pointers(n);
    unsigned channels=0;
    for(unsigned i=0;i<n;i++){
        clap_audio_port_info_t info{};assert(ports->get(plugin,i,false,&info));assert(info.channel_count>0);
        channels+=info.channel_count;audio[i].resize(info.channel_count,std::vector<float>(128));
        for(auto& channel:audio[i])pointers[i].push_back(channel.data());
        buses[i].data32=pointers[i].data();buses[i].channel_count=info.channel_count;
    }
    if(argc>3)assert(channels==unsigned(std::stoi(argv[3])));
    std::vector<char> saved;clap_ostream_t output{&saved,[](const clap_ostream_t* s,const void* b,uint64_t size)->int64_t{auto& v=*static_cast<std::vector<char>*>(s->ctx);auto p=static_cast<const char*>(b);v.insert(v.end(),p,p+size);return size;}};
    assert(state->save(plugin,&output)&&!saved.empty());
    clap_param_info_t parameter{};bool found=false;
    for(unsigned i=0;i<params->count(plugin);i++){assert(params->get_info(plugin,i,&parameter));if(!(parameter.flags&(CLAP_PARAM_IS_READONLY|CLAP_PARAM_IS_HIDDEN))&&parameter.min_value<parameter.max_value){found=true;break;}}
    assert(found);double original;assert(params->get_value(plugin,parameter.id,&original));
    clap_event_param_value_t update{};update.header={sizeof(update),0,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_PARAM_VALUE,0};update.param_id=parameter.id;update.cookie=parameter.cookie;update.note_id=-1;update.port_index=update.channel=update.key=-1;update.value=original==parameter.min_value?parameter.max_value:parameter.min_value;
    Events events;events.values={&update.header};clap_output_events_t outgoing{nullptr,[](const clap_output_events_t*,const clap_event_header_t*){return true;}};
    params->flush(plugin,&events.input,&outgoing);double value;assert(params->get_value(plugin,parameter.id,&value)&&value==update.value);
    struct Reader{const std::vector<char>& data;size_t offset=0;} reader{saved};
    clap_istream_t input{&reader,[](const clap_istream_t* s,void* b,uint64_t size)->int64_t{auto& r=*static_cast<Reader*>(s->ctx);size=std::min<uint64_t>(size,r.data.size()-r.offset);std::memcpy(b,r.data.data()+r.offset,size);r.offset+=size;return size;}};
    assert(state->load(plugin,&input));assert(params->get_value(plugin,parameter.id,&value)&&value==original);
    assert(plugin->activate(plugin,48000,1,128)&&plugin->start_processing(plugin));
    clap_event_midi_t note{};note.header={sizeof(note),32,CLAP_CORE_EVENT_SPACE_ID,CLAP_EVENT_MIDI,0};note.data[0]=144;note.data[1]=argc>2?std::stoi(argv[2]):60;note.data[2]=110;
    events.values={&note.header};clap_process_t process{};process.frames_count=128;process.audio_outputs=buses.data();process.audio_outputs_count=n;process.in_events=&events.input;process.out_events=&outgoing;
    double peak=0;
    for(unsigned block=0;block<200;block++){
        process.steady_time=block*128;assert(plugin->process(plugin,&process)!=CLAP_PROCESS_ERROR);
        for(auto& bus:audio)for(auto& channel:bus)for(float sample:channel){assert(std::isfinite(sample));peak=std::max(peak,double(std::abs(sample)));}
        events.values.clear();
    }
    assert(peak>1e-6);plugin->stop_processing(plugin);plugin->deactivate(plugin);plugin->destroy(plugin);entry->deinit();
    std::cout<<descriptor->id<<": "<<channels<<" channels; state recall and MIDI audio OK; peak="<<peak<<'\n';
#ifdef _WIN32
    FreeLibrary(lib);
#else
    dlclose(lib);
#endif
}
