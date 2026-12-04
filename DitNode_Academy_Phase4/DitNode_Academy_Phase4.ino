/*
 * DitNode - v0.7.0-alpha (Academy Phase 4 preview; CTRL1 + tones + memory diagnostics)
 * Copyright (C) 2026 Robby Wideman (KJ6GCS)
 * SPDX-License-Identifier: GPL-3.0-only
 * Licensed under GNU GPL version 3; see LICENSE-FIRMWARE in this repository or LICENSE in ditnode-firmware.
 * Provided WITHOUT ANY WARRANTY. Hardware designs separately under DCHL v1.0.
 * https://kj6gcs.com | kj6gcs@gmail.com
 */
#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <ETH.h>
#include <NetworkUdp.h>
#include <ESP_I2S.h>
#include <Adafruit_TLV320DAC3100.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <atomic>
#include <Preferences.h>
#include <math.h>
#include "Academy.h"
#include "MorsePlayback.h"

constexpr int DIT=13, DAH=14, DAC_RST=4;
constexpr int SDA_PIN=21, SCL_PIN=22;
constexpr int BCLK=26, WSEL=25, DOUT=27;
constexpr int ETH_CS=5, ETH_INT=33, ETH_RST=32;
constexpr uint16_t PORT=7373;
constexpr unsigned SAMPLE_RATE=44100;
constexpr int MIN_TONE=300, MAX_TONE=1000;
std::atomic<int> txTone{600}, rxTone{600};
std::atomic<int> previewTone{600};
std::atomic<uint32_t> previewUntil{0};
Adafruit_TLV320DAC3100 codec;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
I2SClass i2s;
NetworkUDP udp;
std::atomic<bool> localDown{false}, remoteDown{false};
std::atomic<int> requestedMode{2}, requestedWpm{13};
std::atomic<bool> clearRequested{false};
std::atomic<int> appliedWpm{13};
std::atomic<bool> requestedReverse{false};
Preferences prefs;
bool prefsOK=false;
// Mode 0=straight, 1=iambic A, 2=iambic B.
struct Snapshot { char text[64]; char code[9]; uint8_t wpm,mode; bool dit,dah,down; };
QueueHandle_t displayQueue, edgeQueue;
struct Edge { bool down; uint32_t at; unsigned wpm; bool practice; };
std::atomic<academy::Route> keyRoute{academy::Route::Operate};
std::atomic<bool> liveDown{false}, practiceOverflow{false};
struct PracticeAnswer { char decoded; uint32_t window; };
std::atomic<uint32_t> echoWindow{0};
uint32_t echoCounter=0; // loop-owned; zero reserved for a closed window
QueueHandle_t practiceAnswers=nullptr;
academy::Session practice;
QueueHandle_t playbackQueue=nullptr;
std::atomic<uint32_t> playbackGeneration{0}, playbackDone{0};
bool audioTaskReady=false, playbackBusy=false;
char receiveSelection='A';
uint32_t answerReadyAt=0;
bool menuRxHeld=false; uint32_t menuRxPressedAt=0;

bool keyTaskReady=false;
bool dacOK=false, oledOK=false, ethStarted=false;

