#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Cipher5200/Core.hpp"
#include <cassert>
#include <algorithm>
#include <vector>
#include <iostream>
using cipher5200::Pokey;

int main() {
    // A DC volume-only channel should remain exactly the same amplitude
    // through sample-window integration, and should be chunk-stable.
    Pokey a,b;
    a.reset(); b.reset();
    for(auto* p:{&a,&b}) {p->write(0xf,3);p->write(1,0x17);}
    a.advance(1789773/10);
    for(int i=0;i<1789773/10;++i) b.advance(1);
    std::vector<int16_t> va(9000),vb(9000);
    va.resize(a.drainAudio(va.data(),va.size()));
    vb.resize(b.drainAudio(vb.data(),vb.size()));
    assert(va==vb);
    assert(va.size()>4000);
    assert(std::all_of(va.begin(),va.end(),[](int16_t v){return v==7*380;}));
    // With timer at a period that falls between PCM output points,
    // integrating edges should produce intermediate sample amplitudes.
    Pokey p;
    p.reset();p.write(0xf,3);p.write(0,0);p.write(1,0xaf);p.write(8,0x40);p.write(9,0);
    p.advance(15000);
    std::vector<int16_t> audio(1000);
    audio.resize(p.drainAudio(audio.data(),audio.size()));
    assert(audio.size()>250);
    assert(std::any_of(audio.begin(),audio.end(),[](int16_t v){return v> -15*380 && v<15*380;}));
    std::cout<<"PASS: CP11 POKEY time-averaged PCM, static DAC, sample chunk determinism\n";
}
