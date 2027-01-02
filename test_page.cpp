#include "test_page.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <string.h>

#include "clock_name.hpp"
#include "config.hpp"
#include "data_log.hpp"
#include "gps_interface.hpp"
#include "messages.hpp"
#include "time_data.hpp"
#include "time_server.hpp"
#include "update_page.hpp"
#include "watchdog.hpp"
#include "web_page.hpp"
#include "wifi_manager.hpp"

static const char STYLES[] = R"html(#s2{display:grid;gap:12px;align-content:start}section{background:#242421;border-radius:20px;padding:15px 18px;min-width:0}section h2{margin:0 0 8px;font-size:15px;font-weight:650;display:flex;align-items:center;gap:8px;min-height:22px}h2 em{margin-left:auto;font-style:normal;font-weight:400;font-size:13px;color:#b4b5aa}
h2[data-ok]:before{content:"";width:9px;height:9px;border-radius:9px;background:#f2e01e;flex:none}h2[data-ok="0"]:before{background:#e5483a}h2[data-ok="0"] em{color:#ff8a7d}
dl{margin:0;display:grid;grid-template-columns:auto 1fr;font-size:14px}dt,dd{margin:0;padding:6px 0;border-top:1px solid #3a3a35}dt{color:#b4b5aa;padding-right:14px}dd{text-align:right;font-weight:600;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
pre{margin:10px 0 0;background:#0f0f0e;border-radius:12px;padding:10px 12px;font:12px/1.6 ui-monospace,Menlo,Consolas,monospace;color:#d3d4c9;white-space:pre-wrap;overflow-wrap:anywhere}pre:empty{display:none}pre i{font-style:normal;color:#8b8c81}pre b{color:#f2e01e;font-weight:400}#ms{max-height:330px;overflow-y:auto}
.ba{position:relative;height:10px;border-radius:9px;background:#3a3a35;margin:12px 0 4px}.ba u{position:absolute;top:0;width:2px;height:10px;margin-left:-1px;background:#1b1b19}#bv{position:absolute;top:-4px;width:4px;height:18px;margin-left:-2px;border-radius:3px;background:#f2e01e}.la{display:grid;grid-template-columns:8.5% 40.300% 17.100% 12.200% 21.900%;font-size:11px;color:#b4b5aa;text-align:center;white-space:nowrap}.la span{min-width:0;display:flex;justify-content:center}
.q{display:grid;grid-template-columns:1fr 1fr;gap:8px}.q button,#cp{font-weight:600;font-size:14px;border-radius:99px;min-height:44px;box-shadow:inset 0 0 0 1.5px #8b8c81}.q .r{color:#ff8a7d;box-shadow:inset 0 0 0 1.5px #a8443a;grid-column:1/-1}.q .on{background:#f2e01e;color:#1b1b19;box-shadow:none}.q :disabled{opacity:.4;cursor:default}.q button:active,#cp:active{opacity:.75}.q p{grid-column:1/-1;margin:0;font-size:13px;color:#d3d4c9;min-height:36px}#cp{min-height:30px;padding:4px 13px;font-size:13px}
#st{margin:0 0 12px;font-size:13px;color:#b4b5aa}#st.no{color:#f7b45c}@media(min-width:1000px){body:not(.in){margin-top:9vh}.in{max-width:1440px;padding:24px 34px}.in #s2{grid-template-columns:repeat(3,minmax(0,1fr));gap:16px}.in section{padding:18px 22px}.in .l{grid-column:1/3}}</style><title>Clock test</title>
)html";

static const char BODY[] = R"html(<div id=s3 hidden><p id=st role=status></p><div id=s2><section><h2 data-ok=1>Program<em id=pe></em></h2><dl id=pl></dl></section>
<section><h2 data-ok=1>Time and WiFi<em id=te></em></h2><dl id=tl></dl></section>
<section><h2 data-ok=1>GPS<em id=ge></em></h2><dl id=gl></dl><pre id=gz></pre></section>
<section><h2 data-ok=1>Sensors<em id=se></em></h2><dl id=sl></dl></section>
<section><h2>Buttons<em>GPIO36</em></h2><dl id=bl></dl><div class=ba><u style=left:8.5%></u><u style=left:48.8%></u><u style=left:65.9%></u><u style=left:78.1%></u><i id=bv></i></div><div class=la><span>TIME</span><span>TEMP</span><span>RH%</span><span>CO2</span><span>none</span></div></section>
<section><h2>Tests</h2><div class=q id=ts><button data-t=dots>All dots</button><button data-t=alert>CO2 alert</button><button data-t=oled>Small display</button><button data-t=restart>Restart</button><button data-t=freeze class=r>Freeze the clock</button><p id=tn role=status>Freeze checks the watchdog: the clock should restart by itself after about 30 seconds.</p></div></section>
<section class=l><h2>Messages<em>since the start, h:min:s</em><button id=cp>Copy</button></h2><pre id=ms tabindex=0></pre></section>
<section><h2 data-ok=1>Saved readings<em id=re></em></h2><dl id=rl></dl></section></div></div></main>
)html";

static const char SCRIPT[] = R"html(const UNLOCK=["/test/login","test:"],NOPASS="Your WiFi has no password, so anybody could open this page. Use the USB cable to see the messages.";
const NB=["TIME","TEMP","RH%","CO2"],two=x=>String(x).padStart(2,0),clk=s=>`${s/3600|0}:${two((s/60|0)%60)}:${two(s%60)}`,span=s=>s<60?s+" s":s<3600?(s/60|0)+" min":s<86400?(s/3600|0)+" h "+((s/60|0)%60)+" min":(s/86400|0)+" d "+((s/3600|0)%24)+" h",uptime=s=>s<60?s+" s":(s<86400?"":(s/86400|0)+" d ")+(s<3600?"":((s/3600|0)%24)+" h ")+((s/60|0)%60)+" min",ago=s=>s<0?"never":span(s)+" ago",kb=b=>Math.round(b/1024)+" kB",big=n=>String(n).replace(/\B(?=(\d{3})+$)/g," ");
let ses="",num=0,want="",busy=0,timer,d,seen=0,msgs=new Map(),known=0,back=0;
// rows: [name, value], the nodes are kept so that a text being selected does not disappear
function rows(id,list){const e=$(id);while(e.childElementCount<list.length*2)e.append(document.createElement(e.childElementCount%2?"dd":"dt"));list.forEach((r,i)=>r.forEach((t,k)=>{const n=e.children[i*2+k];if(n.textContent!==String(t))n.textContent=t}))}
const head=(id,ok,t)=>{const e=$(id);e.textContent=t;e.parentNode.dataset.ok=ok?1:0},SIG=r=>r>-60?"good":r>-75?"fair":"weak",SRC={ntp:"the internet",gps:"GPS"};
function table(){const g=d.gps,[sw,co2,te,hu]=d.sensor,[dark,lv]=d.light,[bt,now,lp,ll]=d.button,bad=["crash","stuck","voltage too low"].includes(d.reason);return{
p:[!bad,bad?d.reason:"OK",[["Uptime",uptime(d.up)],["Last start",d.reason],["Version",d.version],["Free memory",kb(d.heap)],["Lowest since start",kb(d.low)],["Longest pause",(d.pause/1000).toFixed(1)+" s of "+d.limit+" s"]]],
t:[!!d.time,d.time?"OK":"no time",[["Time",d.time||"not known"],["Comes from",SRC[d.source]||(d.time?"the clock itself":"nowhere")],["From the internet",ago(d.sync)],["Time server",d.server],["Signal",d.rssi+" dBm, "+SIG(d.rssi)],["Connected",d.joins+(d.joins==1?" time":" times")]]],
g:[g.fix,g.fix?"OK":!g.lines?(g.noise?"wrong data":"no data"):g.line?"no signal":"no time",[["Sentences",big(g.lines)],["Damaged",big(g.wrong)],["GPS time",g.time||"not known"],["Last RMC",ago(g.time_s)],["Types",g.types||"none"]]],
s:[sw,sw?"OK":"no readings",[["CO2",sw?Math.round(co2)+" ppm":"--"],["Temperature",sw?te.toFixed(1)+" °C":"--"],["Humidity",sw?Math.round(hu)+" %":"--"],["Light",dark?"dark":"bright"],["GPIO39",lv+" of 4095"]]],
b:[1,"",[["Now",now<0?"no button":NB[now]],["Value",bt+" of 4095"],["Last press",lp<0?"none since the start":NB[lp]+", value "+ll]]],
r:[d.log[2]&&d.log[0]>0,!d.log[2]?"no place in flash":d.log[0]?"OK":"none yet",[["Stored",big(d.log[0])],["That is about",d.log[0]<1440?span(d.log[0]*60):(d.log[0]/1440).toFixed(1)+" days"],["Waiting to be saved",d.log[1]]]]}}
function draw(){const t=table();for(const k of"ptgsr")head(k+"e",t[k][0],t[k][1]);for(const k of"ptgsbr")rows(k+"l",t[k][2]);$("gz").textContent=d.gps.line;$("bv").style.left=Math.min(99,d.button[0]/40.95)+"%";
$("st").textContent=`${d.name}, ${d.ip}, updated every 2 seconds`;$("st").className="";$("ts").querySelector("[data-t=freeze]").disabled=!d.freeze}
function list(){const e=$("ms"),end=e.scrollHeight-e.scrollTop-e.clientHeight<30;e.replaceChildren(...[...msgs.values()].flatMap(([n,at,x,t])=>{const i=document.createElement("i"),b=document.createElement(/Alert|lost|stuck|crash|rror|fail|Could not|No /.test(t)?"b":"span");i.textContent=clk(at)+" ";b.textContent=t+(x>1?` (${x} times)`:"")+"\n";return[i,b]}));if(end)e.scrollTop=e.scrollHeight}
function unlocked(r){ses=r.session;num=0;$("s1").hidden=1;$("s3").hidden=0;document.body.classList.add("in");tick()}
async function post(p,q){const c=new AbortController,t=setTimeout(()=>c.abort(),5000);try{const r=await fetch(p,{method:"POST",body:new URLSearchParams(q),signal:c.signal});if(!r.ok)throw 0;return await r.json()}finally{clearTimeout(t)}}
// one request at a time, because their numbers have to grow
async function tick(){if(busy)return;busy=1;clearTimeout(timer);const t=want;want="";try{let r;for(let i=0;i<2;i++){num++;r=await post("/test/state",{s:ses,n:num,do:t,first:known,code:hmac(pass,`test:${ses}:${num}:${t}`)});if(r.result!="login")break;
// the clock has restarted, or this page was open in too many places
info=0;const p=await prove(pass);if(p.result=="wrong"){location.reload();return}if(p.result!="ok")throw 0;ses=p.session;num=0}
if(r.result!="ok")throw 0;if(d&&r.up<d.up&&back){note(`The clock is back after ${Math.round((Date.now()-back)/1000)} s. Last start: ${r.reason}.`);back=0}
if(r.last<known){msgs.clear();known=0;want=want||"";setTimeout(tick,50)}else{let some=0;for(const m of r.messages){const o=msgs.get(m[0]);if(!o||o[2]!=m[2]||o[1]!=m[1]){msgs.set(m[0],m);some=1}known=Math.max(known,m[0])}while(msgs.size>200)msgs.delete(msgs.keys().next().value);if(some)list()}
d=r;seen=Date.now();draw();if(t)note(r.did?DID[t]:"The clock is busy with something else. Try again in a moment.");if(t&&r.did&&(t=="restart"||t=="freeze"))back=Date.now()}
catch(e){if(t&&!back)note("No answer from the clock. Try again.");$("st").textContent=seen?`No answer from the clock for ${span(Math.round((Date.now()-seen)/1000))}. Trying again.`:LOST;$("st").className="no"}
busy=0;clearTimeout(timer);if(!document.hidden)timer=setTimeout(tick,want?0:2000)}
document.addEventListener("visibilitychange",()=>{if(ses&&!document.hidden)tick()});
const DID={dots:"Look at the matrix: all dots turn yellow for 3 seconds, then black.",alert:"The matrix shows the CO2 alert for 20 seconds.",oled:"All pixels of the small display light up for 4 seconds.",restart:"The clock is restarting. This page connects again by itself.",freeze:"The clock has stopped. It should restart by itself after about 30 seconds."},note=t=>$("tn").textContent=t;
// a restart needs two taps
let arm,armt;const unarm=()=>{if(arm){arm.classList.remove("on");arm.textContent=arm.dataset.n;arm=0}};
$("ts").onclick=e=>{const b=e.target.closest("button");if(!b)return;const t=b.dataset.t;clearTimeout(armt);if((t=="restart"||t=="freeze")&&arm!=b){unarm();arm=b;b.dataset.n=b.textContent;b.classList.add("on");b.textContent="Tap again";armt=setTimeout(unarm,4000);return}unarm();want=t;note("Asking the clock...");tick()};
// http pages have no clipboard of their own
$("cp").onclick=()=>{const t=table(),a=document.createElement("textarea"),N={p:"Program",t:"Time and WiFi",g:"GPS",s:"Sensors",b:"Buttons",r:"Saved readings"};a.value=Object.keys(N).map(k=>N[k]+(t[k][1]?": "+t[k][1]:"")+"\n"+t[k][2].map(r=>"  "+r.join(": ")).join("\n")).join("\n")+(d.gps.line?"\n"+d.gps.line:"")+"\nMessages\n"+$("ms").textContent;a.style="position:fixed;top:0;opacity:0";document.body.append(a);a.select();a.setSelectionRange(0,a.value.length);const ok=document.execCommand("copy");a.remove();$("cp").textContent=ok?"Copied":"Not copied";setTimeout(()=>$("cp").textContent="Copy",2000)};
)html";

static TestState (*clock_state)() = nullptr;
static bool (*run_test)(ClockTest test) = nullptr;

// Pages that have given the right password. The request numbers only grow.
struct Session {
  String id;
  uint32_t number;
  unsigned long used_ms;
};
static Session sessions[3];

static bool restart_waits = false;
static ClockTest waiting_restart;
static unsigned long waiting_since_ms = 0;

void test_page_init(TestState (*state)(), bool (*run)(ClockTest test)) {
  clock_state = state;
  run_test = run;
}

void test_page_send(WebServer &server) { web_send_page(server, "TEST", STYLES, BODY, SCRIPT, false, true); }

void test_page_login(WebServer &server) {
  const char *result = update_page_check(server, "test:");
  if (strcmp(result, "ok") != 0) {
    update_page_answer(server, result);
    return;
  }
  // in place of the one not used for the longest time
  Session *session = &sessions[0];
  for (Session &other : sessions) {
    if (session->id.isEmpty()) break;
    if (other.id.isEmpty() || millis() - other.used_ms > millis() - session->used_ms) session = &other;
  }
  char id[33];
  for (int i = 0; i < 4; i += 1) snprintf(id + 8 * i, 9, "%08lx", (unsigned long)esp_random());
  *session = {id, 0, millis()};
  update_page_answer(server, "ok", id);
}

static bool is_allowed(WebServer &server, const String &action) {
  String id = server.arg("s"), number = server.arg("n");
  if (id.length() != 32 || number.isEmpty() || number.length() > 9) return false;
  for (size_t i = 0; i < number.length(); i += 1) {
    if (number[i] < '0' || number[i] > '9') return false;
  }
  for (Session &session : sessions) {
    if (!(session.id == id)) continue;
    if ((uint32_t)number.toInt() <= session.number) return false;
    String message = "test:" + id + ":" + number + ":" + action;
    if (!wifi_password_proves(message, server.arg("code"))) {
      // nobody may guess the password here
      session.id = "";
      return false;
    }
    session.number = number.toInt();
    session.used_ms = millis();
    return true;
  }
  return false;
}

static bool start_test(const String &action) {
  static const char *const NAMES[] = {"dots", "alert", "oled", "restart", "freeze"};
  for (int i = 0; i < 5; i += 1) {
    if (!(action == NAMES[i])) continue;
    ClockTest test = (ClockTest)i;
    if (restart_waits || run_test == nullptr) return false;
    if (test == TEST_FREEZE && !watchdog_is_running()) return false;
    if (test == TEST_RESTART || test == TEST_FREEZE) {
      restart_waits = true;
      waiting_restart = test;
      waiting_since_ms = millis();
    } else if (!run_test(test)) {
      return false;
    }
    message("[Test] Started from the page: " + action);
    return true;
  }
  return false;
}

void test_page_update() {
  if (!restart_waits || millis() - waiting_since_ms < UPDATE_RESTART_DELAY_MS) return;
  restart_waits = false;
  // somebody has just used the page, so this program works and the previous one must not come back
  update_page_confirm();
  data_log_save();
  run_test(waiting_restart);
}

static long seconds_since(unsigned long when_ms) { return when_ms == 0 ? -1 : (long)((millis() - when_ms) / 1000); }

void test_page_state(WebServer &server) {
  String action = server.arg("do");
  server.sendHeader("Cache-Control", "no-store");
  if (clock_state == nullptr || !is_allowed(server, action)) {
    server.send(200, "application/json", "{\"result\":\"login\"}");
    return;
  }
  bool did = !action.isEmpty() && start_test(action);

  TestState state = clock_state();
  GpsStats gps = gps_stats();
  unsigned long fix_ms = gps_time_ms;
  char time_text[9] = "";
  if (got_time_at_all) {
    struct tm now;
    time_t seconds = time(nullptr);
    localtime_r(&seconds, &now);
    strftime(time_text, sizeof(time_text), "%H:%M:%S", &now);
  }

  char text[400];
  String body;
  body.reserve(4096);
  snprintf(text, sizeof(text),
    "{\"result\":\"ok\",\"did\":%d,\"version\":\"" FIRMWARE_VERSION "\",\"up\":%lu,\"reason\":\"%s\",\"heap\":%lu,\"low\":%lu,\"pause\":%lu,\"limit\":%d,\"freeze\":%d,",
    did, (unsigned long)(esp_timer_get_time() / 1000000), watchdog_start_reason(), (unsigned long)ESP.getFreeHeap(),
    (unsigned long)ESP.getMinFreeHeap(), watchdog_longest_pause_ms(), WATCHDOG_MS / 1000, watchdog_is_running());
  body += text;
  snprintf(text, sizeof(text), "\"time\":\"%s\",\"source\":\"%s\",\"sync\":%ld,\"server\":\"%s\",\"rssi\":%d,\"joins\":%d,\"name\":\"%s\",\"ip\":\"%s\",",
    time_text, time_source == NTP ? "ntp" : time_source == GPS ? "gps" : "", state.internet_time_s, TIME_SERVERS[time_server_chosen()].host,
    (int)WiFi.RSSI(), wifi_connections(), clock_name().c_str(), WiFi.localIP().toString().c_str());
  body += text;
  // the time from GPS as local time, also when the clock uses the internet
  bool fix = fix_ms != 0 && millis() - fix_ms < 5000;
  char gps_text[32] = "";
  if (fix) {
    struct tm now;
    time_t seconds = gps_time_s + (millis() - fix_ms) / 1000;
    localtime_r(&seconds, &now);
    strftime(gps_text, sizeof(gps_text), now.tm_mday < 10 ? "%H:%M:%S,%e %b %Y" : "%H:%M:%S, %e %b %Y", &now);
  }
  snprintf(text, sizeof(text), "\"gps\":{\"fix\":%s,\"time\":\"%s\",\"lines\":%lu,\"wrong\":%lu,\"noise\":%lu,\"time_s\":%ld,\"types\":\"%s\",\"line\":",
    fix ? "true" : "false", gps_text, (unsigned long)gps.sentences, (unsigned long)gps.damaged,
    (unsigned long)gps.noise, seconds_since(gps.last_time_ms), gps.types);
  body += text;
  web_add_json_text(body, gps.time_line);
  snprintf(text, sizeof(text), "},\"sensor\":[%d,%.0f,%.1f,%.0f],\"light\":[%d,%d],\"button\":[%d,%d,%d,%d],\"log\":[%lu,%d,%d],\"last\":%lu,\"messages\":",
    state.sensor_works, state.sensor_works ? state.co2 : 0, state.sensor_works ? state.temperature : 0, state.sensor_works ? state.humidity : 0,
    state.dark, state.light_level, state.button_level, state.pressed, state.last_press, state.last_press_level,
    (unsigned long)data_log_count(), data_log_waiting(), data_log_has_flash(), (unsigned long)messages_last());
  body += text;
  messages_add_json(body, strtoul(server.arg("first").c_str(), nullptr, 10));
  body += '}';
  server.send(200, "application/json", body);
}
