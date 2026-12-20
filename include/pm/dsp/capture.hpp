// SPDX-License-Identifier: MIT
#pragma once
#include "modelling.hpp"
#include <atomic>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace pm::model {
using Complex=std::complex<float>;
template<unsigned N>
struct Transform {
    static_assert(!(N&(N-1)));
    std::array<Complex,N/2> roots{};
    using Block=std::array<Complex,N>;
    Transform(){
        for(unsigned i=0;i<N/2;++i)roots[i]=std::polar(1.f,float(-2*std::numbers::pi*i/N));
    }
    void run(Block& x,bool inverse=false)const{
        for(unsigned i=1,j=0;i<N;++i){
            unsigned bit=N/2;
            while(j&bit){j^=bit;bit>>=1;}
            j^=bit;
            if(i<j)std::swap(x[i],x[j]);
        }
        for(unsigned m=1;m<N;m*=2)for(unsigned p=0;p<N;p+=2*m)
            for(unsigned i=0;i<m;++i){
                auto w=roots[i*N/(2*m)];
                auto b=x[p+i+m]*(inverse?std::conj(w):w),a=x[p+i];
                x[p+i]=a+b;x[p+i+m]=a-b;
            }
        if(inverse)for(auto& z:x)z/=float(N);
    }
};
struct Spectrum {
    static constexpr unsigned N=2048;
    Transform<N> fft;
    std::array<float,N> window{};
    Transform<N>::Block data{};
    unsigned fill=0;
    Spectrum(){for(unsigned j=0;j<N;++j)window[j]=float(.5-.5*std::cos(2*std::numbers::pi*j/N));}
    void push(double x,double sr,Options& o){
        if(!o.enabled(analyzer)){fill=0;return;}
        data[fill]=float(x)*window[fill];
        if(++fill<N)return;
        fill=0;fft.run(data);
        double best=1e-8;
        int peak=0;
        for(int k=0;k<bands;++k)o.v[fields+k]*=.86f;
        for(unsigned k=1;k<N/2;++k){
            double f=sr*k/N;
            if(f<30||f>20000)continue;
            double power=std::norm(data[k])*(16./(N*N));
            int band=std::clamp(int(std::log2(f/30)*3.4),0,int(bands)-1);
            auto& v=o.v[fields+band];
            v=std::max(v,float(std::clamp(1+std::log10(power+1.e-16)/8.,0.,1.)));
            if(power>best){peak=k;best=power;}
        }
        o.v[peakHz]=float(sr*peak/N);
    }
};

