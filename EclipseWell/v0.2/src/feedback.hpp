#pragma once
#include "optics.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cstdlib>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace arc {
enum class Cue { Select, Light, Clear, Enter };

// Short original bell tones, mixed in memory at program startup.
class Feedback {
#ifdef _WIN32
    std::array<std::vector<std::uint8_t>,4> clips;
    static std::vector<std::uint8_t> synth(std::initializer_list<float> notes) {
        constexpr int rate=22050;
        const int samples=int(rate*(.19f+.10f*(notes.size()-1)));
        std::vector<std::uint8_t> pcm;
        pcm.reserve(44+2*samples);
        const auto word=[&](int n) {
            pcm.push_back(std::uint8_t(n));
            pcm.push_back(std::uint8_t(n>>8));
        };
        const auto dword=[&](int n) { word(n); word(n>>16); };
        const auto tag=[&](const char* id) { pcm.insert(pcm.end(),id,id+4); };
        tag("RIFF"); dword(36+2*samples); tag("WAVE"); tag("fmt "); dword(16);
        word(1); word(1); dword(rate); dword(2*rate); word(2); word(16);
        tag("data"); dword(2*samples);
        for (int i=0;i<samples;++i) {
            float t=float(i)/rate, value=0;
            for (float note:notes) {
                if (t>=0 && t<.19f) {
                    const float envelope=std::min(t*140.f,1.f)*std::exp(-21.f*t)*std::min(1.f,(.19f-t)*100);
                    value+=std::sin(2*pi*note*t)*envelope;
                }
                t-=.10f;
            }
            word(static_cast<std::int16_t>(value*4200));
        }
        return pcm;
    }
public:
    Feedback() : clips{ synth({440}),synth({659,988}),synth({523,659,784,1046}),synth({392,523}) } {}
    void stop() const { PlaySoundW(nullptr,nullptr,0); }
    ~Feedback() { stop(); }
    void play(Cue cue) const {
        PlaySoundW(reinterpret_cast<LPCWSTR>(clips[int(cue)].data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
    }
#else
public:
    void stop() const {}
    void play(Cue) const {}
#endif
};
}
