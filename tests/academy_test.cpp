#include "../DitNode_Academy_Phase4/Academy.h"
#include <assert.h>
#include <stdio.h>
using namespace academy;
int main(){
  Session s;
  assert(s.phase==Phase::Idle&&!s.answer('A',0));
  s.prepare();assert(s.phase==Phase::Starting&&s.total==10&&s.completed==0&&!s.hint);
  assert(!s.answer('A',0)&&!s.toggleHint());
  assert(s.activate(10)&&s.prompt=='K'&&s.toggleHint()&&s.hint);
  for(unsigned i=0;i<10;++i){char expected=s.prompt;assert(expected>='A'&&expected<='Z');char sent=i%2==0?expected:'?';assert(s.answer(sent,i));assert(s.lastExpected==expected&&s.lastAnswer==sent);assert(s.completed==i+1);if(i<9)assert(s.prompt!=expected);}
  assert(s.phase==Phase::Complete&&s.correct==5&&s.completed==10&&s.prompt==0);
  assert(!s.answer('Z',0)&&!s.toggleHint());s.reset();assert(s.phase==Phase::Idle&&s.total==0&&s.correct==0);
  for(char previous='A';previous<='Z';++previous){bool seen[26]={};for(unsigned n=0;n<25;n++){char c=Session::choose(n,previous);assert(c>='A'&&c<='Z'&&c!=previous&&!seen[c-'A']);seen[c-'A']=true;}}
  std::atomic<Route> route{Route::Operate};assert(networkAllowed(route.load(),false));assert(!networkAllowed(route.load(),true));
  assert(requestStart(route));assert(!requestStart(route));assert(route==Route::EnterPending&&!networkAllowed(route.load(),false));
  assert(acknowledgeIdle(route)&&isPractice(route.load()));assert(!networkAllowed(route.load(),false));assert(!networkAllowed(route.load(),true));
  requestStop(route);assert(route==Route::ExitPending&&isPractice(route.load()));assert(!networkAllowed(route.load(),false));
  assert(acknowledgeIdle(route)&&route==Route::Operate);assert(networkAllowed(route.load(),false));assert(!networkAllowed(route.load(),true));
  assert(requestStart(route));requestStop(route);assert(route==Route::Operate&&!acknowledgeIdle(route));
  assert(exerciseCount==3);s.prepare(2);assert(s.echoing()&&s.audible()&&s.keyed()&&!s.receiving());
  assert(s.activate(10)&&s.prompt=='K');
  assert(!echoAnswerAllowed(0,0)&&!echoAnswerAllowed(0,1)&&!echoAnswerAllowed(1,0)&&!echoAnswerAllowed(1,2));
  for(uint32_t window=1;window<=10;++window){
    assert(!echoAnswerAllowed(window-1,window));assert(echoAnswerAllowed(window,window));
    char expected=s.prompt;assert(s.answer(window%2?expected:'?',window));
    assert(!echoAnswerAllowed(window,0)&&!echoAnswerAllowed(window,window+1));
  }
  assert(s.phase==Phase::Complete&&s.correct==5);s.reset();
  s.prepare(1);assert(s.receiving()&&s.audible()&&!s.keyed());s.prepare(0);assert(!s.audible()&&s.keyed());
  puts("PASS: echo catalog, key-only scoring, closed/old answer windows, ten-question result");
  puts("PASS: 10-question scoring, invalid answer, hints, complete/reset, all 25 non-repeating letter choices, entry/exit/cancel route, delayed practice-edge rejection");
}