// Uniform partition convolution, wet return only. File decoding, resampling,
// all allocations and destruction happen on the state-loading side.
class ImportedIR {
    static constexpr int hop=512,N=2*hop;
    using Block=Transform<N>::Block;
    struct Part {Block input{},left{},right{};};
    struct Filter {
        std::vector<Part> parts;
        double rate=0;
        unsigned pos=0,valid=0,frame=0;
        Block l{},r{},in{};
        float tailL[hop]{},tailR[hop]{};
        void reset(){pos=valid=frame=0;}
    };
    Transform<N> fft;
    Filter buffers[3];
    int reader=0,writer=1;
    std::atomic<int> middle{2};
    bool enabled=false;
    double wet=0,target=0;
    static unsigned le(const unsigned char* p,int n){
        unsigned x=0;
        while(n)x=(x<<8)+p[--n];
        return x;
    }
    bool decode(Filter& h,const char* path,double sr){
        if(!path||!*path||!(sr>=8000&&sr<=768000))return false;
        std::unique_ptr<FILE,int(*)(FILE*)> file(std::fopen(path,"rb"),std::fclose);
        if(!file)return false;
        auto f=file.get();
        unsigned char b[16];
        if(std::fread(b,1,12,f)!=12||std::memcmp(b,"RIFF",4)||std::memcmp(b+8,"WAVE",4))return false;
        unsigned format=0,ch=0,bytes=0,rate=0,len=0;
        for(int i=0;i<128;++i){
            if(std::fread(b,1,8,f)!=8)return false;
            len=le(b+4,4);
            if(len>128u*1024*1024)return false;
            if(!std::memcmp(b,"data",4))break;
            unsigned skip=len+(len&1);
            if(!std::memcmp(b,"fmt ",4)){
                if(len<16||std::fread(b,1,16,f)!=16)return false;
                format=le(b,2);ch=le(b+2,2);rate=le(b+4,4);
                unsigned bits=le(b+14,2);
                if(bits!=16&&bits!=24&&bits!=32)return false;
                bytes=bits/8;skip-=16;
            }
            len=0;
            if(std::fseek(f,skip,SEEK_CUR))return false;
        }
        if(!len||!bytes||ch<1||ch>2||rate<8000||rate>384000||
            (format!=1&&!(format==3&&bytes==4)))return false;
        const auto frames=std::min(len/(ch*bytes),rate*4);
        if(!frames)return false;
        std::vector<unsigned char> raw(frames*ch*bytes);
        if(std::fread(raw.data(),1,raw.size(),f)!=raw.size())return false;
        auto sample=[&](unsigned i,unsigned side){
            auto x=le(raw.data()+(i*ch+side%ch)*bytes,bytes);
            if(format==3){
                float v;std::memcpy(&v,&x,4);
                return std::isfinite(v)?std::clamp(v,-4.f,4.f):0.f;
            }
            return float(int32_t(x<<(32-bytes*8))*(1./2147483648.));
        };
        unsigned n=std::min(196608u,unsigned(std::ceil(frames*sr/rate)));
        h.rate=sr;h.parts.resize((n+hop-1)/hop);
        double power=0;
        for(unsigned i=0;i<n;++i){
            double at=double(i)*rate/sr;
            unsigned j=std::min(frames-1,unsigned(at));
            for(unsigned c=0;c<2;++c){
                float v=std::lerp(sample(j,c),sample(std::min(j+1,frames-1),c),float(at-j));
                power+=v*v;
                auto& p=h.parts[i/hop];(c?p.right:p.left)[i%hop]=v;
            }
        }
        if(power<1e-12)return false;
        auto gain=float(std::sqrt(2/power));
        for(auto& p:h.parts)for(auto* x:{&p.left,&p.right}){
            for(auto& z:*x)z*=gain;
            fft.run(*x);
        }
        return true;
    }
public:
    bool load(const char* path,double sr){
        auto& h=buffers[writer];h.parts.clear();h.reset();
        bool ok=decode(h,path,sr);
        if(!ok)h.parts.clear();
        writer=middle.exchange(writer|4,std::memory_order_acq_rel)&3;
        return ok;
    }
    void reset(){buffers[reader].reset();wet=0;}
    void begin(Options& o,double sr,bool bypassed,double roomLevel=-1){
        if(middle.load(std::memory_order_acquire)&4){
            reader=middle.exchange(reader,std::memory_order_acq_rel)&3;reset();
        }
        auto& h=buffers[reader];
        o.v[irReady]=!h.parts.empty()&&h.rate==sr;
        enabled=o.v[irReady]&&o.enabled(customIR)&&!bypassed;
        target=enabled?.01*(roomLevel>=0?std::clamp(roomLevel,0.,100.):o.v[irLevel]):0;
        if(!o.v[irReady])reset();
    }
    void add(double x,double& l,double& r){
        auto& h=buffers[reader];
        if(!enabled&&wet<1.e-6){if(h.valid||h.frame)reset();return;}
        wet+=.004*(target-wet);
        auto i=h.frame;
        if(h.valid){
            l+=wet*(h.l[i].real()+h.tailL[i]);
            r+=wet*(h.r[i].real()+h.tailR[i]);
        }
        h.tailL[i]=h.valid?h.l[hop+i].real():0;
        h.tailR[i]=h.valid?h.r[hop+i].real():0;
        h.in[i]=float(x);
        if(++h.frame!=hop)return;
        h.frame=0;
        auto& p=h.parts;
        p[h.pos].input=h.in;fft.run(p[h.pos].input);
        h.l.fill({});h.r.fill({});
        h.valid=std::min(h.valid+1,unsigned(p.size()));
        for(unsigned j=0;j<h.valid;++j){
            auto& v=p[(h.pos+p.size()-j)%p.size()].input;
            for(int k=0;k<N;++k){h.l[k]+=v[k]*p[j].left[k];h.r[k]+=v[k]*p[j].right[k];}
        }
        fft.run(h.l,true);fft.run(h.r,true);h.pos=(h.pos+1)%p.size();
    }
};
} // namespace pm::model