bool check(bool ok,const char* label) {
  Serial.printf("[DAC] %s: %s\n",label,ok?"OK":"FAIL"); return ok;
}
bool initAudio() {
  i2s.setPins(BCLK,WSEL,DOUT);
  if(!i2s.begin(I2S_MODE_STD,SAMPLE_RATE,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO)) return false;
  if(!check(codec.begin(),"begin")) return false;
  codec.reset();
  if(!check(codec.setCodecInterface(TLV320DAC3100_FORMAT_I2S,TLV320DAC3100_DATA_LEN_16),"interface")) return false;
  if(!check(codec.setCodecClockInput(TLV320DAC3100_CODEC_CLKIN_PLL),"codec clock")) return false;
  if(!check(codec.setPLLClockInput(TLV320DAC3100_PLL_CLKIN_BCLK),"PLL input")) return false;
  if(!check(codec.setPLLValues(1,2,32,0),"PLL values")) return false;
  if(!check(codec.setNDAC(true,16),"NDAC")) return false;
  if(!check(codec.setMDAC(true,8),"MDAC")) return false;
  if(!check(codec.setDOSR(128),"DOSR")) return false;
  if(!check(codec.powerPLL(true),"PLL power")) return false;
  if(!check(codec.setDACDataPath(true,true,TLV320_DAC_PATH_NORMAL,TLV320_DAC_PATH_NORMAL,TLV320_VOLUME_STEP_1SAMPLE),"DAC path")) return false;
  if(!check(codec.configureAnalogInputs(TLV320_DAC_ROUTE_MIXER,TLV320_DAC_ROUTE_MIXER,false,false,false,false),"analog routes")) return false;
  if(!check(codec.setChannelVolume(false,-6.0),"left volume")) return false;
  if(!check(codec.setChannelVolume(true,-6.0),"right volume")) return false;
  if(!check(codec.enableSpeaker(false),"speaker off")) return false;
  if(!check(codec.configureHeadphoneDriver(true,true,TLV320_HP_COMMON_1_35V,false),"headphone")) return false;
  if(!check(codec.setHPLVolume(true,0),"HPL")) return false;
  if(!check(codec.setHPRVolume(true,0),"HPR")) return false;
  if(!check(codec.configureHPL_PGA(0,true),"HPL PGA")) return false;
  if(!check(codec.configureHPR_PGA(0,true),"HPR PGA")) return false;
  return check(codec.setDACVolumeControl(false,false,TLV320_VOL_INDEPENDENT),"unmute");
}
void audioTask(void*) {
  float txPhase=0, rxPhase=0, testPhase=0, txEnv=0, rxEnv=0, testEnv=0;
  constexpr float tau=6.28318530718f;
  int16_t samples[128];
  morseplay::Cursor playback;
  for(;;) {
    morseplay::Plan job;
    if(playbackQueue&&xQueueReceive(playbackQueue,&job,0)==pdTRUE)playback.start(job);
    if(playback.active&&(playback.plan.generation!=playbackGeneration.load()||keyRoute.load()!=academy::Route::Practice))playback.active=false;
    bool tx=localDown.load(), rxActive=remoteDown.load();
    uint32_t until=previewUntil.load();
    bool test=!tx&&!rxActive&&until!=0&&(int32_t)(until-millis())>0;
    if(tx||rxActive) previewUntil.store(0);
    float ts=tau*txTone.load()/SAMPLE_RATE, rs=tau*rxTone.load()/SAMPLE_RATE;
    float ps=tau*previewTone.load()/SAMPLE_RATE;
    for(int i=0;i<64;i++) {
      txEnv+=((tx?1.0f:0.0f)-txEnv)*0.01f;
      bool promptMark=playback.tick();
      rxEnv+=(((rxActive||promptMark)?1.0f:0.0f)-rxEnv)*0.01f;
      testEnv+=((test?1.0f:0.0f)-testEnv)*0.01f;
      float mix=txEnv*sinf(txPhase)+rxEnv*sinf(rxPhase)+testEnv*sinf(testPhase);
      float norm=fmaxf(1.0f,txEnv+rxEnv+testEnv);
      int16_t v=(int16_t)(4000.0f*mix/norm);
      samples[2*i]=samples[2*i+1]=v;
      txPhase+=ts;if(txPhase>=tau)txPhase-=tau;
      rxPhase+=rs;if(rxPhase>=tau)rxPhase-=tau;
      testPhase+=ps;if(testPhase>=tau)testPhase-=tau;
    }
    if(i2s.write((uint8_t*)samples,sizeof(samples))==0)vTaskDelay(1);
    if(!playback.active&&playback.plan.generation)playbackDone.store(playback.plan.generation);
  }
}
struct Morse { const char* code; char letter; };
const Morse alphabet[]={
  {".-",'A'},{"-...",'B'},{"-.-.",'C'},{"-..",'D'},{".",'E'},
  {"..-.",'F'},{"--.",'G'},{"....",'H'},{"..",'I'},{".---",'J'},
  {"-.-",'K'},{".-..",'L'},{"--",'M'},{"-.",'N'},{"---",'O'},
  {".--.",'P'},{"--.-",'Q'},{".-.",'R'},{"...",'S'},{"-",'T'},
  {"..-",'U'},{"...-",'V'},{".--",'W'},{"-..-",'X'},{"-.--",'Y'},{"--..",'Z'},
  {"-----",'0'},{".----",'1'},{"..---",'2'},{"...--",'3'},{"....-",'4'},
  {".....",'5'},{"-....",'6'},{"--...",'7'},{"---..",'8'},{"----.",'9'},
  {".-.-.-",'.'},{"--..--",','},{"..--..",'?'},{"-..-.",'/'},{"-...-",'='},{".-.-.",'+'},{"-.-.--",'!'},{"-.-.-.",';'},{"---...",':'},{"-....-",'-'},{".----.",'\''},{".-..-.",'"'},{"-.--.",'('},{"-.--.-",')'},{".--.-.",'@'},{".-...",'&'},{"..--.-",'_'},{"...-..-",'$'}
};
struct Debounce {
  int pin; bool raw=false, stable=false; uint32_t changed=0;
  explicit Debounce(int p):pin(p){}
  bool read(uint32_t now) {
    bool v=digitalRead(pin)==LOW;
    if(v!=raw){raw=v;changed=now;}
    if(now-changed>=5) stable=raw;
    return stable;
  }
};
void setKey(bool down) {
  if(localDown.exchange(down)!=down) {
    bool training=academy::isPractice(keyRoute.load());
    if(!training)liveDown.store(down);
    Edge e{down,millis(),(unsigned)appliedWpm.load(),training};
    xQueueSend(edgeQueue,&e,0);
  }
}
void keyTask(void*) {
  Debounce dit(DIT),dah(DAH);
  Snapshot s{}; s.wpm=requestedWpm.load();s.mode=requestedMode.load();
  bool reverse=requestedReverse.load(); appliedWpm.store(s.wpm);
  enum State { IDLE, MARK, GAP }; State state=IDLE;
  uint32_t start=0, deadline=0, lastEnd=0, lastPublish=0;
  unsigned unit=1200/s.wpm; bool lastDit=false, lastDah=false, lastWasDah=true;
  bool pendingDit=false,pendingDah=false,squeezed=false,extra=false,extraDah=false;
  bool straightDown=false, hadElement=false, wordDone=true, overflow=false;
  char element='.';
  uint32_t characterWindow=0;
  auto append=[&](char c){ size_t n=strlen(s.text); if(n>=sizeof(s.text)-1){memmove(s.text,s.text+1,n);n--; } s.text[n]=c;s.text[n+1]=0; };
  auto addElement=[&](char c,uint32_t now){size_t n=strlen(s.code);if(n<sizeof(s.code)-1){s.code[n]=c;s.code[n+1]=0;}else overflow=true;lastEnd=now;hadElement=true;wordDone=false;};
  auto finishChar=[&](){
    if(!s.code[0]&&!overflow)return;
    char c='?';if(!overflow)for(const auto& m:alphabet)if(strcmp(m.code,s.code)==0){c=m.letter;break;}
    const auto route=keyRoute.load();
    if(route==academy::Route::Practice){
      PracticeAnswer answer{c,characterWindow};
      if(practiceAnswers&&xQueueSend(practiceAnswers,&answer,0)!=pdTRUE)practiceOverflow.store(true);
    }else if(!academy::isPractice(route))append(c);
    s.code[0]=0;overflow=false;characterWindow=0;
  };
  for(;;) {
    uint32_t now=millis(); bool d=dit.read(now),h=dah.read(now);
    if(reverse && s.mode!=0){bool t=d;d=h;h=t;}
    // Apply settings only while idle with released paddles. Finish pending character first.
    if(state==IDLE&&!straightDown&&!d&&!h&&(s.mode!=requestedMode.load()||s.wpm!=requestedWpm.load()||reverse!=requestedReverse.load())) {
      finishChar();reverse=requestedReverse.load();s.mode=requestedMode.load();s.wpm=requestedWpm.load();appliedWpm.store(s.wpm);unit=1200/s.wpm;
      pendingDit=pendingDah=squeezed=extra=false;hadElement=false;wordDone=true;
    }
    if(clearRequested.exchange(false)){s.text[0]=s.code[0]=0;overflow=false;characterWindow=0;hadElement=false;wordDone=true;}
    // Decode silence before accepting a new element. A character needs 3 units; a word 7.
    if(hadElement&&state!=MARK&&!straightDown) {
      if(now-lastEnd>=3*unit) finishChar();
      if(!wordDone&&now-lastEnd>=7*unit){if(s.text[0]&&!academy::isPractice(keyRoute.load()))append(' ');wordDone=true;}
    }
    // Do not change route mid-mark, mid-character, or while a paddle is held.
    if(state==IDLE&&!straightDown&&!d&&!h&&!s.code[0]&&!overflow&&!pendingDit&&!pendingDah&&!extra){
      if(academy::acknowledgeIdle(keyRoute)){
        hadElement=false;wordDone=true;squeezed=false;
        liveDown.store(false);
      }
    }
    if(s.mode==0) {
      if(d&&!straightDown){straightDown=true;start=now;if(!s.code[0]&&!overflow)characterWindow=echoWindow.load();setKey(true);}
      else if(!d&&straightDown){straightDown=false;setKey(false);addElement(now-start<2*unit?'.':'-',now);}
    } else {
      if(d&&!lastDit)pendingDit=true;
      if(h&&!lastDah)pendingDah=true;
      if(d&&h&&state!=IDLE)squeezed=true;
      // On full squeeze release, A stops after current element; B adds opposite element.
      if(!d&&!h&&squeezed){
        pendingDit=pendingDah=false;
        if(s.mode==2&&state!=IDLE){extra=true;extraDah=!lastWasDah;}
        squeezed=false;
      }
      if(state==MARK&&(int32_t)(now-deadline)>=0){setKey(false);addElement(element,now);state=GAP;deadline=now+unit;}
      if(state==GAP&&(int32_t)(now-deadline)>=0)state=IDLE;
      if(state==IDLE){
        bool wantD=d||pendingDit,wantH=h||pendingDah;
        if(extra||wantD||wantH){
          bool chooseH=extra?extraDah:(wantH&&(!wantD||!lastWasDah));
          extra=false;
          if(chooseH)pendingDah=false;else pendingDit=false;
          lastWasDah=chooseH;element=chooseH?'-':'.';
          if(!s.code[0]&&!overflow)characterWindow=echoWindow.load();
          squeezed=d&&h;state=MARK;deadline=now+(chooseH?3:1)*unit;setKey(true);
        }
      }
    }
    lastDit=d;lastDah=h;s.dit=d;s.dah=h;s.down=localDown.load();
    if(now-lastPublish>=20){xQueueOverwrite(displayQueue,&s);lastPublish=now;}
    vTaskDelay(1);
  }
}

