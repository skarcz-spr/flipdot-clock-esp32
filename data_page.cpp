#include "data_page.hpp"

#include <Arduino.h>
#include <algorithm>
#include <time.h>

#include "co2_alert.hpp"
#include "config.hpp"
#include "data_log.hpp"

static const char PAGE[] = R"html(<!DOCTYPE html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Clock data</title><style>
*{box-sizing:border-box}[hidden]{display:none!important}html{background:#1b1b19;color-scheme:dark}
body{margin:0 auto;max-width:430px;min-height:100vh;min-height:100svh;padding:14px 18px 18px;color:#f1f1ea;font:16px/1.35 system-ui,sans-serif;display:flex;flex-direction:column;-webkit-tap-highlight-color:transparent}
button,a{font:inherit;color:inherit;border:0;background:none;cursor:pointer;text-decoration:none}button:focus-visible,a:focus-visible,.c:focus-visible{outline:2px solid #f1f1ea;outline-offset:2px}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:14px}h1{font-size:17px;font-weight:650;margin:0}main{display:contents}
#q{display:inline-flex;align-items:center;gap:7px;min-height:40px;padding:9px 15px;border-radius:99px;font-size:14px;white-space:nowrap;box-shadow:inset 0 0 0 1.5px #8b8c81}#q svg{width:16px}#q.on{background:#f2e01e;color:#1b1b19;box-shadow:none;font-weight:650}
.h{display:flex;align-items:flex-end;justify-content:space-between;gap:10px}.h b{font-size:62px;line-height:.95;font-weight:700;letter-spacing:-.035em}.h i{font-style:normal;font-size:19px;color:#b4b5aa;margin-left:6px}
.t{font-size:14px;color:#b4b5aa;margin-bottom:5px}.r{text-align:right;font-size:13px;line-height:1.6;color:#b4b5aa}.r em{font-style:normal;color:#f1f1ea;font-weight:600;margin-left:5px}
.p{display:flex;align-items:center;gap:20px;margin:-4px 0 2px}.a{position:relative;width:190px;flex:none}.a svg{display:block}.a div{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}.a b{font-size:46px;font-weight:700;letter-spacing:-.035em;line-height:1}.a small{color:#b4b5aa;font-size:14px}
b,strong,table,.r{font-variant-numeric:tabular-nums}table{flex:1;border-collapse:collapse}th{font-size:13px;font-weight:650;text-align:left;padding:0 0 5px;border-bottom:1px solid #3d3d38;width:50%}td{padding:0;white-space:nowrap;font-size:17px;font-weight:650;line-height:1.2}.n td{font-size:12px;font-weight:400;color:#b4b5aa;padding-top:7px}
.s{display:flex;align-items:center;gap:7px;font-size:14px;margin:4px 0 2px;min-height:20px}.s svg{width:15px;flex:none}
.g{flex:1 0 150px;position:relative;margin:0 -6px}.g p{margin:0;padding:50px 6px;text-align:center;color:#b4b5aa}.c{position:absolute;inset:0;width:100%;height:100%;touch-action:pan-y}text{fill:#b4b5aa;font:11px system-ui,sans-serif}
.b{display:flex;margin:8px 0 12px}.b button{flex:1;padding:9px 0;border-radius:99px;font-size:14px;color:#b4b5aa}.b [aria-pressed=true]{background:#f1f1ea;color:#1b1b19;font-weight:650}
.k{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.k button{background:#242421;border-radius:18px;padding:11px;text-align:left}.k [aria-pressed=true]{background:#33332c;box-shadow:inset 0 0 0 1.5px #f2e01e}.k span{display:block;font-size:12px;color:#b4b5aa}.k strong{font-size:16px;font-weight:650;white-space:nowrap}
.d{display:flex;align-items:center;justify-content:center;gap:9px;font-weight:650;padding:15px;border-radius:18px;background:#f2e01e;color:#1b1b19;margin-top:10px}.d svg{width:17px}.d:active,.k button:active,#q:active{opacity:.75}
#n{color:#b4b5aa;font-size:13px;text-align:center;margin-top:8px}.o{margin:auto 0;text-align:center}.o h2{font-size:26px;margin:18px 0 8px}.o p{color:#b4b5aa;margin:0 auto 12px;max-width:290px}@media(max-width:385px){.p{gap:14px}.a{width:150px}.a b{font-size:36px}.a small{font-size:12px}}@media(max-width:345px){td{font-size:14px}.k button{padding:10px 9px}.k strong{font-size:14px}}</style>
<header><h1>Clock data</h1><button id=q><svg viewBox="0 0 18 18" fill=none stroke=currentColor stroke-width=2.2 stroke-linecap=round aria-hidden=true><path d="M9 2v6.5M5 4.6a6.3 6.3 0 1 0 8 0"/></svg>Disconnect</button></header>
<main id=m><div class=p id=p><div class=a id=a></div><table id=w></table></div><div class=h id=h hidden><div><div class=t id=t></div><b id=v></b><i id=u></i></div><div class=r id=r></div></div>
<div class=s id=s role=status>Loading...</div><div class=g id=g></div>
<div class=b id=b><button data-h=24>24 hours</button><button data-h=168>7 days</button><button data-h=720>30 days</button></div>
<div class=k id=k><button data-i=0><span>CO2</span><strong>--</strong></button><button data-i=1><span>Temperature</span><strong>--</strong></button><button data-i=2><span>Humidity</span><strong>--</strong></button></div>
<a class=d id=d href=/clock.csv download><svg viewBox="0 0 18 18" fill=none stroke=currentColor stroke-width=2.4 stroke-linecap=round stroke-linejoin=round aria-hidden=true><path d="M9 2v9M5 7.5l4 4 4-4M2 16h14"/></svg><span>Download CSV</span></a><div id=n hidden>No file? Open http://192.168.4.1 in Safari or Chrome.</div></main>
<script>
const $=i=>document.getElementById(i),B=$("b"),K=$("k"),G=$("g"),S=$("s"),Q=$("q"),Y1="#f2e01e",WH="#f1f1ea",p2=x=>String(x).padStart(2,0),MN="Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split(" "),
hm=t=>{t=new Date(t);return p2(t.getHours())+":"+p2(t.getMinutes())},dm=t=>{t=new Date(t);return t.getDate()+" "+MN[t.getMonth()]},M=[["CO2","ppm",0],["Temperature","\u00b0C",1],["Humidity","%",0]],
WARN=`<svg viewBox="0 0 20 18"><path d="M10 0L20 18H0z" fill="${Y1}"/><path d="M10 6v6M10 14.2v.1" stroke="#1b1b19" stroke-width="2.4" stroke-linecap="round"/></svg>`,
OK=`<svg viewBox="0 0 20 18"><path d="M2 9l5 6L18 3" fill="none" stroke="${Y1}" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/></svg>`;
let H=24,one=0,d,z,lost=0,busy=0,wait=0,rest=()=>{};
async function load(h,auto){H=h;for(const q of B.children)q.setAttribute("aria-pressed",+q.dataset.h==h);wait++;
try{const get=async()=>(await fetch("/data?h="+h+(auto?"&auto=1":""))).json();let q=await get();
if(!q.known){await fetch("/time",{method:"POST",body:new URLSearchParams({ms:Date.now()})});q=await get()}
if(h==H){d=q;lost=0;if(!auto||!busy)draw()}}
catch(e){if(h==H){lost=1;d?draw():S.textContent="No connection with the clock. Connect to its network and reload the page."}}wait--}
// nothing newer than 5 minutes: the sensor does not work
function draw(){const L=d.last;z=L&&d.now-L[0]<=5?[L[1],L[2]/10,L[3]]:null;busy=0;
[...K.children].forEach((e,i)=>{e.setAttribute("aria-pressed",i==one);e.lastChild.textContent=z?z[i].toFixed(M[i][2])+" "+M[i][1]:"--"});
$("p").hidden=one;$("h").hidden=!one;if(!one)top3();state();one?line():bars()}
function state(){const A=d.limit;S.innerHTML=lost?"No connection with the clock. Data from "+hm(d.now*6e4)+".":!z?d.last?`No new readings since ${dm(d.last[0]*6e4)}, ${hm(d.last[0]*6e4)}.`:"":one||!A?"":z[0]>A?WARN+`Above your ${A} ppm alert. Open a window.`:OK+`Below your ${A} ppm alert`}
function top3(){const A=d.limit,P=v=>{const a=(150+Math.max(0,Math.min(1,(v-400)/1600))*240)*Math.PI/180;return[113+96*Math.cos(a),104+96*Math.sin(a)]},arc=(v,c)=>`<path d="M${P(400)}A96 96 0 ${v>1600?1:0} 1 ${P(v)}" fill=none stroke="${c}" stroke-width=15 stroke-linecap=round />`,q=P(A),k=x=>[113+(q[0]-113)*x,104+(q[1]-104)*x];
$("a").innerHTML=`<svg viewBox="0 0 226 172" aria-hidden=true>${arc(2000,"#33332c")}${z?arc(Math.max(401,Math.min(2000,z[0])),Y1):""}${A?`<path d="M${k(.88)}L${k(1.12)}" stroke="${WH}" stroke-width=3 stroke-linecap=round />`:""}<text x=30 y=170 text-anchor=middle>400</text><text x=196 y=170 text-anchor=middle>2000</text></svg><div><small>CO2 now</small><b>${z?z[0]:"--"}</b><small>ppm</small></div>`;
const du=m=>m<60?m+" min":m<600?Math.floor(m/60)+"h "+p2(m%60)+"m":Math.round(m/60)+" h",row=(n,k,f=x=>x)=>`<tr class=n><td colspan=2>${n}<tr>`+[0,1].map(i=>`<td>${d.avg[i]<0?"\u2013":f(d[k][i])}`).join("");
$("w").innerHTML=`<tr><th>${d.day[0]}\u2013${d.day[1]}<th>${H==24?"24 h":"All day"}`+row("Average","avg")+(A?row("Alerts","alerts")+row("Above alert","above",du):row("Highest","top"))}
// grid with labels, common for both charts
function grid(lo,hi,lines,skip){const W=G.clientWidth,h=G.clientHeight,t1=d.now*6e4,t0=t1-H*36e5,L=6,R=W-40,T=10,Z=h-22,X=t=>L+(t-t0)/(t1-t0)*(R-L),Y=q=>Z-(q-lo)/(hi-lo)*(Z-T);let s="";
for(const q of lines)s+=`<path d="M${L} ${Y(q)}H${R}" stroke="#30302c"/>`+(skip&&Math.abs(Y(q)-Y(skip))<12?"":`<text x="${R+8}" y="${Y(q)+4}">${q}</text>`);
const c=new Date(t0);c.setHours(H==24?Math.ceil((c.getHours()+1)/6)*6:24,0,0,0);for(;c<=t1;H==24?c.setHours(c.getHours()+6):c.setDate(c.getDate()+(H==168?2:7)))if(X(+c)<R-10)s+=`<text x="${Math.max(X(+c),22)}" y="${h-5}" text-anchor="middle">${H==24?hm(c):dm(c)}</text>`;
return{W,h,t0,t1,L,R,T,Z,X,Y,s}}
function show(C,s,n,pick,count,at){G.innerHTML=`<svg class=c tabindex=0 role=img aria-label="${n}" viewBox="0 0 ${C.W} ${C.h}">${C.s}${s}</svg>`;const c=G.firstChild;let i=count-1;
const go=j=>{i=Math.max(0,Math.min(count-1,j));busy=1;pick(i)};rest=()=>{busy=0;i=count-1;pick(-1)};
c.onpointermove=c.onpointerdown=e=>go(at(C.t0+(e.clientX-c.getBoundingClientRect().left-C.L)/(C.R-C.L)*(C.t1-C.t0)));c.onpointerleave=c.onpointercancel=c.onblur=()=>rest();
c.onkeydown=e=>{const q={ArrowLeft:-1,ArrowRight:1}[e.key];if(q){e.preventDefault();go(i+(busy?q:0))}};return c}
const none=()=>{G.innerHTML="<p>No readings from this time yet.</p>";rest=()=>{}};
function bars(){const b=d.bars,N=b.length,A=d.limit,mx=Math.max(...b);if(mx<=0)return none();
const st=mx>10000?5000:mx>4000?2000:1000,hi=Math.max(2000,Math.ceil(mx/st)*st),g=hi==2000?G.clientHeight<170?[0,1000,2000]:[0,500,1000,2000]:Array.from({length:hi/st+1},(_,i)=>i*st),C=grid(0,hi,g,A),w=(C.R-C.L)/N,at=i=>C.t0+(C.t1-C.t0)*i/N;let s="";
if(H==24){const e=new Date(C.t1);e.setHours(0,0,0,0);const x=C.X(+e),x8=C.X(d.from*6e4),x20=C.X(Math.min(d.now,d.to)*6e4);
if(x>=C.L)s+=`<path d="M${x} ${C.T}V${C.Z}" stroke="#77786e" stroke-dasharray="1 4" stroke-linecap="round"/>`+(x-C.L>62?`<text x="${x-6}" y="${C.T+3}" text-anchor="end">Yesterday</text>`:"")+(C.R-x>45?`<text x="${x+6}" y="${C.T+3}">Today</text>`:"");
if(x20-x8>4)s+=`<path d="M${x8+1.5} ${C.Z+4}H${x20-1.5}" stroke="${WH}" stroke-width="2" stroke-linecap="round"/>`}
s+=b.map((q,i)=>`<rect x="${(C.L+i*w+1.5).toFixed(1)}" width="${(w-3).toFixed(1)}" y="${C.Y(Math.max(0,q)).toFixed(1)}" height="${(C.Z-C.Y(Math.max(0,q))).toFixed(1)}" rx="${Math.min(4,w/2-1.5).toFixed(1)}" fill="${!A?"#a89d2a":q>A?Y1:"#5e5b34"}"/>`).join("");
if(A)s+=`<path d="M${C.L} ${C.Y(A)}H${C.R}" stroke="${WH}" stroke-dasharray="2 5" stroke-linecap="round" stroke-width="1.5"/><text x="${C.R+8}" y="${C.Y(A)+4}" style="fill:${WH};font-weight:650">${A}</text>`;
const c=show(C,s,"Highest CO2 over time",i=>{if(i<0)state();else S.innerHTML=`<span>${H==24?hm(at(i))+"\u2013"+hm(at(i+1)):H==168?dm(at(i))+", "+hm(at(i))+"\u2013"+hm(at(i+1)):dm(at(i))+" \u2013 "+dm(at(i+1))}: ${b[i]<0?"no readings":`up to <b>${b[i]} ppm</b>`}</span>`;
c.querySelectorAll("rect").forEach((e,j)=>e.style.opacity=i<0||i==j?1:.45)},N,t=>Math.floor((t-C.t0)/(C.t1-C.t0)*N))}
function line(){const D=d.rows.map(r=>[r[0]*6e4,r[1],r[2]/10,r[3]]),[n,u,dec]=M[one],k=one+1,f=q=>q.toFixed(dec),s1=one==1?10:1;$("u").textContent=u;$("t").textContent=n+" now";$("v").textContent=z?f(z[one]):"--";$("r").innerHTML="";
if(!D.length)return none();$("r").innerHTML=`max<em>${f(d.max[one]/s1)}</em><br>min<em>${f(d.min[one]/s1)}</em>`;
const v=D.map(r=>r[k]);let lo=Math.min(...v),hi=Math.max(...v);if(hi-lo<3){lo-=1.5;hi+=1.5}const st=[1,2,5,10,20,50].find(s=>(hi-lo)/s<=4)||50;lo=Math.floor(lo/st)*st;hi=Math.ceil(hi/st)*st;
const g=[];for(let q=lo;q<=hi;q+=st)g.push(q);const C=grid(lo,hi,g),{X,Y,Z,T}=C;let w="",a="",f0;
D.forEach((r,i)=>{const gap=!i||r[0]-D[i-1][0]>d.step*15e4,x=X(r[0]).toFixed(1),y=Y(r[k]).toFixed(1);if(gap){if(i)a+=`V${Z}H${f0}Z`;f0=x;a+=`M${x} ${Z}V${y}`;w+=`M${x} ${y}h.1`}else{w+=`L${x} ${y}`;a+=`L${x} ${y}`}});a+=`V${Z}H${f0}Z`;
show(C,`<defs><linearGradient id=e x2=0 y2=1><stop stop-color=${Y1} stop-opacity=.32 /><stop offset=1 stop-color=${Y1} stop-opacity=0 /></linearGradient></defs><path d="${a}" fill="url(#e)"/><path d="${w}" fill="none" stroke="${Y1}" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round"/><g id=x></g>`,n+" over time",i=>{
const r=D[i<0?D.length-1:i];$("t").textContent=i<0?n+" now":dm(r[0])+", "+hm(r[0]);$("v").textContent=i<0?z?f(z[one]):"--":f(r[k]);
$("x").innerHTML=(i<0?"":`<path d="M${X(r[0])} ${T}V${Z}" stroke="#b4b5aa"/>`)+`<circle cx="${X(r[0])}" cy="${Y(r[k])}" r="10" fill="${Y1}" fill-opacity=".22"/><circle cx="${X(r[0])}" cy="${Y(r[k])}" r="5" fill="${Y1}" stroke="#1b1b19" stroke-width="2"/>`},
D.length,t=>{let i=0;D.forEach((r,j)=>{if(Math.abs(r[0]-t)<Math.abs(D[i][0]-t))i=j});return i});rest()}
B.onclick=e=>{if(e.target.dataset.h)load(+e.target.dataset.h)};K.onclick=e=>{const q=e.target.closest("[data-i]");if(q){one=+q.dataset.i;if(d)draw()}};onresize=()=>d&&draw();
$("d").onclick=()=>{$("n").hidden=0;if(d)draw()};
const again=()=>{if(!document.hidden&&!wait)load(H,1)},timer=setInterval(again,6e4);document.addEventListener("visibilitychange",again);
// two taps, so that nobody disconnects by accident
const QT=Q.innerHTML;let qt;const calm=()=>{Q.classList.remove("on");Q.innerHTML=QT;Q.disabled=false};
Q.onclick=async()=>{clearTimeout(qt);if(!Q.classList.contains("on")){Q.classList.add("on");Q.textContent="Tap again to disconnect";qt=setTimeout(calm,4000);return}
Q.disabled=true;Q.textContent="Disconnecting...";try{if(!(await fetch("/disconnect",{method:"POST"})).ok)throw 0}catch(e){lost=1;calm();d?draw():0;return}
clearInterval(timer);document.removeEventListener("visibilitychange",again);onresize=null;Q.remove();H=0;$("m").outerHTML=`<div class=o role=status><svg width=64 height=64 viewBox="0 0 64 64"><circle cx=32 cy=32 r=30 fill=#33332c /><path d="M20 33l8 9 17-20" fill=none stroke=${Y1} stroke-width=5 stroke-linecap=round stroke-linejoin=round /></svg><h2>Disconnected</h2><p>The clock shows the time again. Your phone goes back to its usual WiFi.</p><p>To see the data again, hold the RH% button for 5 seconds.</p></div>`};
load(24);
</script></html>)html";

void data_page_send(WebServer &server) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", PAGE);
}

static bool time_is_known(uint32_t now) { return now >= 1735689600 / 60; }

struct Point {
  uint32_t co2, temp10, humidity, n;
};
static const int N_POINTS = 240;
static const int MAX_BARS = 30;

struct Co2Stats {
  uint32_t sum, n;
  int max;
  int minutes_above; // the threshold
  int n_alerts;      // those that began in this time
};
enum { DAY, ALL };

struct Summary {
  Point points[N_POINTS];
  uint32_t start, end, step; // minutes
  int min[3], max[3];

  int bars[MAX_BARS]; // the highest CO2, or -1
  uint32_t bar_step;  // minutes

  Co2Stats co2[2]; // DAY, ALL
  bool one_day;    // DAY is only from day_start to day_end, not from every day
  uint32_t day_start, day_end;
  uint32_t quarter; // the last checked one
  bool quarter_in_day;

  LogEntry last;
  bool has_last;

  // the same rules as in co2_alert.cpp, but there is one reading per minute
  uint16_t window[CO2_ALERT_WINDOW_MS / 60000];
  uint32_t n_window;
  bool alert;
};

// Returns true when an alert begins
static bool follow_alert(Summary &sum, const LogEntry &entry) {
  const uint32_t size = sizeof(sum.window) / sizeof(sum.window[0]);
  // after a longer break the clock starts from the beginning
  if (sum.has_last && entry.minute > sum.last.minute + 5) {
    sum.n_window = 0;
    sum.alert = false;
  }
  sum.window[sum.n_window % size] = entry.co2;
  sum.n_window += 1;

  int threshold = co2_alert_threshold();
  if (threshold == 0 || sum.n_window < size) return false;

  uint16_t sorted[size];
  std::copy(sum.window, sum.window + size, sorted);
  std::sort(sorted, sorted + size);
  int typical = (sorted[(size - 1) / 2] + sorted[size / 2]) / 2;

  if (typical > threshold) {
    bool begins = !sum.alert;
    sum.alert = true;
    return begins;
  }
  if (typical <= threshold - CO2_ALERT_HYSTERESIS) sum.alert = false;
  return false;
}

static bool is_in_day(Summary &sum, uint32_t minute) {
  if (sum.one_day) return minute >= sum.day_start && minute < sum.day_end;
  // Converting the time is slow, so it is done once for every 15 minutes
  if (minute / 15 != sum.quarter) {
    sum.quarter = minute / 15;
    time_t seconds = (time_t)minute * 60;
    struct tm local;
    localtime_r(&seconds, &local);
    sum.quarter_in_day = local.tm_hour >= DATA_DAY_START && local.tm_hour < DATA_DAY_END;
  }
  return sum.quarter_in_day;
}

static void add_to_stats(Co2Stats &stats, int co2, bool alert_begins) {
  stats.sum += co2;
  stats.n += 1;
  stats.max = std::max(stats.max, co2);
  int threshold = co2_alert_threshold();
  if (threshold != 0 && co2 > threshold) stats.minutes_above += 1;
  if (alert_begins) stats.n_alerts += 1;
}

static bool add_to_summary(const LogEntry &entry, void *context) {
  Summary &sum = *(Summary *)context;
  if (entry.minute > sum.end) return true;

  // earlier readings only tell if there was already an alert at the start
  bool alert_begins = follow_alert(sum, entry);
  sum.last = entry;
  sum.has_last = true;
  if (entry.minute <= sum.start) return true;

  Point &point = sum.points[(entry.minute - sum.start - 1) / sum.step];
  point.co2 += entry.co2;
  point.temp10 += entry.temp10 + 400; // never negative
  point.humidity += entry.humidity;
  point.n += 1;

  int values[3] = {entry.co2, entry.temp10, entry.humidity};
  for (int i = 0; i < 3; i += 1) {
    if (values[i] < sum.min[i]) sum.min[i] = values[i];
    if (values[i] > sum.max[i]) sum.max[i] = values[i];
  }

  int &bar = sum.bars[(entry.minute - sum.start - 1) / sum.bar_step];
  bar = std::max(bar, (int)entry.co2);
  add_to_stats(sum.co2[ALL], entry.co2, alert_begins);
  if (is_in_day(sum, entry.minute)) add_to_stats(sum.co2[DAY], entry.co2, alert_begins);
  return true;
}

// The latest day that has already begun, for example today from 8 to 20
static void find_day(Summary &sum) {
  time_t seconds = (time_t)sum.end * 60;
  struct tm local;
  localtime_r(&seconds, &local);
  if (local.tm_hour < DATA_DAY_START) local.tm_mday -= 1;
  local.tm_min = 0;
  local.tm_sec = 0;
  struct tm day_end = local;
  local.tm_hour = DATA_DAY_START;
  local.tm_isdst = -1;
  day_end.tm_hour = DATA_DAY_END;
  day_end.tm_isdst = -1;
  sum.day_start = mktime(&local) / 60;
  sum.day_end = mktime(&day_end) / 60;
}

static void add_pair(String &body, const char *name, int day, int all) {
  char text[64];
  snprintf(text, sizeof(text), "\"%s\":[%d,%d],", name, day, all);
  body += text;
}

static int average(const Co2Stats &stats) { return stats.n == 0 ? -1 : (stats.sum + stats.n / 2) / stats.n; }

void data_page_send_json(WebServer &server) {
  static Summary sum; // too big for the stack
  int hours = server.arg("h").toInt();
  if (hours != 168 && hours != 720) hours = 24;
  int n_bars = hours == 24 ? 24 : hours == 168 ? 28 : 30;

  uint32_t now = time(nullptr) / 60;
  bool known = time_is_known(now);
  sum = {};
  sum.end = now;
  sum.start = known ? now - hours * 60 : now;
  sum.step = hours * 60 / N_POINTS;
  sum.bar_step = hours * 60 / n_bars;
  sum.one_day = hours == 24;
  for (int i = 0; i < 3; i += 1) {
    sum.min[i] = 32767;
    sum.max[i] = -32768;
  }
  for (int &bar : sum.bars) bar = -1;
  if (known) {
    find_day(sum);
    data_log_for_each(add_to_summary, &sum, sum.start - 24 * 60);
  }

  char text[200];
  snprintf(text, sizeof(text), "{\"known\":%d,\"now\":%lu,\"step\":%lu,\"limit\":%d,\"from\":%lu,\"to\":%lu,\"min\":[%d,%d,%d],\"max\":[%d,%d,%d],",
    known, (unsigned long)now, (unsigned long)sum.step, co2_alert_threshold(), (unsigned long)sum.day_start, (unsigned long)sum.day_end,
    sum.min[0], sum.min[1], sum.min[2], sum.max[0], sum.max[1], sum.max[2]);
  String body = text;
  const Co2Stats &day = sum.co2[DAY], &all = sum.co2[ALL];
  add_pair(body, "day", DATA_DAY_START, DATA_DAY_END);
  add_pair(body, "avg", average(day), average(all));
  add_pair(body, "top", day.max, all.max);
  add_pair(body, "alerts", day.n_alerts, all.n_alerts);
  add_pair(body, "above", day.minutes_above, all.minutes_above);
  if (sum.has_last) {
    snprintf(text, sizeof(text), "\"last\":[%lu,%d,%d,%d],", (unsigned long)sum.last.minute, sum.last.co2, sum.last.temp10, sum.last.humidity);
    body += text;
  }
  body += "\"bars\":[";
  for (int i = 0; i < n_bars; i += 1) {
    snprintf(text, sizeof(text), "%s%d", i == 0 ? "" : ",", sum.bars[i]);
    body += text;
  }
  body += "],\"rows\":[";
  bool first = true;
  for (int i = 0; i < N_POINTS; i += 1) {
    const Point &point = sum.points[i];
    if (point.n == 0) continue;
    // the last point must not be in the future
    uint32_t minute = sum.start + 1 + i * sum.step + sum.step / 2;
    snprintf(text, sizeof(text), "%s[%lu,%lu,%d,%lu]", first ? "" : ",", (unsigned long)(minute > now ? now : minute),
      (unsigned long)((point.co2 + point.n / 2) / point.n), (int)((point.temp10 + point.n / 2) / point.n) - 400,
      (unsigned long)((point.humidity + point.n / 2) / point.n));
    body += text;
    first = false;
  }
  body += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

struct CsvWriter {
  WebServer *server;
  void (*on_progress)(int percent);
  char buffer[2048];
  size_t length;
  size_t n_done, n_all;
  // Converting the time is slow, so it is done once for every 15 minutes
  uint32_t quarter;
  char quarter_text[16]; // "2026-12-30 21:"
  int quarter_minute;
};

static bool send_buffer(CsvWriter &csv) {
  // the phone may have disconnected
  if (!csv.server->client().connected()) return false;
  csv.server->sendContent(csv.buffer, csv.length);
  csv.length = 0;
  if (csv.n_all > 0) csv.on_progress(csv.n_done >= csv.n_all ? 100 : csv.n_done * 100 / csv.n_all);
  return true;
}

static bool add_csv_line(const LogEntry &entry, void *context) {
  CsvWriter &csv = *(CsvWriter *)context;
  if (entry.minute / 15 != csv.quarter) {
    csv.quarter = entry.minute / 15;
    time_t seconds = (time_t)csv.quarter * 15 * 60;
    struct tm local;
    localtime_r(&seconds, &local);
    strftime(csv.quarter_text, sizeof(csv.quarter_text), "%Y-%m-%d %H:", &local);
    csv.quarter_minute = local.tm_min;
  }

  const char *sign = entry.temp10 < 0 ? "-" : "";
  int temp10 = abs(entry.temp10);
  csv.length += snprintf(csv.buffer + csv.length, sizeof(csv.buffer) - csv.length, "%s%02d,%d,%s%d.%d,%d\r\n",
    csv.quarter_text, csv.quarter_minute + (int)(entry.minute % 15), entry.co2, sign, temp10 / 10, temp10 % 10, entry.humidity);
  csv.n_done += 1;

  if (csv.length > sizeof(csv.buffer) - 64) return send_buffer(csv);
  return true;
}

void data_page_send_csv(WebServer &server, void (*on_progress)(int percent)) {
  static CsvWriter csv; // too big for the stack
  csv = {};
  csv.server = &server;
  csv.on_progress = on_progress;
  csv.n_all = data_log_count();
  on_progress(0);

  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition", "attachment; filename=clock.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "");
  csv.length = snprintf(csv.buffer, sizeof(csv.buffer), "time,co2_ppm,temperature_c,humidity_percent\r\n");
  data_log_for_each(add_csv_line, &csv);
  if (csv.length > 0) send_buffer(csv);
  server.sendContent("");
  on_progress(100);
}
