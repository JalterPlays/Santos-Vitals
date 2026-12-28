#include "chime.hpp"
#include <cassert>
int main(){
    using namespace chime;
    Samples src{2000,-4000,32000,-32000};
    auto wav=mix(src,{},50);
    assert(decode(wav.data(),wav.size())==Samples({1000,-2000,16000,-16000}));
    auto both=mix(src,src,100);
    auto pair=decode(both.data(),both.size());
    assert(pair.size()==rate/5+4 && pair[rate/5]==pair[0]);
    assert(decode(wav.data(),wav.size()-1).empty());
    wav[34]=8;assert(decode(wav.data(),wav.size()).empty());
    wav[34]=16;wav[42]=255;assert(decode(wav.data(),wav.size()).empty());
    assert(decode(nullptr,0).empty());
}