// RX decoder uses sender timestamps for marks and gaps; local arrival time only
// closes the final character after silence. No retransmission of received edges.
struct RxDecoder {
  char text[64]={}, code[10]={};
  bool down=false, had=false, wordDone=true, overflow=false;
  uint32_t start=0,end=0,arrival=0; unsigned unit=1200/13, speed=13;
  void append(char c){size_t n=strlen(text);if(n>=63){memmove(text,text+1,62);n=62;}text[n]=c;text[n+1]=0;}
  void finish(){if(!code[0]&&!overflow)return;char c='?';if(!overflow)for(const auto& m:alphabet)if(!strcmp(code,m.code)){c=m.letter;break;}append(c);code[0]=0;overflow=false;}
  void gap(uint32_t elapsed){if(!had||down)return;if(elapsed>=3*unit)finish();if(!wordDone&&elapsed>=7*unit){if(text[0])append(' ');wordDone=true;}}
  void resetTiming(){down=had=overflow=false;wordDone=true;code[0]=0;}
  void edge(bool state,uint32_t at,uint32_t now,unsigned wpm){
    if(state==down)return;
    if(state){gap(at-end);speed=wpm;unit=1200/wpm;start=at;down=true;}
    else{down=false;uint32_t duration=at-start;size_t n=strlen(code);if(duration>=unit/3&&duration<=12*unit){if(n<sizeof(code)-1){code[n]=duration<2*unit?'.':'-';code[n+1]=0;}else overflow=true;}else overflow=true;end=at;arrival=now;had=true;wordDone=false;}
  }
} rx;
bool udpReady=false; IPAddress lastIP,broadcastIP; uint64_t peer=0;
uint32_t seq=0,lastPeerSeq=0,lastPeerSeen=0,lastSend=0;
void rxAudio(bool down){if(remoteDown.exchange(down)!=down)Serial.printf("[RXEDGE] %lu %u\n",(unsigned long)millis(),down?1:0);}
void resetPeer(){peer=0;rxAudio(false);rx.resetTiming();}
// DITNODE2,id,sequence,state,sender_ms,wpm,edge_flag. Heartbeats are not marks.
void sendState(bool down,uint32_t at,bool edge,unsigned wpm){
  if(!udpReady)return;
  char packet[120];snprintf(packet,sizeof(packet),"DITNODE2,%012llX,%lu,%u,%lu,%u,%u",(unsigned long long)ESP.getEfuseMac(),(unsigned long)++seq,down?1:0,(unsigned long)at,wpm,edge?1:0);
  if(udp.beginPacket(broadcastIP,PORT)){udp.write((const uint8_t*)packet,strlen(packet));udp.endPacket();}lastSend=millis();
}
bool practiceNetworkMuted=false;
void serviceNetwork(){
  IPAddress ip=ETH.localIP();bool connected=ethStarted&&ETH.linkUp()&&ip!=IPAddress(0,0,0,0);
  if(!connected||(udpReady&&ip!=lastIP)){if(udpReady)udp.stop();udpReady=false;resetPeer();}
  if(connected&&!udpReady){lastIP=ip;broadcastIP=IPAddress((uint32_t)ip|~(uint32_t)ETH.subnetMask());udpReady=udp.begin(PORT);if(udpReady)Serial.printf("[ETH] %s UDP %u\n",ip.toString().c_str(),PORT);}
  const bool mute=keyRoute.load()!=academy::Route::Operate;
  if(mute&&!practiceNetworkMuted){
    // End any earlier live tone, then remain silent on the LAN throughout practice.
    if(udpReady)sendState(false,millis(),false,appliedWpm.load());
    resetPeer();
  }
  practiceNetworkMuted=mute;
  Edge edge;while(xQueueReceive(edgeQueue,&edge,0)==pdTRUE){
    Serial.printf("[EDGE] %lu %u\n",(unsigned long)edge.at,edge.down?1:0);
    // Capture the route at the edge, not when it is removed from the queue.
    if(!mute&&academy::networkAllowed(keyRoute.load(),edge.practice))sendState(edge.down,edge.at,true,edge.wpm);
  }
  if(!udpReady)return;
  if(mute){
    // Consume incoming packets without decoding or playing live RX during practice.
    for(int i=0;i<32&&udp.parsePacket()>0;i++){uint8_t discard[128];udp.read(discard,sizeof(discard));}
    return;
  }
  uint32_t now=millis();if(peer&&now-lastPeerSeen>1500)resetPeer();
  for(int i=0;i<32&&udp.parsePacket()>0;i++){
    char buf[128];int n=udp.read((uint8_t*)buf,sizeof(buf)-1);if(n<=0)continue;buf[n]=0;
    unsigned long long id;unsigned long q,at;unsigned state,wpm,kind;
    if(sscanf(buf,"DITNODE2,%llx,%lu,%u,%lu,%u,%u",&id,&q,&state,&at,&wpm,&kind)!=6||state>1||kind>1||wpm<5||wpm>40||id==ESP.getEfuseMac())continue;
    if(peer&&peer!=id)continue;
    if(peer&&(int32_t)((uint32_t)q-lastPeerSeq)<=0)continue;
    bool missing=peer&&((uint32_t)q-lastPeerSeq)!=1;
    peer=id;lastPeerSeq=q;lastPeerSeen=now;
    if(missing){rx.resetTiming();Serial.println("[WARN] RX packet gap; partial character discarded");}
    rxAudio(state!=0);
    if(kind){if(!state&&!rx.down)continue;rx.edge(state!=0,(uint32_t)at,now,wpm);}
    else if((state!=0)!=rx.down){rx.resetTiming();} // Recover audio from heartbeat without inventing a mark.
  }
  if(rx.had&&!rx.down)rx.gap(now-rx.arrival>30?now-rx.arrival-30:0);
  if(now-lastSend>=250&&keyRoute.load()==academy::Route::Operate)sendState(liveDown.load(),now,false,appliedWpm.load());
}

