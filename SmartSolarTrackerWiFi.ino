#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>

// ESP32 Arduino core 3.x. No external libraries.
const int PAN = 18, TILT = 19;
const int LDR[4] = {34, 35, 36, 39};
const int SDA_PIN = 32, SCL_PIN = 33;
const uint8_t INA = 0x40;
const char* SSID = "Smart-Solar-Tracker";
const char* PASSWORD = "Solar1234";
const int PAN_TARGET[4] = {25, 155, 60, 120};
const int TILT_TARGET[4] = {30, 50, 130, 150};
const int LIGHT_MIN = 2050, LIGHT_GAP = 100;
const int CONFIRM = 3;
const unsigned long STEP_MS = 35; // 1 degree every 35 ms
const unsigned long SETTLE_MS = 350;
const unsigned long SAMPLE_MS = 80;
const unsigned long SOLAR_MS = 500;
const float SHUNT_OHMS = 0.1f;
// Keep tilt supported against gravity while pan moves.
// Requires a verified adequate 5 V supply.
WebServer server(80);
int light[4] = {0,0,0,0};
int brightest = 0, candidate = -1, count = 0;
int targetZone = -1, pan = 90, tilt = 90, panGoal = 90, tiltGoal = 90;
bool automatic = true, dominant = false, ready = false, fault = false;
bool panAttached = false, tiltAttached = false;
bool inaOK = false;
float volts = 0, milliamps = 0, milliwatts = 0;
unsigned long phaseAt = 0, lastStep = 0, lastSample = 0, lastSolar = 0, lastPrint = 0;
enum Phase { BOOT_PAN, BOOT_TILT, IDLE, MOVE_PAN, PAN_SETTLE, MOVE_TILT, TILT_SETTLE, FAULT };
Phase phase = BOOT_PAN;

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Smart Solar Tracker</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3f5;color:#18333e;font:15px system-ui,sans-serif}main{max-width:940px;margin:auto;padding:18px}header{background:#123d49;color:white;padding:23px;border-radius:18px}h1{font-size:clamp(24px,5vw,38px);margin:0}p{margin:8px 0}.muted{color:#58717b;font-size:13px}header .muted{color:#c3e0e5}.grid{display:grid;grid-template-columns:1.2fr 1fr;gap:14px;margin-top:14px}.card{background:white;border:1px solid #d7e2e6;border-radius:16px;padding:16px;min-width:0}h2{font-size:17px;margin:0 0 12px}.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.metric{background:#f1f7f5;border-radius:10px;padding:10px 7px}.metric b{display:block;font-size:clamp(16px,3vw,23px);overflow-wrap:anywhere}.metric span{font-size:12px;color:#58717b}.sensor{display:grid;grid-template-columns:55px 1fr 45px;align-items:center;gap:8px;margin:10px 0}.track{background:#e3ebed;height:10px;border-radius:8px;overflow:hidden}.fill{height:100%;background:#7895a3;width:0;transition:width .2s}.fill.hot{background:#e3ad32}button{font:inherit;font-weight:650;padding:11px;border:1px solid #bdd0d5;background:white;color:#16414d;border-radius:10px;cursor:pointer}button.active{background:#14735c;color:white;border-color:#14735c}button:disabled{opacity:.5;cursor:not-allowed}.buttons{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin:10px 0}svg{width:100%;height:auto;display:block}.state{font-weight:700;color:#14735c}.offline{color:#b44232}.angle{display:flex;justify-content:space-between;margin:10px 0}.foot{margin:16px 0;text-align:center}@media(max-width:680px){.grid{grid-template-columns:1fr}}
</style></head><body><main>
<header><div class="muted">GIKI · Linear Circuit Analysis</div><h1>Smart Solar Tracker</h1><p>Dual-axis tracking · Live ESP32 dashboard</p><div id="connection" class="muted" role="status">Connecting...</div></header>
<div class="grid"><section class="card"><h2>Live top view</h2>
<svg viewBox="0 0 340 290" aria-label="Top view of edge-mounted solar tracker">
<rect x="14" y="16" width="312" height="260" rx="12" fill="#e3c49a" stroke="#a48154" stroke-width="2"/>
<text x="170" y="13" text-anchor="middle" font-size="10" fill="#58717b">REAR EDGE</text>
<line id="targetLine" x1="170" y1="49" x2="170" y2="49" stroke="#16845f" stroke-width="3" stroke-dasharray="6 5" visibility="hidden"/>
<g id="s0"><circle id="c0" cx="48" cy="105" r="13" fill="#a89163" stroke="#806a42" stroke-width="2"/><text x="68" y="102" font-size="12" font-weight="bold">LDR 1</text><text id="v0" x="68" y="117" font-size="12">--</text></g>
<g id="s1"><circle id="c1" cx="292" cy="105" r="13" fill="#a89163" stroke="#806a42" stroke-width="2"/><text x="272" y="102" text-anchor="end" font-size="12" font-weight="bold">LDR 2</text><text id="v1" x="272" y="117" text-anchor="end" font-size="12">--</text></g>
<g id="s2"><circle id="c2" cx="48" cy="235" r="13" fill="#a89163" stroke="#806a42" stroke-width="2"/><text x="68" y="232" font-size="12" font-weight="bold">LDR 3</text><text id="v2" x="68" y="247" font-size="12">--</text></g>
<g id="s3"><circle id="c3" cx="292" cy="235" r="13" fill="#a89163" stroke="#806a42" stroke-width="2"/><text x="272" y="232" text-anchor="end" font-size="12" font-weight="bold">LDR 4</text><text id="v3" x="272" y="247" text-anchor="end" font-size="12">--</text></g>
<circle cx="170" cy="49" r="23" fill="#75848a"/><g id="panel" transform="rotate(0 170 49)"><rect x="119" y="29" width="102" height="40" rx="4" fill="#234f80" stroke="#e2edf5" stroke-width="2"/><path d="M139 30V68 M159 30V68 M180 30V68 M200 30V68 M120 49H220" stroke="#95b9d6"/><path d="M170 71V90 M163 83L170 90L177 83" fill="none" stroke="#16845f" stroke-width="3"/></g>
<rect x="123" y="124" width="94" height="28" rx="5" fill="#28594b"/><text x="170" y="142" fill="white" text-anchor="middle" font-size="12">ESP32</text>
<rect x="123" y="159" width="94" height="28" rx="5" fill="#24658c"/><text x="170" y="177" fill="white" text-anchor="middle" font-size="12">INA219</text>
<rect x="114" y="194" width="112" height="24" rx="5" fill="#6a6f77"/><text x="170" y="210" fill="white" text-anchor="middle" font-size="11">Battery + buck</text>
<text x="170" y="268" text-anchor="middle" font-size="10">FRONT EDGE</text></svg>
<p class="muted">Schematic layout. Panel graphic follows commanded pan; dashed line indicates selected target.</p>
<div class="angle"><span>Pan (bottom)</span><b id="pan">--</b></div><div class="angle"><span>Tilt (upper)</span><b id="tilt">--</b></div>
<svg viewBox="0 0 300 90" aria-label="Illustrative tilt view"><path d="M30 75H270" stroke="#b3c4c9" stroke-width="2"/><rect x="135" y="55" width="30" height="20" rx="4" fill="#75848a"/><circle cx="150" cy="55" r="6" fill="#18333e"/><g id="tiltPanel" transform="rotate(0 150 55)"><rect x="100" y="48" width="100" height="12" rx="3" fill="#234f80" stroke="#91b5d0"/></g></svg>
<p class="muted">Angles are commands, not measured shaft positions.</p></section>
<section class="card"><h2>Solar panel output</h2><div class="metrics"><div class="metric"><span>Voltage</span><b id="volts">--</b><span>V</span></div><div class="metric"><span>Current</span><b id="amps">--</b><span>mA</span></div><div class="metric"><span>Power</span><b id="power">--</b><span>mW</span></div></div><p id="ina" class="muted">INA219 checking...</p>
<h2 style="margin-top:20px">Light sensors</h2><div id="bars"></div><p id="bright" class="muted">--</p>
<h2 style="margin-top:20px">Tracker control</h2><div id="state" class="state">Starting...</div><div class="buttons"><button id="auto" onclick="command('auto')">Auto tracking</button><button id="home" onclick="command('home')">Home 90° / 90°</button><button id="b0" onclick="command('1')">LDR 1 · Near left</button><button id="b1" onclick="command('2')">LDR 2 · Near right</button><button id="b2" onclick="command('3')">LDR 3 · Far left</button><button id="b3" onclick="command('4')">LDR 4 · Far right</button></div><p id="mode" class="muted">--</p><p id="msg" role="status" class="muted"></p><p class="muted">Manual selection pauses auto tracking. Wait for the current motion to finish before selecting another target.</p></section></div>
<div class="foot muted">Muhammad Ahmed · Fazal Karim Ahsan · Bilal Ansar</div></main>
<script>
const $=id=>document.getElementById(id), pts=[[48,105],[292,105],[48,235],[292,235]];
for(let i=0;i<4;i++) $('bars').insertAdjacentHTML('beforeend',`<div class="sensor"><span>LDR ${i+1}</span><div class="track"><div class="fill" id="f${i}"></div></div><b id="r${i}">--</b></div>`);
let connected=false, busy=true, sending=false;
function buttons(){document.querySelectorAll('button').forEach(b=>b.disabled=!connected||busy||sending)}
async function update(){try{let r=await fetch('/api/status',{cache:'no-store'});if(!r.ok)throw Error();let d=await r.json();connected=true;busy=!d.ready||d.busy||d.fault;$('connection').textContent='Live · Connected to ESP32';$('connection').classList.remove('offline');
for(let i=0;i<4;i++){let v=d.ldr[i], hot=i===d.brightest&&d.dominant;$('v'+i).textContent=v;$('r'+i).textContent=v;$('f'+i).style.width=(v/4095*100)+'%';$('f'+i).classList.toggle('hot',hot);$('c'+i).setAttribute('fill',hot?'#ffe34f':'#a89163');$('b'+i).classList.toggle('active',!d.auto&&d.zone===i)}
$('pan').textContent=d.pan+'° → '+d.panGoal+'°';$('tilt').textContent=d.tilt+'° → '+d.tiltGoal+'°';$('panel').setAttribute('transform',`rotate(${90-d.pan} 170 49)`);$('tiltPanel').setAttribute('transform',`rotate(${d.tilt-90} 150 55)`);
let line=$('targetLine');line.setAttribute('visibility',d.zone>=0?'visible':'hidden');if(d.zone>=0){line.setAttribute('x2',pts[d.zone][0]);line.setAttribute('y2',pts[d.zone][1])}
$('volts').textContent=d.inaOK?d.volts.toFixed(3):'--';$('amps').textContent=d.inaOK?d.ma.toFixed(2):'--';$('power').textContent=d.inaOK?d.mw.toFixed(2):'--';$('ina').textContent=d.inaOK?'INA219 online · Solar panel only':'INA219 unavailable';$('bright').textContent='Highest reading: LDR '+(d.brightest+1)+(d.dominant?' · Dominant light':' · No dominant light');$('state').textContent=d.state;$('mode').textContent=d.auto?'Automatic mode':'Manual mode';$('auto').classList.toggle('active',d.auto);$('home').classList.toggle('active',!d.auto&&d.zone<0);
}catch(e){connected=false;$('connection').textContent='Disconnected · Last readings are stale';$('connection').classList.add('offline')}finally{buttons();setTimeout(update,250)}}
async function command(action){if(sending||busy||!connected)return;sending=true;buttons();try{let r=await fetch('/api/control?action='+encodeURIComponent(action),{method:'POST'});$('msg').textContent=await r.text()}catch(e){$('msg').textContent='Command failed: check Wi-Fi'}finally{sending=false;buttons()}}
buttons();update();</script></body></html>)HTML";

