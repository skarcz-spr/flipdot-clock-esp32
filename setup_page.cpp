#include "setup_page.hpp"

#include "web_page.hpp"

static const char STYLES[] = R"html(.k{margin-bottom:16px}section{flex:1;display:flex;flex-direction:column}section h2{font-size:16px;font-weight:650;margin:0 0 4px}section p{margin:0 0 12px;font-size:14px;color:#b4b5aa}
form{flex:1;display:flex;flex-direction:column;margin:0}.i{background:#242421;border-radius:18px;padding:2px 14px;overflow-y:auto;flex:none}.i p{margin:13px 0}.i label{display:flex;align-items:center;gap:11px;min-height:46px;border-top:1px solid #3d3d38;overflow-wrap:anywhere}.i label:first-child{border:0}.i i{margin-left:auto;font-style:normal;font-size:13px;color:#b4b5aa;text-align:right;flex:none}
input[type=radio],input[type=checkbox]{accent-color:#f2e01e;width:18px;height:18px;margin:0;flex:none}.f{display:block;font-size:13px;color:#b4b5aa;margin:12px 0 5px}
/* the list of networks gets the place that is left */body{height:100vh;height:100svh}#s0,#fw{min-height:0}#s0>*,#fw>*{flex:none}#s0 #fw{flex:1}#fw #nl{flex:0 1 auto;min-height:94px}#fw .y{flex:1 0 12px}
.hm{background:#242421;border-radius:18px;padding:7px 14px 9px;margin-bottom:12px}section .hm p{margin:0;font-size:13px}.hm .v{margin:0}.hm h2{font-size:15px}.hm b{color:#f1f1ea}.hm .ch{display:grid;grid-template-columns:auto 1fr auto;gap:5px 12px;border-top:1px solid #3d3d38;margin:8px 0 1px;padding-top:8px;font-variant-numeric:tabular-nums}.ch span:nth-child(3n){text-align:right}#nf{flex:none;display:block}.cl{display:flex;align-items:center;gap:8px;color:#b4b5aa;font-size:15px;margin:8px 0 4px}#nv{flex:1;min-width:0;padding:8px 12px;background:#1b1b19;color:#f1f1ea}#nb{padding:8px 15px;border-radius:99px;font-size:14px;color:#f1f1ea;box-shadow:inset 0 0 0 1.5px #f2e01e}#nb:disabled{box-shadow:inset 0 0 0 1.5px #55564c;color:#8b8c81;cursor:default}#zb{padding:7px 13px;margin:3px 0;border-radius:99px;font-size:14px;white-space:nowrap;box-shadow:inset 0 0 0 1.5px #f2e01e}#zb:disabled{box-shadow:none;color:#b4b5aa;padding:7px 0;cursor:default}.ch b{white-space:nowrap}.sv{display:grid;grid-template-columns:auto 1fr;gap:7px 10px;align-items:center;font-size:13px;color:#b4b5aa;margin:9px 0 3px}#ns{padding:9px 11px;background:#1b1b19;color:#f1f1ea}section .hm [role=status]{color:#f2e01e;margin-top:8px}section .hm [role=status]:empty{display:none}section .hm [role=status].er{color:#ffb4a4}.o .ad{color:#f2e01e;font-size:22px}
.x{width:100%;font:inherit;color:inherit;background:#242421;border:1.5px solid #8b8c81;border-radius:14px;padding:11px 13px}.x:focus{outline:2px solid #f1f1ea;outline-offset:1px}.x.er{border-color:#ff8a73}
section #st{margin:0 0 14px}#pv{width:112px;padding:6px 10px;border-radius:10px;text-align:right;font-variant-numeric:tabular-nums;margin-right:4px;background:#1b1b19}section .nt{font-size:13px;margin:9px 0 0}section .nt.er{color:#ffb4a4}
section .e{background:#4a1d16;color:#ffdcd4;padding:10px 13px;border-radius:14px;margin:4px 0 10px;overflow-wrap:anywhere}.w{display:flex;align-items:center;gap:9px;font-size:14px;margin-top:11px}.u{color:#f2e01e;font-size:14px;margin-top:9px;align-self:flex-start;text-decoration:underline;padding:6px 0}
.y{flex:1;min-height:12px}.d{width:100%;margin:0}.d:disabled{background:#33332c;color:#b4b5aa;opacity:1}.g{font-size:66px;line-height:1;margin:12px 0 18px}.v{display:flex;align-items:center;justify-content:space-between;margin:-6px 0 2px}.v h2{margin:0}.v label{display:flex;align-items:center;gap:10px;min-height:40px;font-size:14px;cursor:pointer}
input.sw{appearance:none;-webkit-appearance:none;width:50px;height:30px;border-radius:99px;background:#4a4a44;position:relative;cursor:pointer;transition:background .15s}input.sw:after{content:"";position:absolute;top:3px;left:3px;width:24px;height:24px;border-radius:99px;background:#f1f1ea;transition:left .15s}input.sw:checked{background:#f2e01e}input.sw:checked:after{left:23px;background:#1b1b19}input.sw:focus-visible{outline:2px solid #f1f1ea;outline-offset:2px}
fieldset{display:contents}fieldset:disabled .i{opacity:.4}@media(max-width:345px){.hm .ch{gap:5px 7px;font-size:12px}.i{padding:2px 10px}#pv{width:88px}}</style><title>Clock setup</title>
)html";

static const char BODY[] = R"html(<main id=m><div class=k id=k><button data-i=0><span>WiFi</span><strong id=t0>--</strong></button><button data-i=1 id=c1 hidden><span>CO2 alert</span><strong id=t1></strong></button><button data-i=2><span>Clock</span><strong id=t2>--</strong></button></div>
<section id=s0><div class=hm id=hm hidden><div class=v><h2>Readings in home WiFi</h2><label><span id=ho></span><input type=checkbox role=switch class=sw id=hw aria-label="Readings in home WiFi"></label></div><p id=ht></p></div><h2>Choose your WiFi</h2><p class=e id=er role=alert hidden></p><form id=fw autocomplete=off><div class=i id=nl><p>Scanning for networks...</p></div><div id=on hidden><label class=f for=nm>Network name</label><input class=x id=nm maxlength=32 autocapitalize=none></div>
<label class=f for=pw>Password</label><input class=x id=pw type=password maxlength=64 autocapitalize=none><label class=w><input type=checkbox id=sh>Show password</label><button type=button class=u id=sc>Scan again</button><div class=y></div><button class=d id=co disabled>Connect</button></form></section>
<section id=s1 hidden><div class=v><h2>CO2 alert</h2><label><span id=so></span><input type=checkbox role=switch class=sw id=sw aria-label="CO2 alert"></label></div><p id=cn></p><form id=fc autocomplete=off><fieldset id=fs><div class=i id=cl></div><p class=nt id=nt role=status></p><div class=y></div><button class=d id=sa>Save</button></fieldset></form></section>
<section id=s2 hidden><h2>Time</h2><p id=tk></p><div class=g id=tb></div><p id=tx></p><button class=d id=st>Set time from this phone</button><form class=hm id=nf autocomplete=off><h2><label for=nv>Clock name</label></h2><p id=na></p><div class=cl><input class=x id=nv maxlength=15 autocapitalize=none autocorrect=off spellcheck=false>.local<button id=nb disabled>Save</button></div><p id=nn role=status></p></form><div class=hm><div class=v><h2>Time zone</h2><button id=zb></button></div><p id=zt></p></div><div class=hm><h2><label for=ns>Time server</label></h2><p>Choose the first one. The others are backups.</p><div class=sv><span>1.</span><select class=x id=ns></select><span>2.</span><span><b>pool.ntp.org</b> (worldwide)</span><span>3.</span><span><b>time.cloudflare.com</b> (worldwide)</span><span>4.</span><span><b>GPS</b>, when none of them answers</span></div><p id=nr role=status></p></div><p class="nt er" id=te role=alert></p></section></main><button class=d id=gt hidden>Got it</button>
)html";

static const char SCRIPT[] = R"html(const TR={RUN:1,OK:2,FAIL:3,NONE:4},PRE=[[800,"early reminder"],[1000,"stricter"],[1400,"recommended"],[2000,"bad air only"]],

esc=s=>s.replace(/[&<>"']/g,c=>"&#"+c.charCodeAt()+";"),pick=n=>(document.querySelector(`[name=${n}]:checked`)||{}).value,post=(u,o)=>fetch(u,{method:"POST",body:new URLSearchParams(o)});
let AP="Clock-Setup",d,key,lim,called,busy=0,cur=0,timer,ended=0,ft;
function go(i){cur=i;[0,1,2].forEach(j=>{$("s"+j).hidden=j!=i;$("k").children[j].setAttribute("aria-pressed",j==i)})}
async function get(){clearTimeout(timer);let q;try{q=await(await fetch("/settings")).json()}catch(e){}if(ended)return;
if(q){d=q;AP=d.ap;show()}else if(!d||d.trial!=TR.RUN)trouble("No connection with the clock. Connect to "+AP+" and reload the page.");
clearTimeout(timer);if(!d||d.trial!=TR.OK)timer=setTimeout(get,d&&(d.trial==TR.RUN||d.scanning)?1500:1e4)}
function trouble(t){$("er").hidden=!t;$("er").textContent=t}
function show(){const t=d.trial;Q.hidden=t==TR.RUN;
if(t==TR.RUN)return view("Connecting to "+d.ssid+"...",["This can take up to 20 seconds.","If your phone disconnects, connect it to "+AP+" again and open http://192.168.4.1"]);
$("gt").hidden=1;if(t==TR.OK&&athome()){Q.hidden=1;view("Connected",["The clock now uses "+d.ssid+". Settings are saved.","","Save this address, then tap Got it."],1);address("Your readings in this WiFi:",d.ip&&"<br>or http://"+esc(d.ip));$("gt").hidden=0;return}
if(t==TR.OK){post("/seen",{}).then(r=>{if(r.ok)setTimeout(()=>Q.hidden=!0,4500)}).catch(()=>{});return view("Connected",["The clock now uses "+d.ssid+". Settings are saved.","The clock closes this network by itself. Your phone goes back to its usual WiFi."],1)}
$("m").hidden=0;$("o").hidden=1;$("t0").textContent=d.wifi||"Not set";$("t2").textContent=d.time||"--:--";
$("c1").hidden=d.co2<0;if(d.co2<0&&cur==1)cur=0;go(cur);
$("cn").textContent="Above this value the clock shows CO2 and not only the time. CO2 is now "+d.co2+" ppm.";if(lim!==d.limit){lim=d.limit;levels()}if(!busy){power();home()}
$("tk").textContent=d.time?"The clock shows":"The clock does not know the time.";$("tb").innerHTML=dots(d.time||"--:--",Y1);$("st").hidden=!!d.source;
$("tx").textContent=d.source?"It comes from "+(d.source=="gps"?"GPS.":"the internet."):"With WiFi or GPS the clock sets the time by itself. Without them you can copy it from this phone, but it is lost when the power is off.";
zone();servers();naming();trouble(t==TR.FAIL?d.ssid+": could not connect, check the password. Settings were not changed.":t==TR.NONE?d.ssid+": network not found. Settings were not changed.":"");nets()}
// drawn again only when something has changed, not to disturb typing
function nets(){$("co").disabled=$("sc").disabled=!!d.scanning;const k=JSON.stringify([d.scanning,d.nets,d.trial,d.ssid]);if(k==key)return;key=k;
if(d.scanning){$("nl").innerHTML="<p>Scanning for networks...</p>";return}
const bad=d.trial>=TR.FAIL?d.ssid:"",old=bad||$("nm").value,has=d.nets.some(n=>n[0]==bad),sel=bad?has?bad:"":d.nets.length?d.nets[0][0]:"";
$("nl").innerHTML=(d.nets.length?"":"<p>No networks found.</p>")+d.nets.concat([["",0,0]]).map(([n,r,o])=>`<label><input type=radio name=n value="${esc(n)}"${n==sel?" checked":""}>${n?esc(n):"Other network"}<i>${n?(r>-60?"strong":r>-75?"medium":"weak")+(o?", no password":""):""}</i></label>`).join("");
$("nm").value=has?"":old;$("on").hidden=!!sel;chosen()}
// the list may be too short for all networks
function chosen(){const c=document.querySelector("[name=n]:checked").parentNode,l=$("nl"),y=c.offsetTop-l.offsetTop;if(y<l.scrollTop||y+c.offsetHeight>l.scrollTop+l.clientHeight)l.scrollTop=y-46}
// Makes a POSIX rule from the offsets (minutes from UTC) in the next 6 years. Zones with
// irregular changes, for example with Ramadan, get only the present offset.
function rule(off,now){const m=6e4,D=864e5,end=now+6*365.25*D,ch=[[],[]],pt=(x,s="")=>{const a=Math.abs(x);return(x<0?"-":"")+s+Math.floor(a/60)+(a%60?":"+p2(a%60):"")},p2=x=>String(x).padStart(2,0),o0=off(now);let lo=o0,hi=o0;
for(let t=now;t<end;t+=7*D){let a=t,b=Math.min(end,t+7*D),x=off(a),y=off(b);if(x==y)continue;while(b-a>m){const c=a+Math.floor((b-a)/m/2)*m;off(c)==x?a=c:b=c}lo=Math.min(lo,y);hi=Math.max(hi,y);ch[+(y<x)].push(b+x*m)}
const fixed="STD"+pt(-o0),day=c=>{for(const s of[0,-1,1]){const q=c.map(t=>{const u=new Date(t+s*D),n=u.getUTCDate();return{mo:u.getUTCMonth()+1,wd:u.getUTCDay(),h:u.getUTCHours()*60+u.getUTCMinutes()-s*1440,w:Math.ceil(n/7),l:new Date(+u+7*D).getUTCMonth()!=u.getUTCMonth()}}),f=q[0],all=g=>q.every(g);
if(f.h<0||!all(e=>e.mo==f.mo&&e.wd==f.wd&&e.h==f.h))continue;const w=all(e=>e.w==f.w)?f.w:all(e=>e.l)?5:0;if(w)return`,M${f.mo}.${w}.${f.wd}/${pt(f.h)}`}};
/* 7 just before a change */if(ch.some(c=>c.length<6||c.length>7))return fixed;const a=day(ch[0]),b=day(ch[1]);return a&&b?`STD${pt(-lo)}DST${pt(-hi)}${a}${b}`:fixed}
const here=t=>-new Date(t).getTimezoneOffset(),ZN=(()=>{try{return Intl.DateTimeFormat().resolvedOptions().timeZone||""}catch(e){return""}})()||"Phone",NOW=Math.floor(Date.now()/6e4)*6e4,ZR=rule(here,NOW);
// The next two clock changes from a POSIX rule: [local time before the change, minutes forward]
function turns(r){const n=s=>{const[a,b]=s.replace("-","").split(":");return(s[0]=="-"?-1:1)*(a*60+ +(b||0))},x=r.match(/^STD([-\d:]+)DST([-\d:]+),M(\d+)\.(\d)\.(\d)\/([-\d:]+),M(\d+)\.(\d)\.(\d)\/([-\d:]+)$/);if(!x)return[];
const s=n(x[1]),u=n(x[2]),o=[];for(let y=new Date(NOW).getUTCFullYear()-1,e=y+3;y<=e;y++)[[3,s,s-u],[7,u,u-s]].forEach(([i,z,by])=>{const f=new Date(Date.UTC(y,x[i]-1,1)),l=new Date(Date.UTC(y,x[i],0)).getUTCDate();let a=1+(x[i+2]-f.getUTCDay()+7)%7+(x[i+1]-1)*7;while(a>l)a-=7;const h=n(x[i+3]),t=Date.UTC(y,x[i]-1,a)+h*6e4;if(t+z*6e4>NOW)o.push([t,by])});
return o.sort((a,b)=>a[0]-b[0]).slice(0,2)}
function changes(r){const t=turns(r),hm=x=>{const u=new Date(x);return u.getUTCHours()+":"+String(u.getUTCMinutes()).padStart(2,0)};
return t.length?`<div class=ch>`+t.map(([x,by])=>`<span>${by>0?"Summer":"Winter"} time</span><b>${new Date(x).toLocaleDateString("en-GB",{day:"numeric",month:"short",year:"numeric",timeZone:"UTC"})}</b><span>${hm(x)} \u2192 ${hm(x+by*6e4)} (${by>0?"+":"\u2212"}${Math.abs(by)%60?Math.abs(by)+" min":Math.abs(by)/60+" h"})</span>`).join("")+"</div>":"<br>No clock changes set"}
function zone(){const same=d.rule==ZR,b=$("zb"),o=here(NOW),a=Math.abs(o),city=n=>esc(n.replace(/_/g," "));b.disabled=same;b.textContent=same?"Same as this phone":"Use this phone's";
$("zt").innerHTML=`Clock: <b>${city(d.zone)}</b>`+(same?"":`<br>Phone: <b>${city(ZN)}</b> (UTC${o<0?"\u2212":"+"}${Math.floor(a/60)}${a%60?":"+String(a%60).padStart(2,0):""})`)+changes(d.rule)}
// an open list is left alone
function servers(){const n=$("ns");if(!n.options.length)n.innerHTML=d.servers.map(([a,b])=>`<option>${a}: ${b}`).join("");if(!busy&&document.activeElement!=n)n.selectedIndex=d.server}
// the field is filled only when the name has changed, not to disturb typing
function naming(){$("na").innerHTML=athome()?`Address of the readings: <b>http://${d.name}.local</b>`:"It is added to the names of the clock's networks.";if(called!==d.name){called=$("nv").value=d.name;nameOk()}}
const newName=()=>$("nv").value.trim().toLowerCase();
function told(t,x){$("nn").textContent=t;$("nn").classList.toggle("er",!!x);$("nv").classList.toggle("er",!!x)}
function nameOk(){const n=newName(),ok=/^[a-z0-9]([a-z0-9-]*[a-z0-9])?$/.test(n);$("nb").disabled=!ok||n==d.name;told(ok||!n?"":"Use only letters a\u2013z, digits and hyphens inside.",!ok&&n)}
function power(){$("sw").checked=!!d.on;$("so").textContent=d.on?"On":"Off";$("fs").disabled=!d.on;$("t1").textContent=d.on?d.limit+" ppm":"Off"}
function athome(){return d.home&&d.co2>=0}
function address(t,more){$("o").querySelectorAll("p")[1].innerHTML=t+`<br><b class=ad>http://${d.name}.local</b>`+(more||"")}
function home(){$("hm").hidden=d.co2<0;$("hw").checked=!!d.home;$("ho").textContent=d.home?"On":"Off";$("ht").innerHTML=d.home?`Open <b>http://${d.name}.local</b> on any device in your WiFi. Everyone in this WiFi can see the readings.`:"See the readings without connecting to Clock-Data."}
function levels(){const own=!PRE.some(p=>p[0]==lim);$("cl").innerHTML=[...PRE,["own"]].map(([v,t])=>`<label><input type=radio name=c value=${v}${v===(own?"own":lim)?" checked":""}>${v=="own"?"Own value":v+" ppm"}<i>${v=="own"?`<input class=x id=pv aria-label="Own value in ppm" placeholder="${d.range.join("\u2013")}" inputmode=numeric maxlength=5> ppm`:t}</i></label>`).join("");
if(own)$("pv").value=lim;$("pv").onfocus=()=>{document.querySelector("[value=own]").checked=true;check()};$("pv").oninput=check;check()}
function level(){const c=pick("c"),t=$("pv").value.trim();return c!="own"?+c:/^\d+$/.test(t)&&+t>=d.range[0]&&+t<=d.range[1]?+t:-1}
function note(t,e){$("nt").textContent=t;$("nt").classList.toggle("er",!!e);$("pv").classList.toggle("er",!!e&&pick("c")=="own")}
function check(){const own=pick("c")=="own",v=level(),bad=v<0&&$("pv").value!="",[a,b]=d.range;$("sa").disabled=v<0;
note(!own?"":bad?`Enter a whole number from ${a} to ${b}.`:v>0&&v<600?"Fresh air has about 430 ppm, so this alert may never end.":`From ${a} to ${b} ppm, the range of the sensor.`,own&&bad)}
$("k").onclick=e=>{const b=e.target.closest("[data-i]");if(b)go(+b.dataset.i)};
$("nl").onchange=()=>{$("on").hidden=!!pick("n");chosen();if(!pick("n"))$("nm").focus()};$("sh").onchange=e=>$("pw").type=e.target.checked?"text":"password";
$("cl").onchange=e=>{if(e.target.name!="c")return;check();if(e.target.value=="own")$("pv").focus()};
const LOST="No answer from the clock. Try again.",send=async(u,o,bad)=>{let t=LOST;try{const r=await post(u,o);if(r.ok)return 1;t=await r.text()}catch(e){}bad(t);return 0};
$("fw").onsubmit=async e=>{e.preventDefault();$("co").disabled=true;if(await send("/connect",{ssid:pick("n")||$("nm").value,password:$("pw").value},trouble))get();else $("co").disabled=false};
$("sc").onclick=async()=>{if(await send("/scan",{},trouble))get()};
$("sw").onchange=async e=>{const v=+e.target.checked;busy=1;if(await send("/co2",{on:v},t=>note(t,1))){d.on=v;note(v?"The alert is on.":"The alert is off. The threshold is remembered.")}busy=0;power()};
$("ns").onchange=async e=>{const n=e.target,v=n.selectedIndex,say=(t,x)=>{$("nr").textContent=t;$("nr").classList.toggle("er",!!x)};say("");n.disabled=busy=1;if(await send("/server",{n:v},t=>say(t,1))){d.server=v;say("Saved. The clock now asks "+d.servers[v][1]+" first.")}busy=0;n.disabled=0;n.selectedIndex=d.server};
$("nv").oninput=nameOk;
$("nf").onsubmit=async e=>{e.preventDefault();const n=newName();if($("nb").disabled)return;$("nb").disabled=true;$("nv").blur();if(await send("/name",{name:n},t=>told(t,1))){d.name=n;naming();home();told("Saved. Next time connect to Clock-Setup"+(n=="clock"?"":"-"+n)+".")}else $("nb").disabled=false};
$("hw").onchange=async e=>{const v=+e.target.checked;busy=1;trouble("");if(await send("/home",{on:v},trouble))d.home=v;busy=0;home()};
$("gt").onclick=()=>{stop();$("gt").remove();post("/disconnect",{}).catch(()=>{});view("All done",["Your phone goes back to its usual WiFi.",""],1);address("Then open in Safari or Chrome:")};
$("fc").onsubmit=async e=>{e.preventDefault();const v=level();if(v<0)return;$("sa").disabled=true;if(await send("/co2",{ppm:v},t=>note(t,1))){lim=v;d.limit=v;power();note("Saved. To hide a warning, press the TIME button on the clock.")}$("sa").disabled=false};
$("st").onclick=async()=>{$("te").textContent="";if(await send("/time",{ms:Date.now()},t=>$("te").textContent=t)){const b=$("st"),o="Set time from this phone";b.textContent="Time set";clearTimeout(ft);ft=setTimeout(()=>b.textContent=o,2000);get()}};
$("zb").onclick=async()=>{$("te").textContent="";const t=NOW+182*864e5;if(await send("/zone",{rule:ZR,name:ZN,t1:NOW/1e3,o1:here(NOW),t2:t/1e3,o2:here(t)},t=>$("te").textContent=t))get()};
const AGAIN="To change the settings again, hold the CO2 button for 5 seconds.",wake=()=>{if(!document.hidden&&(!d||d.trial!=TR.OK))get()},stop=()=>{ended=1;clearTimeout(timer)},noAnswer=()=>{$("m").hidden=0;$("o").hidden=1;go(0);trouble(LOST)};
document.addEventListener("visibilitychange",wake);go(0);get();
)html";

void setup_page_send(WebServer &server) {
  web_send_page(server, "SETUP", STYLES, BODY, SCRIPT);
}