// CTRL1: external 10k pull-ups, active LOW. GPIO34/35/36/39 input only.
// Set false before flashing a board without all four external pull-ups.
constexpr bool CTRL1_ENABLED=true;
constexpr int controlPins[]={34,35,36,39};
struct ControlButton { bool raw=false, stable=false; uint32_t changed=0, repeatAt=0; };
ControlButton controls[4];
bool menuOpen=false, editing=false;
int selected=0;
uint32_t settingsChanged=0, lastButtonScan=0;
bool dirty=false;
int savedWpm=13,savedMode=2,savedTxTone=600,savedRxTone=600; bool savedReverse=false;
// Academy state is owned exclusively by the Arduino loop. Only the route and
// bounded character queue cross into the existing real-time key task.
uint32_t lastPracticeReport=0;
const char* practiceCode(char c){for(const auto& m:alphabet)if(m.letter==c)return m.code;return "_";}
void reportPractice(){
  Serial.printf("[ACADEMY] STATE %s %s %u %u %u %u %u %u %u %s\n",
    academy::phaseName(practice.phase),practice.phase==academy::Phase::Idle?"_":academy::exercises[practice.exercise].id,
    (unsigned)practice.completed,(unsigned)practice.total,(unsigned)practice.correct,
    (unsigned)(uint8_t)(practice.audible()?0:practice.prompt),(unsigned)(uint8_t)practice.lastExpected,(unsigned)(uint8_t)practice.lastAnswer,
    practice.hint?1u:0u,practice.hint&&practice.prompt?practiceCode(practice.prompt):"_");
  if(practice.audible())Serial.printf("[ACADEMY] RXREADY %u\n",(practice.phase==academy::Phase::Active&&!playbackBusy&&answerReadyAt&&(int32_t)(millis()-answerReadyAt)>=0&&(!practice.echoing()||echoWindow.load()!=0))?1u:0u);
  lastPracticeReport=millis();
}
void listPractice(){
  for(const auto& exercise:academy::exercises)Serial.printf("[ACADEMY] EXERCISE %s|%s\n",exercise.id,exercise.name);
  Serial.println("[ACADEMY] LIST_END");
}
void cancelPlayback(){
  echoWindow.store(0);++playbackGeneration;playbackBusy=false;answerReadyAt=0;
  if(playbackQueue)xQueueReset(playbackQueue);
  Serial.println("[ACADEMY] AUDIO_STOP");
}
void playPractice(){
  if(!practice.audible()||practice.phase!=academy::Phase::Active||!playbackQueue||!audioTaskReady||playbackBusy)return;
  morseplay::Plan plan; const char* codes[]={practiceCode(practice.prompt)};
  unsigned wpm=appliedWpm.load();
  if(!morseplay::build(plan,codes,nullptr,1,wpm,wpm,SAMPLE_RATE))return;
  echoWindow.store(0);plan.generation=++playbackGeneration;playbackBusy=true;answerReadyAt=0;
  previewUntil.store(0);
  xQueueOverwrite(playbackQueue,&plan);
  // Browser receives the exact firmware-generated durations, not an answer character.
  Serial.printf("[ACADEMY] PLAY %u",(unsigned)SAMPLE_RATE);
  for(unsigned i=0;i<plan.count;++i)Serial.printf(" %lu",(unsigned long)plan.samples[i]);
  Serial.println();
}
void startPractice(uint8_t exercise=0){
  if(!practiceAnswers||!keyTaskReady){Serial.println("[ACADEMY] ERROR Practice unavailable");return;}
  if(practice.phase!=academy::Phase::Idle){reportPractice();return;}
  if(exercise!=0&&(!audioTaskReady||!playbackQueue)){Serial.println("[ACADEMY] ERROR RX playback unavailable; check DAC");return;}
  echoWindow.store(0);PracticeAnswer stale;while(xQueueReceive(practiceAnswers,&stale,0)==pdTRUE){}
  practiceOverflow.store(false);
  if(!academy::requestStart(keyRoute)){Serial.println("[ACADEMY] ERROR Keyer route busy");return;}
  practice.prepare(exercise);receiveSelection='A';menuOpen=false;editing=false;previewUntil.store(0);reportPractice();
}
void stopPractice(){
  if(practice.phase==academy::Phase::Idle){reportPractice();return;}
  cancelPlayback();menuRxHeld=false;practice.phase=academy::Phase::Stopping;practice.prompt=0;practice.hint=false;
  academy::requestStop(keyRoute);reportPractice();
}
void hintPractice(){if(practice.toggleHint())reportPractice();}
void receiveAnswer(char c,unsigned question){
  if(!practice.receiving()||practice.phase!=academy::Phase::Active||playbackBusy||!answerReadyAt|| (int32_t)(millis()-answerReadyAt)<0||question!=practice.completed+1||c<'A'||c>'Z'){
    Serial.println("[ACADEMY] ERROR Wait for prompt or check answer");return;
  }
  if(practice.answer(c,(uint32_t)random(0x7fffffffL))){receiveSelection='A';answerReadyAt=0;reportPractice();if(practice.phase==academy::Phase::Active)playPractice();}
}
void servicePractice(){
  if(practice.phase==academy::Phase::Starting&&keyRoute.load()==academy::Route::Practice){
    practice.activate((uint32_t)random(0x7fffffffL));reportPractice();if(practice.audible())playPractice();
  }
  if(playbackBusy&&playbackDone.load()==playbackGeneration.load()){playbackBusy=false;answerReadyAt=millis()+100;}
  if(practice.echoing()&&practice.phase==academy::Phase::Active&&!playbackBusy&&answerReadyAt&&(int32_t)(millis()-answerReadyAt)>=0&&!echoWindow.load()){
    Snapshot snapshot{};
    if(xQueuePeek(displayQueue,&snapshot,0)==pdTRUE&&!snapshot.down&&!snapshot.dit&&!snapshot.dah&&!snapshot.code[0]){
      if(++echoCounter==0)++echoCounter;echoWindow.store(echoCounter);reportPractice();
    }
  }
  if(practiceOverflow.exchange(false)&&practice.phase==academy::Phase::Active&&practice.keyed()){
    cancelPlayback();practice.phase=academy::Phase::Error;practice.prompt=0;practice.hint=false;
    Serial.println("[ACADEMY] ERROR Answer queue overflow; exit and restart");reportPractice();
  }
  PracticeAnswer a;
  while(practiceAnswers&&xQueueReceive(practiceAnswers,&a,0)==pdTRUE){
    if(!practice.keyed())continue;
    if(practice.echoing()&&!academy::echoAnswerAllowed(a.window,echoWindow.load()))continue;
    if(practice.answer(a.decoded,(uint32_t)random(0x7fffffffL))){
      if(practice.echoing()){echoWindow.store(0);answerReadyAt=0;}
      reportPractice();if(practice.echoing()&&practice.phase==academy::Phase::Active)playPractice();
    }
  }
  if(practice.phase==academy::Phase::Stopping&&keyRoute.load()==academy::Route::Operate){practice.reset();reportPractice();}
  if(millis()-lastPracticeReport>=1000)reportPractice();
}
void markSettings(){settingsChanged=millis();dirty=true;}
void loadSettings(){
  prefsOK=prefs.begin("ditnode",false);
  if(!prefsOK){Serial.println("[NVS] unavailable; defaults used");return;}
  int w=prefs.getUChar("wpm",13),m=prefs.getUChar("mode",2);
  savedWpm=(w>=5&&w<=40)?w:13; savedMode=(m>=0&&m<=2)?m:2;
  savedTxTone=prefs.getUShort("txtone",600);savedRxTone=prefs.getUShort("rxtone",600);
  if(savedTxTone<MIN_TONE||savedTxTone>MAX_TONE)savedTxTone=600;
  if(savedRxTone<MIN_TONE||savedRxTone>MAX_TONE)savedRxTone=600;
  txTone.store(savedTxTone);rxTone.store(savedRxTone);
  savedReverse=prefs.getBool("reverse",false);
  requestedWpm.store(savedWpm);requestedMode.store(savedMode);requestedReverse.store(savedReverse);
}
void saveSettings(){
  if(!prefsOK||!dirty||millis()-settingsChanged<1500||localDown.load()||remoteDown.load())return;
  Snapshot s{};if(xQueuePeek(displayQueue,&s,0)!=pdTRUE||s.dit||s.dah||s.down||s.wpm!=requestedWpm.load()||s.mode!=requestedMode.load())return;
  int w=requestedWpm.load(),m=requestedMode.load();bool r=requestedReverse.load();
  bool ok=true;
  if(w!=savedWpm){if(prefs.putUChar("wpm",w)==1)savedWpm=w;else ok=false;}
  if(m!=savedMode){if(prefs.putUChar("mode",m)==1)savedMode=m;else ok=false;}
  if(r!=savedReverse){if(prefs.putBool("reverse",r)==1)savedReverse=r;else ok=false;}
  int t=txTone.load(),f=rxTone.load();
  if(t!=savedTxTone){if(prefs.putUShort("txtone",t)==2)savedTxTone=t;else ok=false;}
  if(f!=savedRxTone){if(prefs.putUShort("rxtone",f)==2)savedRxTone=f;else ok=false;}
  dirty=!ok;settingsChanged=millis();Serial.println(ok?"[NVS] settings saved":"[NVS] save failed; retry pending");
}
const char* modeName(int m){return m==0?"Straight":m==1?"Iambic A":"Iambic B";}
void testTone(int hz){if(!playbackBusy&&!localDown.load()&&!remoteDown.load()){previewTone.store(hz);previewUntil.store(millis()+350);}}
void adjust(int direction){
  if(!menuOpen||(editing&&selected==0)){
    int w=requestedWpm.load()+direction;if(w<5)w=5;if(w>40)w=40;
    if(w!=requestedWpm.load()){requestedWpm.store(w);markSettings();}
  }else if(!editing){selected=(selected+direction+9)%9;}
  else if(selected==1){requestedMode.store((requestedMode.load()+direction+3)%3);markSettings();}
  else if(selected==2){requestedReverse.store(!requestedReverse.load());markSettings();}
  else if(selected==3||selected==4){auto &tone=selected==3?txTone:rxTone;int hz=constrain(tone.load()+25*direction,MIN_TONE,MAX_TONE);tone.store(hz);markSettings();testTone(hz);}
}
void buttonAction(int i,bool repeat){
  if(practice.phase!=academy::Phase::Idle){
    if(practice.audible()&&practice.phase==academy::Phase::Active){
      if(practice.receiving()&&i<2)receiveSelection=char('A'+(receiveSelection-'A'+(i==0?25:1))%26);
      if(!repeat&&i==3){if(practice.receiving())receiveAnswer(receiveSelection,practice.completed+1);else hintPractice();}
      if(!repeat&&i==2){menuRxHeld=true;menuRxPressedAt=millis();}
    }else{if(!repeat&&i==2)stopPractice();if(!repeat&&i==3)hintPractice();}
    return;
  }
  if(i<2){if(!repeat||!menuOpen||(editing&&(selected==0||selected==3||selected==4)))adjust(menuOpen&&!editing?(i==0?-1:1):(i==0?1:-1));return;}
  if(repeat)return;
  if(i==2){if(editing)editing=false;else {menuOpen=!menuOpen;selected=0;}return;}
  if(!menuOpen){requestedMode.store((requestedMode.load()+1)%3);markSettings();}
  else if(selected==5){startPractice();}
  else if(selected==6){startPractice(1);}
  else if(selected==7){startPractice(2);}
  else if(selected==8){menuOpen=false;editing=false;}
  else editing=!editing;
}
void serviceControls(){
  if(!CTRL1_ENABLED)return;
  uint32_t now=millis();if(now-lastButtonScan<5)return;lastButtonScan=now;
  for(int i=0;i<4;i++){
    auto &b=controls[i];bool raw=digitalRead(controlPins[i])==LOW;
    if(raw!=b.raw){b.raw=raw;b.changed=now;}
    if(raw!=b.stable&&now-b.changed>=25){b.stable=raw;if(raw){buttonAction(i,false);b.repeatAt=now+500;}else if(i==2&&menuRxHeld){menuRxHeld=false;playPractice();}}
    if(i==2&&menuRxHeld&&b.stable&&now-menuRxPressedAt>=800){menuRxHeld=false;stopPractice();}
    if(i<2&&b.stable&&b.raw&&(int32_t)(now-b.repeatAt)>=0){buttonAction(i,true);b.repeatAt=now+150;}
  }
}
void drawMenu(){
  oled.clearDisplay();oled.setTextSize(1);oled.setTextWrap(false);oled.setTextColor(SSD1306_WHITE);oled.setCursor(0,0);oled.print("DitNode Settings");
  oled.setCursor(0,8);oled.print(editing?"EDIT - OK to finish":"UP/DN move, OK edit");
  int first=selected<4?0:selected-3;
  for(int i=first;i<first+4;i++){
    int y=16+(i-first)*8;if(i==selected){oled.fillRect(0,y,128,8,SSD1306_WHITE);oled.setTextColor(SSD1306_BLACK);}else oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0,y);oled.print(i==selected?(editing?"* ":"> "):"  ");
    if(i==0)oled.printf("Speed: %d WPM",requestedWpm.load());
    if(i==1)oled.printf("Mode: %s",modeName(requestedMode.load()));
    if(i==2)oled.printf("Reverse: %s",requestedReverse.load()?"YES":"NO");
    if(i==3)oled.printf("TX tone: %d Hz",txTone.load());
    if(i==4)oled.printf("RX tone: %d Hz",rxTone.load());
    if(i==5)oled.print("Practice: Char TX");
    if(i==6)oled.print("Practice: Char RX");
    if(i==7)oled.print("Practice: Echo");
    if(i==8)oled.print("Exit");
  }
  oled.setTextColor(SSD1306_WHITE);oled.setCursor(0,48);oled.print("MENU: back/exit");oled.setCursor(0,56);oled.print(!prefsOK?"NVS unavailable":dirty?"Saving when idle...":"Settings saved");oled.display();
}

