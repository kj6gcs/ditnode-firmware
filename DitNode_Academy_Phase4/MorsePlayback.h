/* DitNode sample-timed Morse playback. GPL-3.0-only.
 * Copyright (C) 2026 Robby Wideman (KJ6GCS)
 */
#pragma once
#include <stdint.h>
#include <stddef.h>
namespace morseplay {
// Alternating mark/gap durations in samples. No heap allocations.
struct Plan { uint32_t generation=0; uint32_t samples[95]={}; uint8_t count=0; };
inline uint32_t ditSamples(unsigned wpm,unsigned rate){return (rate*6u)/(5u*wpm);}
// PARIS: 31 character units + 19 spacing units at normal speed.
inline uint32_t spacingSamples(unsigned wpm,unsigned effective,unsigned rate){
  uint64_t total=(uint64_t)rate*60/effective, marks=(uint64_t)31*ditSamples(wpm,rate);
  uint32_t d=ditSamples(wpm,rate); return total>marks?(uint32_t)((total-marks)/19)>d?(uint32_t)((total-marks)/19):d:d;
}
// codes: one Morse code string per character, wordBefore flags a word boundary.
inline bool build(Plan& p,const char* const* codes,const bool* wordBefore,size_t n,unsigned wpm,unsigned effective,unsigned rate){
  p.count=0; if(!n||wpm<5||wpm>40||effective<5||effective>wpm||!rate)return false;
  uint32_t dit=ditSamples(wpm,rate), space=spacingSamples(wpm,effective,rate);
  auto add=[&](uint32_t x){if(p.count>=95)return false;p.samples[p.count++]=x;return true;};
  for(size_t i=0;i<n;++i){const char* c=codes[i];if(!c||!*c)return false;
    if(i&&!add(space*(wordBefore&&wordBefore[i]?7:3)))return false;
    for(size_t j=0;c[j];++j){if(c[j]!='.'&&c[j]!='-')return false;if(j&&!add(dit))return false;if(!add(dit*(c[j]=='-'?3:1)))return false;}
  }return true;
}
struct Cursor { Plan plan{}; uint8_t pos=0; uint32_t remaining=0; bool active=false;
  void start(const Plan& p){plan=p;pos=0;active=p.count!=0;remaining=active?p.samples[0]:0;}
  bool tick(){if(!active)return false;bool mark=(pos%2)==0;if(--remaining==0){++pos;if(pos>=plan.count)active=false;else remaining=plan.samples[pos];}return mark;}
};
}