const char* phaseName(){
  switch(phase){case BOOT_PAN:return "Centering bottom servo";case BOOT_TILT:return "Centering upper servo";case MOVE_PAN:return "Moving bottom servo";case PAN_SETTLE:return "Bottom settling";case MOVE_TILT:return "Moving upper servo";case TILT_SETTLE:return "Upper settling";case FAULT:return "PWM error - switch off and check";default:return "Holding position";}
}
void setPhase(Phase p){phase=p;phaseAt=millis();lastStep=phaseAt;}
void releasePan(){if(panAttached){ledcDetach(PAN);panAttached=false;}pinMode(PAN,OUTPUT);digitalWrite(PAN,LOW);}
void failPWM(){fault=true;ready=false;automatic=false;releasePan();if(tiltAttached){ledcDetach(TILT);tiltAttached=false;}pinMode(TILT,OUTPUT);digitalWrite(TILT,LOW);setPhase(FAULT);Serial.println("PWM ERROR");}
bool servoWrite(int pin,int angle){
  bool &attached = (pin==PAN)?panAttached:tiltAttached;
  if(!attached){if(!ledcAttach(pin,50,16))return false;attached=true;}
  angle=constrain(angle,10,170);
  long us=pin==PAN?map(angle,0,180,750,2250):map(angle,0,180,1000,2000);
  return ledcWrite(pin,(uint32_t)(us*65535L/20000L));
}
void requestTarget(int zone){
  targetZone=zone;panGoal=zone<0?90:PAN_TARGET[zone];tiltGoal=zone<0?90:TILT_TARGET[zone];
  // Reassert the last commanded pan before stepping; actual position is unknown.
  if(!servoWrite(PAN,pan)){failPWM();return;}setPhase(MOVE_PAN);
}
void updateMotion(){
  unsigned long now=millis();
  switch(phase){
    case BOOT_PAN:
      if(now-phaseAt>=1200){releasePan();if(!servoWrite(TILT,90)){failPWM();break;}setPhase(BOOT_TILT);}break;
    case BOOT_TILT:
      if(now-phaseAt>=1500){ready=true;setPhase(IDLE);}break;
    case MOVE_PAN:
      if(now-lastStep>=STEP_MS){lastStep=now;if(pan!=panGoal){pan+=(panGoal>pan)?1:-1;if(!servoWrite(PAN,pan)){failPWM();break;}}if(pan==panGoal)setPhase(PAN_SETTLE);}break;
    case PAN_SETTLE:
      if(now-phaseAt>=SETTLE_MS){releasePan();setPhase(MOVE_TILT);}break;
    case MOVE_TILT:
      if(now-lastStep>=STEP_MS){lastStep=now;if(tilt!=tiltGoal){tilt+=(tiltGoal>tilt)?1:-1;if(!servoWrite(TILT,tilt)){failPWM();break;}}if(tilt==tiltGoal)setPhase(TILT_SETTLE);}break;
    case TILT_SETTLE:
      if(now-phaseAt>=SETTLE_MS){candidate=-1;count=0;setPhase(IDLE);}break;
    default:break;
  }
}
void readLight(){
  for(int i=0;i<4;i++){long sum=0;analogRead(LDR[i]);for(int j=0;j<5;j++)sum+=analogRead(LDR[i]);light[i]=sum/5;}
  brightest=0;for(int i=1;i<4;i++)if(light[i]>light[brightest])brightest=i;
  int second=0;for(int i=0;i<4;i++)if(i!=brightest)second=max(second,light[i]);
  dominant=light[brightest]>=LIGHT_MIN && light[brightest]-second>=LIGHT_GAP;
  if(!ready||fault||!automatic||phase!=IDLE||!dominant){candidate=-1;count=0;return;}
  if(candidate!=brightest){candidate=brightest;count=1;}else if(count<CONFIRM)count++;
  if(count>=CONFIRM && targetZone!=brightest)requestTarget(brightest);
}
bool regRead(uint8_t reg,uint16_t &v){Wire.beginTransmission(INA);Wire.write(reg);if(Wire.endTransmission()!=0)return false;if(Wire.requestFrom(INA,(uint8_t)2)!=2)return false;v=((uint16_t)Wire.read()<<8)|(uint8_t)Wire.read();return true;}
void readSolar(){uint16_t bus,shunt;inaOK=regRead(0x02,bus)&&regRead(0x01,shunt);if(!inaOK)return;float vs=(int16_t)shunt*0.00001f;volts=(bus>>3)*0.004f+vs;milliamps=vs/SHUNT_OHMS*1000.0f;milliwatts=volts*milliamps;}
void status(){
  char json[560];snprintf(json,sizeof(json),"{\"ldr\":[%d,%d,%d,%d],\"brightest\":%d,\"dominant\":%s,\"pan\":%d,\"tilt\":%d,\"panGoal\":%d,\"tiltGoal\":%d,\"zone\":%d,\"auto\":%s,\"ready\":%s,\"busy\":%s,\"fault\":%s,\"inaOK\":%s,\"volts\":%.4f,\"ma\":%.4f,\"mw\":%.4f,\"state\":\"%s\"}",light[0],light[1],light[2],light[3],brightest,dominant?"true":"false",pan,tilt,panGoal,tiltGoal,targetZone,automatic?"true":"false",ready?"true":"false",phase!=IDLE?"true":"false",fault?"true":"false",inaOK?"true":"false",volts,milliamps,milliwatts,phaseName());
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);
}
void control(){
  if(!ready||fault||phase!=IDLE){server.send(409,"text/plain","Tracker busy or PWM fault");return;}
  String a=server.arg("action");
  if(a=="auto"){automatic=true;candidate=-1;count=0;targetZone=-1;}
  else if(a=="home"||a=="1"||a=="2"||a=="3"||a=="4"){automatic=false;candidate=-1;count=0;requestTarget(a=="home"?-1:a.toInt()-1);}
  else{server.send(400,"text/plain","Invalid command");return;}
  server.send(fault?500:200,"text/plain",fault?"PWM failed":"Command accepted");
}
void setup(){
  Serial.begin(115200);analogReadResolution(12);
  for(int i=0;i<4;i++){pinMode(LDR[i],INPUT);analogSetPinAttenuation(LDR[i],ADC_11db);}
  pinMode(PAN,OUTPUT);digitalWrite(PAN,LOW);pinMode(TILT,OUTPUT);digitalWrite(TILT,LOW);
  Wire.begin(SDA_PIN,SCL_PIN);Wire.setClock(10000);Wire.setTimeOut(30);
  WiFi.mode(WIFI_AP);bool ap=WiFi.softAP(SSID,PASSWORD);
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",PAGE);});
  server.on("/api/status",HTTP_GET,status);server.on("/api/control",HTTP_POST,control);server.begin();
  Serial.print("WiFi AP: ");Serial.println(ap?"started":"failed");Serial.print("Dashboard: http://");Serial.println(WiFi.softAPIP());
  if(!servoWrite(PAN,90))failPWM();else setPhase(BOOT_PAN);
}
void loop(){
  server.handleClient();updateMotion();unsigned long now=millis();
  if(now-lastSample>=SAMPLE_MS){lastSample=now;readLight();}
  if(now-lastSolar>=SOLAR_MS){lastSolar=now;readSolar();}
  if(now-lastPrint>=1000){lastPrint=now;Serial.printf("LDR %d %d %d %d | Pan %d Tilt %d | %s | ",light[0],light[1],light[2],light[3],pan,tilt,phaseName());if(inaOK)Serial.printf("Solar %.3f V %.2f mA %.2f mW\n",volts,milliamps,milliwatts);else Serial.println("INA219 unavailable");}
  delay(1);
}
