#include "data_page.hpp"

#include <Arduino.h>
#include <time.h>

#include "co2_alert.hpp"
#include "data_log.hpp"

static const char PAGE[] = R"html(<!DOCTYPE html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Clock data</title><style>
*{box-sizing:border-box}html{background:#1b1b19;color-scheme:dark}body{margin:0 auto;max-width:420px;padding:20px;color:#f1f1ea;font:16px/1.45 system-ui,sans-serif}
svg{display:block;width:100%}h1{font-size:21px;margin:18px 0 10px}h2{font-size:16px;margin:22px 0 2px}
.b{display:flex;gap:8px}.b button{flex:1;font:inherit;padding:10px 0;border:1px solid #77786e;border-radius:6px;background:none;color:inherit}
.b [aria-pressed=true]{background:#f1f1ea;color:#1b1b19;border-color:#f1f1ea;font-weight:600}
.v{font-size:13px;color:#b4b5aa;min-height:19px;white-space:pre;font-variant-numeric:tabular-nums}.c{touch-action:pan-y}text{fill:#b4b5aa;font:11px system-ui,sans-serif}
.d{display:block;text-align:center;text-decoration:none;font-weight:600;padding:12px;border-radius:6px;background:#f2e01e;color:#1b1b19;margin:24px 0 8px}small{color:#b4b5aa}</style>
<svg viewBox="0 0 280 90" aria-hidden=true><pattern id=d width=10 height=10 patternUnits=userSpaceOnUse><circle cx=5 cy=5 r=4.3 fill=#363632 /></pattern><path fill=url(#d) d="M0 0h280v90H0z"/><path stroke=#f2e01e stroke-width=8.6 stroke-linecap=round d="M55 5h0M55 15h0M55 25h0M55 35h0M55 45h0M55 55h0M55 65h0M55 75h0M55 85h0M65 85h0M75 85h0M85 85h0M95 85h0M105 85h0M115 85h0M125 85h0M135 85h0M145 85h0M155 85h0M165 85h0M175 85h0M185 85h0M195 85h0M205 85h0M215 85h0M225 85h0M75 65h0M85 55h0M95 45h0M105 45h0M115 55h0M125 65h0M135 55h0M145 45h0M155 35h0M165 25h0M175 25h0M185 35h0M195 25h0M205 15h0M215 5h0M225 5h0"/></svg>
<h1>Clock data</h1><div class=b id=b><button data-h=24>24 hours</button><button data-h=168>7 days</button><button data-h=720>30 days</button></div>
<div id=g><p>Loading...</p></div><a class=d href=/clock.csv download>Download CSV</a><small id=n></small>
<script>
const G=document.getElementById("g"),B=document.getElementById("b"),N=document.getElementById("n"),p2=x=>String(x).padStart(2,0),MN="Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split(" "),
hm=t=>{t=new Date(t);return p2(t.getHours())+":"+p2(t.getMinutes())},dm=t=>{t=new Date(t);return t.getDate()+" "+MN[t.getMonth()]};
let H=24;
async function load(h,again){H=h;for(const q of B.children)q.setAttribute("aria-pressed",+q.dataset.h==h);
try{const d=await(await fetch("/data?h="+h)).json();
if(!d.known&&!again){await fetch("/time",{method:"POST",body:new URLSearchParams({ms:Date.now()})});return load(h,1)}
if(h==H)draw(d)}catch(e){G.innerHTML="<p>No connection with the clock. Connect to its network and reload the page.</p>"}}
function draw(d){const D=d.rows.map(r=>[r[0]*6e4,r[1],r[2]/10,r[3]]),t1=d.now*6e4,t0=t1-H*36e5;
N.textContent=d.count+" saved readings, one per minute. If the download does not start, open http://192.168.4.1 in Safari or Chrome.";
if(!D.length){G.innerHTML="<p>No readings from this time yet.</p>";return}G.innerHTML="";
[["CO2","ppm",1,0,140],["Temperature","\u00b0C",2,1,90],["Humidity","%",3,0,90]].forEach(([n,u,k,dec,h],m)=>{
const v=D.map(r=>r[k]),s1=m==1?10:1;let mn=d.min[m]/s1,mx=d.max[m]/s1,lo=Math.min(...v),hi=Math.max(...v);if(k==1){lo=Math.min(lo,400);hi=Math.max(hi,d.limit+100,1000)}else if(hi-lo<3){lo-=1.5;hi+=1.5}
const st=[1,2,5,10,20,50,100,200,500,1000,2000,5000].find(s=>(hi-lo)/s<=(k==1?4:3))||5000;lo=Math.floor(lo/st)*st;hi=Math.ceil(hi/st)*st;
const L=36,R=378,T=8,Z=h-20,X=t=>L+(t-t0)/(t1-t0)*(R-L),Y=q=>Z-(q-lo)/(hi-lo)*(Z-T);let s="";
for(let q=lo;q<=hi;q+=st)s+=`<path d="M${L} ${Y(q)}H${R}" stroke="#33332f"/><text x="${L-6}" y="${Y(q)+4}" text-anchor="end">${q}</text>`;
const c0=new Date(t0);c0.setHours(H==24?Math.ceil((c0.getHours()+1)/6)*6:24,0,0,0);
for(let t=+c0;t<=t1;t+=(H==24?6:H==168?48:168)*36e5)s+=`<text x="${Math.min(X(t),R-14)}" y="${h-4}" text-anchor="middle">${H==24?hm(t):dm(t)}</text>`;
if(k==1&&d.limit)s+=`<path d="M${L} ${Y(d.limit)}H${R}" stroke="#f1f1ea" stroke-dasharray="4 4"/>`;
let w="";D.forEach((r,i)=>{const gap=!i||r[0]-D[i-1][0]>d.step*15e4;w+=(gap?"M":"L")+X(r[0]).toFixed(1)+" "+Y(r[k]).toFixed(1);if(gap)w+="h.1"});
s+=`<path d="${w}" fill="none" stroke="#f2e01e" stroke-width="2" stroke-linejoin="round" stroke-linecap="round"/><g></g>`;
const e=document.createElement("div");e.innerHTML=`<h2>${n}, ${u}</h2><div class=v></div><svg class=c tabindex=0 role=img aria-label="${n} over time" viewBox="0 0 380 ${h}">${s}</svg>`;G.append(e);
const c=e.querySelector("svg"),o=e.querySelector(".v"),x=e.querySelector("g"),f=q=>q.toFixed(dec);let i;
const rest=()=>{o.textContent=`last ${f(v.at(-1))}   min ${f(mn)}   max ${f(mx)}`+(k==1&&d.limit?`   alert ${d.limit} (dashed)`:"");x.innerHTML="";i=D.length-1};
const at=()=>{const r=D[i];o.textContent=`${dm(r[0])}, ${hm(r[0])}:  ${f(r[k])} ${u}`;x.innerHTML=`<path d="M${X(r[0])} ${T}V${Z}" stroke="#b4b5aa"/><circle cx="${X(r[0])}" cy="${Y(r[k])}" r="5" fill="#f2e01e" stroke="#1b1b19" stroke-width="2"/>`};
c.onpointermove=c.onpointerdown=m=>{const w=c.getBoundingClientRect(),t=t0+((m.clientX-w.left)/w.width*380-L)/(R-L)*(t1-t0);i=0;D.forEach((r,j)=>{if(Math.abs(r[0]-t)<Math.abs(D[i][0]-t))i=j});at()};
c.onpointerleave=c.onblur=rest;c.onkeydown=m=>{const q={ArrowLeft:-1,ArrowRight:1}[m.key];if(q){m.preventDefault();i=Math.max(0,Math.min(D.length-1,i+q));at()}};rest()})}
B.onclick=m=>{if(m.target.dataset.h)load(+m.target.dataset.h)};load(24);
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

struct Summary {
  Point points[N_POINTS];
  uint32_t start, end, step; // minutes
  int min[3], max[3];
};

static bool add_to_summary(const LogEntry &entry, void *context) {
  Summary &sum = *(Summary *)context;
  if (entry.minute <= sum.start || entry.minute > sum.end) return true;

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
  return true;
}

void data_page_send_json(WebServer &server) {
  static Summary sum; // too big for the stack
  int hours = server.arg("h").toInt();
  if (hours != 168 && hours != 720) hours = 24;

  uint32_t now = time(nullptr) / 60;
  bool known = time_is_known(now);
  sum = {};
  sum.end = now;
  sum.start = known ? now - hours * 60 : now;
  sum.step = hours * 60 / N_POINTS;
  for (int i = 0; i < 3; i += 1) {
    sum.min[i] = 32767;
    sum.max[i] = -32768;
  }
  if (known) data_log_for_each(add_to_summary, &sum);

  char text[160];
  snprintf(text, sizeof(text), "{\"known\":%d,\"now\":%lu,\"step\":%lu,\"count\":%lu,\"limit\":%d,\"min\":[%d,%d,%d],\"max\":[%d,%d,%d],\"rows\":[",
    known, (unsigned long)now, (unsigned long)sum.step, (unsigned long)data_log_count(), co2_alert_threshold(),
    sum.min[0], sum.min[1], sum.min[2], sum.max[0], sum.max[1], sum.max[2]);
  String body = text;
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
