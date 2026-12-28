#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

// Convert short 16-bit PCM notification files into one audio format. This
// makes it possible to mix two simultaneous reminders and set per-app volume.
namespace chime {
using Bytes = std::vector<unsigned char>;
using Samples = std::vector<std::int16_t>;
constexpr unsigned rate=44100;
inline unsigned read16(const unsigned char* b){return b[0]|(unsigned(b[1])<<8);}
inline unsigned read32(const unsigned char* b){return read16(b)|(read16(b+2)<<16);}
inline Samples decode(const unsigned char* b,size_t n){
    if(!b || n<44 || n>1048576 || std::memcmp(b,"RIFF",4) || std::memcmp(b+8,"WAVE",4))return {};
    unsigned channels=0,hz=0;
    for(size_t p=12;p+8<=n;){
        auto head=b+p;
        size_t len=read32(head+4);
        p+=8;
        if(len>n-p)return {};
        if(!std::memcmp(head,"fmt ",4)){
            if(len<16 || read16(b+p)!=1 || read16(b+p+14)!=16)return {};
            channels=read16(b+p+2);hz=read32(b+p+4);
            if((channels!=1&&channels!=2) || hz<8000 || hz>48000)return {};
        }else if(!std::memcmp(head,"data",4) && channels){
            unsigned frames=unsigned(len)/(channels*2);
            if(!frames || frames>hz*5 || len%(channels*2))return {};
            Samples out(std::uint64_t(frames)*rate/hz);
            for(size_t i=0;i<out.size();++i){
                auto v=b+p+(i*hz/rate)*channels*2;
                int sample=std::int16_t(read16(v));
                if(channels==2)sample=(sample+std::int16_t(read16(v+2)))/2;
                out[i]=std::int16_t(sample);
            }
            return out;
        }
        p+=len+(len&1);
    }
    return {};
}
inline Bytes mix(const Samples& a,const Samples& b,int volume){
    const bool pair=!a.empty()&&!b.empty();
    size_t offset=pair?rate/5:0;
    size_t frames=std::max(a.size(),b.size()+offset);
    if(!frames)return {};
    Bytes wave(44+frames*2);
    auto put=[&](size_t p,unsigned value,size_t count=4){
        for(size_t i=0;i<count;++i)wave[p+i]=static_cast<unsigned char>(value>>(8*i));
    };
    std::memcpy(wave.data(),"RIFF",4);put(4,unsigned(wave.size()-8));
    std::memcpy(wave.data()+8,"WAVEfmt ",8);put(16,16);put(20,1,2);put(22,1,2);
    put(24,rate);put(28,2*rate);put(32,2,2);put(34,16,2);
    std::memcpy(wave.data()+36,"data",4);put(40,unsigned(frames*2));
    for(size_t i=0;i<frames;++i){
        int value=i<a.size()?a[i]:0;
        if(i>=offset && i-offset<b.size())value+=b[i-offset];
        put(44+i*2,unsigned(std::clamp(value*volume/(pair?135:100),-32768,32767)),2);
    }
    return wave;
}
}
