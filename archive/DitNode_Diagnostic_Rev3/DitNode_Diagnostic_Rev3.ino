/*
 * DitNode - Diagnostic Revision 3 (experimental)
 * Copyright (C) 2026 Robby Wideman (KJ6GCS)
 * SPDX-License-Identifier: GPL-3.0-only
 * Licensed under GNU GPL version 3; see LICENSE in ditnode-firmware.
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
#include <math.h>

constexpr int DIT=13, DAH=14, DAC_RST=4;
constexpr int SDA_PIN=21, SCL_PIN=22;
constexpr int BCLK=26, WSEL=25, DOUT=27;
constexpr int ETH_CS=5, ETH_INT=33, ETH_RST=32;
constexpr uint16_t PORT=7373;
constexpr unsigned SAMPLE_RATE=44100;
constexpr float TONE=600.0f;
Adafruit_TLV320DAC3100 codec;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
I2SClass i2s;
NetworkUDP udp;
std::atomic<bool> localDown{false}, remoteDown{false};
std::atomic<int> requestedMode{2}, requestedWpm{15};
std::atomic<bool> clearRequested{false};
// Mode 0=straight, 1=iambic A, 2=iambic B.
struct Snapshot { char text[64]; char code[9]; uint8_t wpm,mode; bool dit,dah,down; };
QueueHandle_t displayQueue, edgeQueue;
struct Edge { bool down; };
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
  float phase=0, envelope=0;
  constexpr float step=6.28318530718f*TONE/SAMPLE_RATE;
  int16_t samples[128];
  for(;;) {
    float target=(localDown.load()||remoteDown.load())?1.0f:0.0f;
    for(int i=0;i<64;i++) {
      envelope+=(target-envelope)*0.01f;
      int16_t s=(int16_t)(4000.0f*envelope*sinf(phase));
      samples[2*i]=samples[2*i+1]=s;
      phase+=step; if(phase>=6.28318530718f) phase-=6.28318530718f;
    }
    if(i2s.write((uint8_t*)samples,sizeof(samples))==0) vTaskDelay(1);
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
  {".-.-.-",'.'},{"--..--",','},{"..--..",'?'},{"-..-.",'/'},{"-...-",'='},{".-.-.",'+'}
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
  if(localDown.exchange(down)!=down) { Edge e{down}; xQueueSend(edgeQueue,&e,0); }
}
void keyTask(void*) {
  Debounce dit(DIT),dah(DAH);
  Snapshot s{}; s.wpm=15;s.mode=2;
  enum State { IDLE, MARK, GAP }; State state=IDLE;
  uint32_t start=0, deadline=0, lastEnd=0, lastPublish=0;
  unsigned unit=80; bool lastDit=false, lastDah=false, lastWasDah=true;
  bool pendingDit=false,pendingDah=false,squeezed=false,extra=false,extraDah=false;
  bool straightDown=false, hadElement=false, wordDone=true, overflow=false;
  char element='.';
  auto append=[&](char c){ size_t n=strlen(s.text); if(n>=sizeof(s.text)-1){memmove(s.text,s.text+1,n);n--; } s.text[n]=c;s.text[n+1]=0; };
  auto addElement=[&](char c,uint32_t now){size_t n=strlen(s.code);if(n<sizeof(s.code)-1){s.code[n]=c;s.code[n+1]=0;}else overflow=true;lastEnd=now;hadElement=true;wordDone=false;};
  auto finishChar=[&](){if(!s.code[0]&&!overflow)return;char c='?';if(!overflow)for(const auto& m:alphabet)if(strcmp(m.code,s.code)==0){c=m.letter;break;}append(c);s.code[0]=0;overflow=false;};
  for(;;) {
    uint32_t now=millis(); bool d=dit.read(now),h=dah.read(now);
    // Apply settings only while idle with released paddles. Finish pending character first.
    if(state==IDLE&&!straightDown&&!d&&!h&&(s.mode!=requestedMode.load()||s.wpm!=requestedWpm.load())) {
      finishChar();s.mode=requestedMode.load();s.wpm=requestedWpm.load();unit=1200/s.wpm;
      pendingDit=pendingDah=squeezed=extra=false;hadElement=false;wordDone=true;
    }
    if(clearRequested.exchange(false)){s.text[0]=s.code[0]=0;overflow=false;hadElement=false;wordDone=true;}
    // Decode silence before accepting a new element. A character needs 3 units; a word 7.
    if(hadElement&&state!=MARK&&!straightDown) {
      if(now-lastEnd>=3*unit) finishChar();
      if(!wordDone&&now-lastEnd>=7*unit){if(s.text[0])append(' ');wordDone=true;}
    }
    if(s.mode==0) {
      if(d&&!straightDown){straightDown=true;start=now;setKey(true);}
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
          squeezed=d&&h;state=MARK;deadline=now+(chooseH?3:1)*unit;setKey(true);
        }
      }
    }
    lastDit=d;lastDah=h;s.dit=d;s.dah=h;s.down=localDown.load();
    if(now-lastPublish>=20){xQueueOverwrite(displayQueue,&s);lastPublish=now;}
    vTaskDelay(1);
  }
}

bool udpReady=false; IPAddress lastIP, broadcastIP; uint64_t peer=0;
uint32_t seq=0,lastPeerSeq=0,lastPeerSeen=0,lastSend=0;
void sendState(bool down){
  if(!udpReady)return;
  char packet[80];snprintf(packet,sizeof(packet),"DITNODE1,%012llX,%lu,%u",(unsigned long long)ESP.getEfuseMac(),(unsigned long)++seq,down?1:0);
  if(udp.beginPacket(broadcastIP,PORT)){udp.write((const uint8_t*)packet,strlen(packet));udp.endPacket();}lastSend=millis();
}
void serviceNetwork(){
  IPAddress ip=ETH.localIP();bool connected=ethStarted&&ETH.linkUp()&&ip!=IPAddress(0,0,0,0);
  if(!connected||(udpReady&&ip!=lastIP)){if(udpReady)udp.stop();udpReady=false;peer=0;remoteDown.store(false);}
  if(connected&&!udpReady){lastIP=ip;broadcastIP=IPAddress((uint32_t)ip|~(uint32_t)ETH.subnetMask());udpReady=udp.begin(PORT);if(udpReady)Serial.printf("[ETH] %s UDP %u\n",ip.toString().c_str(),PORT);}
  Edge edge;while(xQueueReceive(edgeQueue,&edge,0)==pdTRUE)sendState(edge.down);
  if(!udpReady)return;
  uint32_t now=millis();if(peer&&now-lastPeerSeen>1500){peer=0;remoteDown.store(false);}
  for(int i=0;i<8&&udp.parsePacket()>0;i++){
    char buf[100];int n=udp.read((uint8_t*)buf,sizeof(buf)-1);if(n<=0)continue;buf[n]=0;
    unsigned long long id;unsigned long q;unsigned state;
    if(sscanf(buf,"DITNODE1,%llx,%lu,%u",&id,&q,&state)!=3||state>1||id==ESP.getEfuseMac())continue;
    if(peer&&peer!=id)continue;
    if(!peer||(int32_t)((uint32_t)q-lastPeerSeq)>0){peer=id;lastPeerSeq=q;lastPeerSeen=now;remoteDown.store(state!=0);}
  }
  if(now-lastSend>=250)sendState(localDown.load());
}
void draw(const Snapshot& s){
  if(!oledOK)return;
  oled.clearDisplay();oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);oled.setCursor(0,0);
  oled.printf("DitNode %2u WPM",s.wpm);oled.setCursor(0,8);
  oled.printf("%s %s",s.mode==0?"STRAIGHT":s.mode==1?"IAMBIC A":"IAMBIC B",udpReady?"ETH":"LOCAL");
  oled.setCursor(0,17);oled.printf("CW: %s",s.code[0]?s.code:"_");
  // Three 21-character lines, keeping the newest 63 characters.
  size_t n=strlen(s.text);for(size_t i=0;i<n;i++){oled.setCursor((i%21)*6,27+(i/21)*8);oled.write(s.text[i]);}
  oled.setCursor(0,56);oled.printf("TX:%c RX:%c DAC:%s",s.down?'*':'-',remoteDown.load()?'*':'-',dacOK?"OK":"ERR");
  oled.display();
}
void command(const char* c){
  if(!strcmp(c,"a"))requestedMode.store(1);
  else if(!strcmp(c,"b"))requestedMode.store(2);
  else if(!strcmp(c,"straight"))requestedMode.store(0);
  else if(!strcmp(c,"clear"))clearRequested.store(true);
  else if(!strncmp(c,"wpm ",4)){int w=atoi(c+4);if(w>=5&&w<=40)requestedWpm.store(w);else Serial.println("Use wpm 5 through 40");}
  else {Serial.println("Commands: a | b | straight | wpm 15 | clear");return;}
  Serial.println("Accepted; mode/speed applies when paddles released and keyer idle.");
}
void setup(){
  Serial.begin(115200);delay(1000);Serial.println("DitNode - Diagnostic Revision 3 - experimental");
  Serial.println("Copyright (C) 2026 Robby Wideman (KJ6GCS) | GPLv3-only | NO WARRANTY");
  pinMode(DIT,INPUT_PULLUP);pinMode(DAH,INPUT_PULLUP);
  pinMode(DAC_RST,OUTPUT);digitalWrite(DAC_RST,LOW);delay(100);digitalWrite(DAC_RST,HIGH);delay(100);
  Wire.begin(SDA_PIN,SCL_PIN);Wire.setClock(100000);
  dacOK=initAudio();oledOK=oled.begin(SSD1306_SWITCHCAPVCC,0x3C,false,false);
  SPI.begin(18,19,23,ETH_CS);ethStarted=ETH.begin(ETH_PHY_W5500,1,ETH_CS,ETH_INT,ETH_RST,SPI,10);
  pinMode(DIT,INPUT_PULLUP);pinMode(DAH,INPUT_PULLUP);
  displayQueue=xQueueCreate(1,sizeof(Snapshot));edgeQueue=xQueueCreate(64,sizeof(Edge));
  if(!displayQueue||!edgeQueue){Serial.println("Queue allocation failed");return;}
  xTaskCreatePinnedToCore(keyTask,"keyer",4096,nullptr,4,nullptr,1);
  if(dacOK)xTaskCreatePinnedToCore(audioTask,"audio",4096,nullptr,3,nullptr,1);
  Serial.println("Commands: a | b | straight | wpm 15 | clear");
}
void loop(){
  if(!displayQueue||!edgeQueue){delay(1000);return;}
  serviceNetwork();
  static char cmd[40];static size_t len=0;
  while(Serial.available()){char c=Serial.read();if(c=='\n'||c=='\r'){if(len){cmd[len]=0;command(cmd);len=0;}}else if(len<sizeof(cmd)-1)cmd[len++]=c;}
  static uint32_t last=0;static char lastText[64]={};
  if(millis()-last>=100){Snapshot s{};if(xQueuePeek(displayQueue,&s,0)==pdTRUE){draw(s);if(strcmp(lastText,s.text)){strcpy(lastText,s.text);Serial.printf("[CW] %s\n",s.text);}}last=millis();}
  delay(1);
}
