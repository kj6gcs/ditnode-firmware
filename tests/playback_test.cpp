#include "../DitNode_Academy_Phase4/MorsePlayback.h"
#include "../DitNode_Academy_Phase4/Academy.h"
#include <cassert>
#include <cstdio>
int main(){
  using namespace morseplay;
  Plan p;const char* k[]={"-.-"};assert(build(p,k,nullptr,1,20,20,44100));
  assert(p.count==5);uint32_t d=2646;assert(p.samples[0]==3*d&&p.samples[1]==d&&p.samples[2]==d&&p.samples[3]==d&&p.samples[4]==3*d);
  Cursor c;c.start(p);for(unsigned i=0;i<p.count;i++)for(uint32_t j=0;j<p.samples[i];j++)assert(c.tick()==(i%2==0));assert(!c.active&&!c.tick());
  const char* words[]={".","-","."};bool gap[]={false,false,true};assert(build(p,words,gap,3,20,10,44100));assert(p.count==5);assert(p.samples[1]==3*spacingSamples(20,10,44100));assert(p.samples[3]==7*spacingSamples(20,10,44100));assert(p.samples[1]>3*d);
  assert(!build(p,k,nullptr,1,0,0,44100));assert(!build(p,k,nullptr,1,10,20,44100));const char* invalid[]={"x"};assert(!build(p,invalid,nullptr,1,20,20,44100));
  academy::Session s;s.prepare(1);assert(s.receiving()&&s.activate(0)&&s.prompt=='A');for(int i=0;i<10;i++)assert(s.answer(s.prompt,i));assert(s.correct==10&&s.phase==academy::Phase::Complete);s.reset();assert(!s.receiving());
  puts("PASS: sample-exact K marks/gaps, playback completion, Farnsworth character/word spacing, invalid inputs, RX scoring");
}