void drawPractice(const Snapshot& s){
  oled.clearDisplay();oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);oled.setTextWrap(false);
  oled.setCursor(0,0);oled.print("DitNode Academy");
  oled.setCursor(0,8);oled.printf("%s %2uWPM LOCAL",practice.echoing()?"Echo":practice.receiving()?"Char RX":"Char TX",s.wpm);
  oled.setCursor(0,16);
  if(practice.phase==academy::Phase::Active){
    oled.printf("Q %u/%u  OK:%u",(unsigned)practice.completed+1,(unsigned)practice.total,(unsigned)practice.correct);
    oled.setCursor(0,24);oled.setTextSize(2);if(practice.receiving())oled.printf("Hear: %c",receiveSelection);else if(practice.echoing())oled.print(playbackBusy?"Listen...":echoWindow.load()?"Send CW":"Wait...");else oled.printf("Send: %c",practice.prompt);oled.setTextSize(1);
    oled.setCursor(0,40);oled.printf("Hint: %s",practice.hint?practiceCode(practice.prompt):"hidden");
    oled.setCursor(0,48);if(practice.audible()&&playbackBusy)oled.print("Listening...");else if(practice.completed)oled.printf("Last %c/%c %s",practice.lastAnswer,practice.lastExpected,practice.lastAnswer==practice.lastExpected?"OK":"WRONG");else oled.print(practice.receiving()?"UP/DN select, OK send":practice.echoing()?"OK hint / key answer":"Key the character");
    oled.setCursor(0,56);oled.print(practice.audible()?"MENU replay/hold exit":"OK hint / MENU exit");
  }else if(practice.phase==academy::Phase::Complete){
    oled.print("Session complete!");oled.setCursor(0,24);oled.setTextSize(2);oled.printf("%u/%u",(unsigned)practice.correct,(unsigned)practice.total);oled.setTextSize(1);
    oled.setCursor(0,40);oled.printf("Accuracy: %u%%",(unsigned)practice.correct*100/practice.total);
    oled.setCursor(0,48);oled.printf("Last %c/%c %s",practice.lastAnswer,practice.lastExpected,practice.lastAnswer==practice.lastExpected?"OK":"WRONG");
    oled.setCursor(0,56);oled.print("MENU: return to CW");
  }else if(practice.phase==academy::Phase::Error){oled.print("Input queue overflow");oled.setCursor(0,32);oled.print("MENU: exit/restart");}
  else {oled.print(practice.phase==academy::Phase::Starting?"Starting practice...":"Leaving practice...");oled.setCursor(0,32);oled.print("Release key/paddles");oled.setCursor(0,56);oled.print("MENU: cancel");}
  oled.display();
}
void tailLine(const char* text,size_t count,int y){size_t n=strlen(text);oled.setCursor(0,y);oled.print(text+(n>count?n-count:0));}
void draw(const Snapshot& s){
  if(!oledOK)return;
  if(practice.phase!=academy::Phase::Idle){drawPractice(s);return;}
  if(menuOpen){drawMenu();return;}
  oled.clearDisplay();oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);oled.setTextWrap(false);oled.setCursor(0,0);
  oled.printf("DitNode 0.7a %2uWPM",s.wpm);oled.setCursor(0,8);
  oled.printf("%s %s %s",s.mode==0?"STR":s.mode==1?"IAMB A":"IAMB B",udpReady?"ETH":"LOCAL",dacOK?"OK":"ERR");
  oled.setCursor(0,16);oled.printf("RX%c %uW %s",remoteDown.load()?'*':':',rx.speed,rx.code[0]?rx.code:"_");
  size_t n=strlen(rx.text),start=n>63?n-63:0;for(size_t i=start;i<n;i++){size_t j=i-start;oled.setCursor((j%21)*6,24+(j/21)*8);oled.write(rx.text[i]);}
  oled.setCursor(0,48);oled.printf("TX%c %s",s.down?'*':':',s.code[0]?s.code:"_");
  tailLine(s.text,21,56);oled.display();
}
// Read-only diagnostics; called from the existing serial command handler.
void reportSystemInfo(){
  Serial.printf("[SYSINFO] %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu\n",
    (unsigned long)ESP.getFlashChipSize(), (unsigned long)ESP.getSketchSize(),
    (unsigned long)ESP.getFreeSketchSpace(), (unsigned long)ESP.getHeapSize(),
    (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap(),
    (unsigned long)ESP.getMaxAllocHeap(), (unsigned long)ESP.getPsramSize(),
    (unsigned long)ESP.getFreePsram(), (unsigned long)millis());
}
void command(const char* c){
  if(!strcmp(c,"system info")){reportSystemInfo();return;}
  if(!strcmp(c,"practice list")){listPractice();reportPractice();return;}
  if(!strcmp(c,"practice status")){reportPractice();return;}
  if(!strcmp(c,"practice start char_tx")){startPractice();return;}
  if(!strcmp(c,"practice start char_rx")){startPractice(1);return;}
  if(!strcmp(c,"practice start char_echo")){startPractice(2);return;}
  if(!strcmp(c,"practice repeat")){playPractice();reportPractice();return;}
  if(!strncmp(c,"practice answer ",16)){unsigned q;char a,extra;if(sscanf(c+16,"%u %c %c",&q,&a,&extra)==2)receiveAnswer(a,q);else Serial.println("[ACADEMY] ERROR Use practice answer QUESTION LETTER");return;}
  if(!strcmp(c,"practice hint")){hintPractice();return;}
  if(!strcmp(c,"practice stop")){stopPractice();return;}
  if(!strncmp(c,"practice",8)){Serial.println("[ACADEMY] ERROR Unknown practice command");return;}
  if(practice.phase!=academy::Phase::Idle&&(!strcmp(c,"a")||!strcmp(c,"b")||!strcmp(c,"straight")||!strcmp(c,"clear")||!strncmp(c,"wpm ",4))){
    Serial.println("[ACADEMY] ERROR Exit practice before changing keyer settings or clearing text");return;
  }
  if(!strcmp(c,"a"))requestedMode.store(1);
  else if(!strcmp(c,"b"))requestedMode.store(2);
  else if(!strcmp(c,"straight"))requestedMode.store(0);
  else if(!strcmp(c,"clear")){clearRequested.store(true);rx.text[0]=0;rx.resetTiming();}
  else if(!strncmp(c,"txtone ",7)||!strncmp(c,"rxtone ",7)||!strncmp(c,"testtone ",9)){
    bool preview=c[0]=='t'&&c[1]=='e';const char* arg=c+(preview?9:7);char* end=nullptr;long hz=strtol(arg,&end,10);
    if(end==arg||*end||hz<MIN_TONE||hz>MAX_TONE){Serial.println("Use tone 300 through 1000 Hz");return;}
    if(preview){testTone(hz);return;}
    if(c[0]=='t')txTone.store(hz);else rxTone.store(hz);
  }
  else if(!strncmp(c,"wpm ",4)){int w=atoi(c+4);if(w>=5&&w<=40)requestedWpm.store(w);else Serial.println("Use wpm 5 through 40");}
  else {Serial.println("Commands: a | b | straight | wpm 15 | clear | txtone 600 | rxtone 600 | testtone 600 | system info | practice list");return;}
  markSettings();
  Serial.println("Accepted; mode/speed applies when paddles released and keyer idle.");
}
void setup(){
  Serial.begin(115200);delay(1000);Serial.println("DitNode - v0.7.0-alpha - Academy Phase 4 preview - experimental");
  Serial.println("Copyright (C) 2026 Robby Wideman (KJ6GCS) | GPLv3-only | NO WARRANTY");
  pinMode(DIT,INPUT_PULLUP);pinMode(DAH,INPUT_PULLUP);
  loadSettings();
  if(CTRL1_ENABLED)for(int i=0;i<4;i++){pinMode(controlPins[i],INPUT);controls[i].raw=controls[i].stable=digitalRead(controlPins[i])==LOW;controls[i].changed=millis();controls[i].repeatAt=millis()+500;}
  pinMode(DAC_RST,OUTPUT);digitalWrite(DAC_RST,LOW);delay(100);digitalWrite(DAC_RST,HIGH);delay(100);
  Wire.begin(SDA_PIN,SCL_PIN);Wire.setClock(100000);
  dacOK=initAudio();oledOK=oled.begin(SSD1306_SWITCHCAPVCC,0x3C,false,false);
  SPI.begin(18,19,23,ETH_CS);ethStarted=ETH.begin(ETH_PHY_W5500,1,ETH_CS,ETH_INT,ETH_RST,SPI,10);
  pinMode(DIT,INPUT_PULLUP);pinMode(DAH,INPUT_PULLUP);
  displayQueue=xQueueCreate(1,sizeof(Snapshot));edgeQueue=xQueueCreate(64,sizeof(Edge));
  if(!displayQueue||!edgeQueue){Serial.println("Queue allocation failed");return;}
  practiceAnswers=xQueueCreate(16,sizeof(PracticeAnswer));
  if(!practiceAnswers)Serial.println("[ACADEMY] ERROR Practice queue allocation failed");
  keyTaskReady=xTaskCreatePinnedToCore(keyTask,"keyer",4096,nullptr,4,nullptr,1)==pdPASS;
  if(!keyTaskReady)Serial.println("[KEYER] Task creation failed");
  playbackQueue=xQueueCreate(1,sizeof(morseplay::Plan));
  if(dacOK)audioTaskReady=xTaskCreatePinnedToCore(audioTask,"audio",4096,nullptr,3,nullptr,1)==pdPASS;
  Serial.println("Commands: a | b | straight | wpm 15 | clear | txtone 600 | rxtone 600 | testtone 600 | system info | practice list");
}
void loop(){
  if(!displayQueue||!edgeQueue){delay(1000);return;}
  serviceNetwork();
  serviceControls();servicePractice();saveSettings();
  static char cmd[40];static size_t len=0;
  while(Serial.available()){char c=Serial.read();if(c=='\n'||c=='\r'){if(len){cmd[len]=0;command(cmd);len=0;}}else if(len<sizeof(cmd)-1)cmd[len++]=c;}
  static uint32_t last=0;static char lastText[64]={},lastRx[64]={};
  if(millis()-last>=100){Snapshot s{};if(xQueuePeek(displayQueue,&s,0)==pdTRUE){draw(s);Serial.printf("[STATE] %u %u %u %s\n",s.wpm,s.mode,s.down?1:0,s.code[0]?s.code:"_");Serial.printf("[TONES] %d %d\n",txTone.load(),rxTone.load());Serial.printf("[RXSTATE] %u %u %s\n",rx.speed,remoteDown.load()?1:0,rx.code[0]?rx.code:"_");if(strcmp(lastRx,rx.text)||millis()%1000<100){strcpy(lastRx,rx.text);Serial.printf("[RXCW] %s\n",rx.text);}if(strcmp(lastText,s.text)||millis()%1000<100){strcpy(lastText,s.text);Serial.printf("[CW] %s\n",s.text);}}last=millis();}
  delay(1);
}
