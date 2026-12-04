/* DitNode Academy: bounded, firmware-resident character training engine.
 * Copyright (C) 2026 Robby Wideman (KJ6GCS)
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once
#include <stdint.h>
#include <atomic>

namespace academy {
enum class Route : uint32_t { Operate, EnterPending, Practice, ExitPending };
inline bool isPractice(Route r) { return r==Route::Practice || r==Route::ExitPending; }
inline bool networkAllowed(Route r, bool practiceEdge) { return r==Route::Operate && !practiceEdge; }
// Main task requests a transition; only the key task acknowledges at a clean boundary.
inline bool requestStart(std::atomic<Route>& route) {
  Route old=Route::Operate;
  return route.compare_exchange_strong(old,Route::EnterPending);
}
inline void requestStop(std::atomic<Route>& route) {
  Route old=route.load();
  while(old==Route::EnterPending || old==Route::Practice) {
    Route next=old==Route::EnterPending?Route::Operate:Route::ExitPending;
    if(route.compare_exchange_strong(old,next)) return;
  }
}
inline bool acknowledgeIdle(std::atomic<Route>& route) {
  Route old=route.load();
  if(old==Route::EnterPending) return route.compare_exchange_strong(old,Route::Practice);
  if(old==Route::ExitPending) return route.compare_exchange_strong(old,Route::Operate);
  return false;
}

enum class Phase : uint8_t { Idle, Starting, Active, Complete, Stopping, Error };
inline const char* phaseName(Phase p) {
  switch(p) {
    case Phase::Starting:return "starting"; case Phase::Active:return "active";
    case Phase::Complete:return "complete"; case Phase::Stopping:return "stopping";
    case Phase::Error:return "error"; default:return "idle";
  }
}
struct Exercise { const char* id; const char* name; uint8_t length; };
constexpr Exercise exercises[]={{"char_tx","Character sending",10},{"char_rx","Character receiving",10},{"char_echo","Echo trainer",10}};
constexpr uint8_t exerciseCount=sizeof(exercises)/sizeof(exercises[0]);
// A character must start in the currently armed answer window. Zero is closed.
inline bool echoAnswerAllowed(uint32_t started, uint32_t armed) { return armed!=0 && started==armed; }
struct Session {
  Phase phase=Phase::Idle;
  uint8_t total=0, completed=0, correct=0, exercise=0;
  char prompt=0, lastExpected=0, lastAnswer=0;
  bool hint=false;
  void reset() { *this=Session{}; }
  void prepare(uint8_t id=0) { reset(); exercise=id<exerciseCount?id:0; total=exercises[exercise].length; phase=Phase::Starting; }
  bool receiving() const { return exercise==1; }
  bool echoing() const { return exercise==2; }
  bool audible() const { return receiving()||echoing(); }
  bool keyed() const { return !receiving(); }
  static char choose(uint32_t entropy,char previous) {
    // Map entropy to 26 letters initially, then 25 choices excluding previous.
    unsigned n=entropy%(previous>='A'&&previous<='Z'?25u:26u);
    char c=char('A'+n); if(previous>='A'&&previous<='Z'&&c>=previous) ++c;
    return c;
  }
  bool activate(uint32_t entropy) {
    if(phase!=Phase::Starting) return false;
    prompt=choose(entropy,0); phase=Phase::Active; return true;
  }
  bool answer(char decoded,uint32_t entropy) {
    if(phase!=Phase::Active||!decoded||completed>=total) return false;
    lastExpected=prompt; lastAnswer=decoded; ++completed;
    if(decoded==prompt) ++correct;
    if(completed==total){prompt=0;phase=Phase::Complete;}
    else prompt=choose(entropy,prompt);
    return true;
  }
  bool toggleHint() { if(phase!=Phase::Active)return false; hint=!hint; return true; }
};
} // namespace academy
