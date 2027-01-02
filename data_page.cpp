#include "data_page.hpp"

#include <Arduino.h>
#include <algorithm>
#include <time.h>

#include "clock_name.hpp"
#include "co2_alert.hpp"
#include "config.hpp"
#include "data_log.hpp"
#include "watchdog.hpp"
#include "web_page.hpp"

static const char STYLES[] = R"html(.h{display:flex;align-items:flex-end;justify-content:space-between;gap:10px}.h b{font-size:54px;line-height:1}.h i{font-style:normal;font-size:19px;color:#b4b5aa;margin-left:6px}
.t{font-size:14px;color:#b4b5aa;margin-bottom:5px}.r{text-align:right;font-size:13px;line-height:1.6;color:#b4b5aa}.r em{font-style:normal;color:#f1f1ea;font-weight:600;margin-left:5px}
.p{display:flex;align-items:center;gap:20px;margin:-4px 0 2px}.a{position:relative;width:190px;flex:none}.a svg{display:block}.a div{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center}.a b{font-size:36px;line-height:1;margin:4px 0}.a small{color:#b4b5aa;font-size:14px}
.s b,table,.r{font-variant-numeric:tabular-nums}table{flex:1;border-collapse:collapse}th{font-size:13px;font-weight:650;text-align:left;padding:0 0 5px;border-bottom:1px solid #3d3d38;width:50%}td{padding:0;white-space:nowrap;font-size:17px;font-weight:650;line-height:1.2}.n td{font-size:12px;font-weight:400;color:#b4b5aa;padding-top:7px}
.s{display:flex;align-items:center;gap:7px;font-size:14px;margin:4px 0 2px;min-height:20px}.s svg{width:15px;flex:none}
.g{flex:1 0 150px;position:relative;margin:0 -6px}.g p{margin:0;padding:50px 6px;text-align:center;color:#b4b5aa}.c{position:absolute;inset:0;width:100%;height:100%;touch-action:pan-y}text{fill:#b4b5aa;font:11px system-ui,sans-serif}
#gt{margin:8px 34px 12px 0;text-align:center;color:#b4b5aa;font-size:13px;line-height:18px}#gt:empty{display:none}.b{display:flex;margin:8px 0 12px}.b button{flex:1;padding:9px 0;border-radius:99px;font-size:14px;color:#b4b5aa}.b [aria-pressed=true]{background:#f1f1ea;color:#1b1b19;font-weight:650}
#n{color:#b4b5aa;font-size:13px;text-align:center;margin-top:8px}@media(max-width:385px){.p{gap:14px}.a{width:150px}.a b{font-size:28px}.a small{font-size:12px}}@media(max-width:345px){td{font-size:14px}}
/* buttons of the clock: a panel from the bottom, on computers a part of the header */
#c{display:inline-flex;align-items:center;gap:7px;min-height:40px;padding:9px 15px;border-radius:99px;font-size:14px;box-shadow:inset 0 0 0 1.5px #8b8c81}#c svg{width:16px}
#y{display:none;position:fixed;z-index:1;inset:auto 0 0;margin:auto;max-width:430px;background:#2e2e2a;border-radius:26px 26px 0 0;padding:18px 18px 24px;box-shadow:0 -14px 40px #000a}#y.up{display:block}#y h2{font-size:18px;margin:0;display:flex;justify-content:space-between}#y h2 button{color:#b4b5aa;font-size:20px;line-height:1;padding:10px;margin:-8px}#y p{display:flex;align-items:center;gap:7px;color:#b4b5aa;font-size:14px;margin:4px 0 14px}#y p i{display:flex;flex:none}#y p svg{width:18px}#y p .gp{width:15px;margin-left:-2px}#y p .no{filter:grayscale(1);opacity:.45}
#y p span+span{display:none}#y div{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}#y div button{height:60px;border-radius:15px;background:#1b1b19;font-weight:650;font-size:15px;box-shadow:inset 0 0 0 1.5px #4a4a44}#y [aria-pressed=true]{background:#33332c;box-shadow:inset 0 0 0 1.5px #f2e01e;color:#f2e01e}#y div button:active{opacity:.75}
#y div+div{grid-template-columns:1fr 1fr;margin-top:10px}#y div+div button{display:flex;align-items:center;justify-content:center;gap:7px;height:48px;background:none;box-shadow:inset 0 0 0 1.5px #8b8c81}#y svg{width:17px}#y :disabled{opacity:.4;cursor:default}#y .on:disabled{opacity:1;color:#f2e01e}
#yu{display:flex;align-items:center;justify-content:center;gap:9px;min-height:44px;margin:16px 0 -10px;padding-top:8px;border-top:1px solid #47473f;color:#d3d4c9;font-size:15px}
/* the layout for computers: everything on one screen */
#x{display:none}@media(min-width:1000px){body{max-width:1600px;padding:24px 34px 30px;display:grid;grid-template:46px minmax(310px,1.35fr) minmax(230px,1fr)/clamp(340px,28vw,404px) minmax(0,1fr) minmax(0,1fr);gap:16px}#x{display:contents}#p,#h,#s,#g,#gt,#k{display:none!important}
header{grid-area:1/1/2/4;justify-content:flex-start;gap:24px;margin:0}h1{font-size:38px}.b,.d{grid-area:1/2/2/4;justify-self:end;align-self:center;margin:0}.b{background:#262623;border-radius:99px;padding:4px;margin-right:172px}.b button{flex:none;padding:8px 20px}.d{width:160px;border-radius:99px;padding:11px 0;font-size:14px}.o{grid-area:2/1/4/4;margin:auto}#n{grid-column:1/4;margin:0}
section{background:#242421;border-radius:24px;padding:20px 24px;min-width:0;display:flex;flex-direction:column}#xa{grid-area:2/1/4/2;justify-content:space-between;padding:22px}#xc{grid-area:2/2/3/4}.i{width:20px;height:20px;flex:none;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.f{display:flex;align-items:center;gap:9px;font-size:15px;color:#d3d4c9}.f em{margin-left:auto;font-style:normal;font-size:14px;color:#b4b5aa}.f b{color:#f1f1ea}#xn{display:block;margin-top:6px;text-align:center;text-transform:uppercase;font-size:20px;line-height:26px;letter-spacing:.06em;overflow-wrap:anywhere}#xn:empty{display:none}#xm{background:#0f0f0e;border-radius:12px;padding:9px;margin-top:10px;font-size:16px}#xm .dt{display:block;width:100%!important;height:auto}#xs svg{display:block;width:100%;overflow:visible}
#xw{display:flex;align-items:center;gap:16px;border-radius:18px;padding:20px 18px;margin:6px 0;min-height:108px;background:#31312a}#xw.on{background:#f2e01e;color:#1b1b19}#xw svg{width:68px;height:68px;flex:none}#xw strong{display:block;font-size:23px;line-height:1.2;margin-bottom:3px}#xw span{font-size:14px}
#xt th,#xt td{width:auto;color:#d3d4c9}#xt th{padding-bottom:8px;border:0}#xt td{border-top:1px solid #3a3a35;padding:11px 0;font-size:19px;color:#f1f1ea}#xt td:first-child{font-size:14px;font-weight:400;color:#d3d4c9}#xt div{display:flex;align-items:center;gap:7px}#xt{flex:none}#xt small{font-size:13px;font-weight:400;color:#b4b5aa}
section .g{flex:1 1 0;min-height:0;margin:10px -6px 0}.v{display:flex;align-items:center;gap:clamp(8px,1vw,14px)}.v>svg{width:44px;height:58px;flex:none}.v b{font-size:clamp(34px,3.4vw,50px);line-height:1}.v i{font-style:normal;font-size:20px;color:#b4b5aa;margin-left:-6px;align-self:flex-end}.v .r{margin-left:auto;font-size:14px;white-space:nowrap}section .t{font-size:15px;color:#d3d4c9;margin:0}text{font-size:13px}.c{overflow:visible}#xc .c{cursor:pointer}#xc rect{transition:opacity .12s}
header{position:relative}.hm .b,.hm .d{position:relative;z-index:1}.hm .d{margin-right:54px}.hm .b{margin-right:226px}#yu{position:absolute;right:0;top:50%;width:42px;height:42px;min-height:0;margin:-21px 0 0;padding:0;border:0;border-radius:99px;color:#f1f1ea;box-shadow:inset 0 0 0 1.5px #8b8c81}#yu span{display:none}#y #yu svg{width:20px}#c,#y h2{display:none}#y,#y.up{display:flex;align-items:center;gap:6px;position:static;margin:0;max-width:none;background:none;box-shadow:none;padding:0}#y p{margin:0;font-size:13px;min-width:128px}#y p span{display:none}#y p span+span{display:inline}#y div,#y div+div{display:flex;gap:6px;margin:0}#y div button,#y div+div button{height:36px;padding:0 13px;border-radius:99px;font-size:13px}#y div button{background:#242421;box-shadow:none}#y div+div{margin-left:8px}#y div+div button{min-width:92px;padding:0 10px;box-shadow:inset 0 0 0 1.5px #8b8c81}}
@media(min-width:1279.010px) and (max-width:1339.990px){#y div button{padding:0 10px}}
@media(min-width:1000px) and (max-width:1279px){#yu{top:0;margin:0}.hm{grid-template-rows:94px minmax(310px,1.35fr) minmax(230px,1fr)}.hm header{flex-wrap:wrap;align-content:space-between;gap:0}.hm h1{flex:0 0 100%}.hm .b,.hm .d{align-self:start}}</style><title>Clock data</title>
)html";

static const char BODY[] = R"html(<main id=m><div class=p id=p><div class=a id=a></div><table id=w></table></div><div class=h id=h hidden><div><div class=t id=t></div><b id=v></b><i id=u></i></div><div class=r id=r></div></div>
<div class=s id=s role=status>Loading...</div><div class=g id=g></div><div id=gt></div>
<div class=b id=b><button data-h=24>24 hours</button><button data-h=168>7 days</button><button data-h=720>30 days</button></div>
<div class=k id=k><button data-i=0><span>CO2</span><strong>--</strong></button><button data-i=1><span>Temperature</span><strong>--</strong></button><button data-i=2><span>Humidity</span><strong>--</strong></button></div>
<a class=d id=d href=/clock.csv download><svg viewBox="0 0 18 18" fill=none stroke=currentColor stroke-width=2.4 stroke-linecap=round stroke-linejoin=round aria-hidden=true><path d="M9 2v9M5 7.5l4 4 4-4M2 16h14"/></svg><span>Download CSV</span></a><div id=n hidden>No file? Open http://192.168.4.1 in Safari or Chrome.</div>
<div id=x><section id=xa><div class=f id=xh></div><div><b id=xn></b><div id=xm></div></div><div id=xs></div><div id=xw role=status><strong>Loading...</strong></div><table id=xt></table></section><section id=xc><div class=f id=xl></div><div class=g></div></section><section><div class=t></div><div class=v><svg id=i1 viewBox="0 0 44 58" aria-hidden=true></svg><b></b><i></i><div class=r></div></div><div class=g></div></section><section><div class=t></div><div class=v><svg id=i2 viewBox="0 0 44 58" aria-hidden=true></svg><b></b><i></i><div class=r></div></div><div class=g></div></section></div></main>
)html";

static const char SCRIPT[] = R"html(const B=$("b"),K=$("k"),G=$("g"),S=$("s"),num=(e,t)=>e.innerHTML=dots(t,WH),p2=x=>String(x).padStart(2,0),MN="Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec".split(" "),
hm=t=>{t=new Date(t);return p2(t.getHours())+":"+p2(t.getMinutes())},dm=t=>{t=new Date(t);return t.getDate()+" "+MN[t.getMonth()]},M=[["CO2","ppm",0],["Temperature","\u00b0C",1],["Humidity","%",0]],
WARN=`<svg viewBox="0 0 20 18"><path d="M10 0L20 18H0z" fill="${Y1}"/><path d="M10 6v6M10 14.2v.1" stroke="#1b1b19" stroke-width="2.4" stroke-linecap="round"/></svg>`,
OK=`<svg viewBox="0 0 20 18"><path d="M2 9l5 6L18 3" fill="none" stroke="${Y1}" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/></svg>`;
const BIG=matchMedia("(min-width:1000px)"),du=m=>m<60?m+" min":m<600?Math.floor(m/60)+"h "+p2(m%60)+"m":Math.round(m/60)+" h",most=A=>A<=2000?2000:A<=5000?5000:10000;
let H=24,one=0,d,z,lost=0,busy=0,wait=0;
async function load(h,auto){H=h;for(const q of B.children)q.setAttribute("aria-pressed",+q.dataset.h==h);wait++;
try{const get=async()=>(await fetch("/data?h="+h+(auto?"&auto=1":""))).json();let q=await get();
if(!q.known&&Q.isConnected){await fetch("/time",{method:"POST",body:new URLSearchParams({ms:Date.now()})});q=await get()}
if(h==H){d=q;lost=0;called();if(!auto||!busy)draw()}}
catch(e){if(h==H){lost=1;if(d)draw();else{const t=(Q.isConnected?"Connect to its network and reload":"Reload")+" the page.";S.textContent="No connection with the clock. "+t;tell("No connection",t)}}}wait--}
// nothing newer than 5 minutes: the sensor does not work
function draw(){const L=d.last;z=L&&d.now-L[0]<=5?[L[1],L[2]/10,L[3]]:null;busy=0;
if(BIG.matches){left();bars($("xc").lastChild,1);for(const k of[1,2]){const q=$("i"+k).parentNode;line(k,q.nextSibling,q.previousSibling,...[...q.children].slice(1))}return}
[...K.children].forEach((e,i)=>{e.setAttribute("aria-pressed",i==one);e.lastChild.textContent=z?z[i].toFixed(M[i][2])+" "+M[i][1]:"--"});
$("p").hidden=one;$("h").hidden=!one;if(!one)top3();state();$("gt").textContent=one?d.rows.length?M[one][0]+" in "+M[one][1]:"":Math.max(...d.bars)>0?EACH()+" in ppm":"";one?line(one,G,$("t"),$("v"),$("u"),$("r")):bars(G)}
function state(){const A=d.limit;S.innerHTML=lost?"No connection with the clock. Data from "+hm(d.now*6e4)+".":!z?d.last?`No new readings since ${dm(d.last[0]*6e4)}, ${hm(d.last[0]*6e4)}.`:"":one||!A?"":z[0]>A?WARN+`Above your ${A} ppm alert. Open a window.`:OK+`Below your ${A} ppm alert`}
function top3(){const A=d.limit,E=most(A),P=v=>{const a=(150+Math.max(0,Math.min(1,(v-400)/(E-400)))*240)*Math.PI/180;return[113+96*Math.cos(a),104+96*Math.sin(a)]},arc=(v,c)=>`<path d="M${P(400)}A96 96 0 ${v-400>(E-400)*.75?1:0} 1 ${P(v)}" fill=none stroke="${c}" stroke-width=15 stroke-linecap=round />`,q=P(A),k=x=>[113+(q[0]-113)*x,104+(q[1]-104)*x];
$("a").innerHTML=`<svg viewBox="0 0 226 172" aria-hidden=true>${arc(E,"#33332c")}${z?arc(Math.max(401,Math.min(E,z[0])),Y1):""}${A?`<path d="M${k(.88)}L${k(1.12)}" stroke="${WH}" stroke-width=3 stroke-linecap=round />`:""}<text x=30 y=170 text-anchor=middle>400</text><text x=196 y=170 text-anchor=middle>${E}</text></svg><div><small>CO2 now</small><b>${dots(z?""+z[0]:"--",WH)}</b><small>ppm</small></div>`;
const row=(n,k,f=x=>x)=>`<tr class=n><td colspan=2>${n}<tr>`+[0,1].map(i=>`<td>${d.avg[i]<0?"\u2013":f(d[k][i])}`).join("");
$("w").innerHTML=`<tr><th>${d.day[0]}\u2013${d.day[1]}<th>${H==24?"24 h":"All day"}`+row("Average","avg")+(A?row("Alerts","alerts")+row("Above alert","above",du):row("Highest","top"))}
// the layout for computers
const I=p=>`<svg class=i viewBox="0 0 24 24" aria-hidden=true>${p}</svg>`,AIR=I('<path d="M3 9h11a3 3 0 1 0-3-3M3 13h15a3 3 0 1 1-3 3M3 17h7"/>'),
// a window with a badge: closed with a green tick or an orange mark, open with a red mark (1 = tick)
WIN=(p,c,bg,ok,m="#1b1b19")=>`<svg viewBox="0 0 58 58" fill=none stroke=currentColor stroke-width=3 stroke-linejoin=round stroke-linecap=round aria-hidden=true><path d="${p}"/><circle cx=43.500 cy=43 r=13 fill="${c}" stroke="${bg}"/><path d="${ok?"M38 43.500l4 4 7.500-8.500":"M43.500 36.500v7M43.500 49v.1"}" stroke="${m}" stroke-width=3.600 /></svg>`,
SHUT="M3 7h42v44H3zM24 7v44M3 29h42",TILE="#31312a",
GOOD=WIN(SHUT,"#4cc26a",TILE,1),FAIR=WIN(SHUT,"#f59a23",TILE,0),
OPEN=WIN("M28 49H3V7h31M34 7L18 14v42l16-7zM18 35l16-5M26 10.500v42M41 12h7a4 4 0 1 0-4-4M41 20h12","#e5483b",Y1,0,"#fff"),
tell=(t,p,ic="",on=0)=>{const e=$("xw");e.className=on?"on":"";e.innerHTML=ic+`<div><strong>${t}</strong><span>${p}</span></div>`};
function left(){const A=d.limit,E=most(A),n=33,sx=v=>6+Math.max(0,Math.min(1,(v-400)/(E-400)))*348,L=d.last;let s="";
$("xm").innerHTML=dots(z?""+z[0]:"--",Y1,1,28);
for(let i=0;i<n;i++){const v=400+(E-400)*i/(n-1);s+=`<circle cx=${sx(v)} cy=30 r=4.300 fill="${z&&(!i||v<=z[0])?Y1:"#3a3a35"}"/>`}
if(A)s+=`<path d="M${sx(A)} 19v22" stroke="${WH}" stroke-width=3 stroke-linecap=round /><text x=${Math.max(54,Math.min(306,sx(A)))} y=11 text-anchor=middle style="fill:${WH};font-weight:650">alert ${A} ppm</text>`;
$("xs").innerHTML=`<svg viewBox="0 0 360 60" aria-hidden=true>${s}<text x=2 y=57>400</text><text x=358 y=57 text-anchor=end>${E}</text></svg>`;
if(lost)tell("No connection",`Data from ${hm(d.now*6e4)}.`);else if(!z)L?tell("No new readings",`Since ${dm(L[0]*6e4)}, ${hm(L[0]*6e4)}.`):tell("No readings yet","");
else if(!A)tell("CO2 alert is off","");else if(z[0]>A)tell("Open a window",`CO2 is above your ${A} ppm alert.`,OPEN,1);else {const f=z[0]>1000;tell(f?"Below your alert":"The air is good",`CO2 is below your ${A} ppm alert.`,f?FAIR:GOOD)};
const row=(i,t,k,u="",f=x=>x)=>`<tr><td><div>${I(i)}${t}</div>`+[0,1].map(j=>`<td>${d.avg[j]<0?"\u2013":f(d[k][j])+u}`).join(""),pp=" <small>ppm</small>",BELL='<path d="M6 16V10.500a6 6 0 0 1 12 0V16l1.500 2h-15zM10 21h4"/>';
$("xt").innerHTML=`<tr><th><div>${I('<rect x=3.500 y=5 width=17 height=15.500 rx=3 /><path d="M3.500 10h17M8 2.800V6.500M16 2.800V6.500"/>')}Last ${H==24?"24 hours":H/24+" days"}</div><th><div>${I('<circle cx=12 cy=12 r=4 /><path d="M12 2.500v2M12 19.500v2M2.500 12h2M19.500 12h2M5.300 5.300l1.400 1.400M17.300 17.300l1.400 1.400M5.300 18.700l1.400-1.400M17.300 6.700l1.400-1.400"/>')}${d.day[0]}\u2013${d.day[1]}</div><th><div>${I('<circle cx=12 cy=12 r=9 /><path d="M12 3a9 9 0 0 1 0 18z" fill=currentColor />')}All day</div>`+row('<path d="M3 12h18M6 7v0M10 16v0M14 6.500v0M18 17v0"/>',"Average","avg",pp)+(A?row(BELL,"Alerts","alerts")+row('<circle cx=12 cy=12 r=9 /><path d="M12 7v5l3.500 2"/>',"Above alert","above","",du):row('<path d="M12 20V5M6 11l6-6 6 6"/>',"Highest","top",pp));
// the icons show the values
const te=z?Math.max(0,Math.min(1,z[1]/40)):0,hu=z?z[2]/100:0,DROP="M22 4C29 16 39 26 39 37a17 17 0 0 1-34 0C5 26 15 16 22 4z";
$("i1").innerHTML=`<path d="M15 9a7 7 0 0 1 14 0v25a12 12 0 1 1-14 0z" fill=#33332c stroke=#b4b5aa stroke-width=2.500 />`+(z?`<circle cx=22 cy=44 r=7.500 fill=${Y1} /><path d="M22 44V${36-te*26}" stroke=${Y1} stroke-width=6 stroke-linecap=round />`:"");
$("i2").innerHTML=`<clipPath id=dp><path d="${DROP}"/></clipPath><g clip-path="url(#dp)"><path d="M0 0h44v58H0z" fill=#33332c />${z?`<path d="M0 ${54-hu*50}q11-5 22 0t22 0V58H0z" fill=${Y1} />`:""}</g><path d="${DROP}" fill=none stroke=#b4b5aa stroke-width=2.500 />`}
// grid with labels, common for all charts
// unit: on computers under the numbers of the axis, phones have it in the text under the chart
function grid(G,lo,hi,lines,unit,skip,T=10){const W=G.clientWidth,h=G.clientHeight,t1=d.now*6e4,t0=t1-H*36e5,L=6,R=W-40,Z=h-(T>10?28:22),X=t=>L+(t-t0)/(t1-t0)*(R-L),Y=q=>Z-(q-lo)/(hi-lo)*(Z-T);let s=BIG.matches?`<text x="${R+8}" y="${h-5}">${unit}</text>`:"";
for(const q of lines)s+=`<path d="M${L} ${Y(q)}H${R}" stroke="#30302c"/>`+(skip&&Math.abs(Y(q)-Y(skip))<12?"":`<text x="${R+8}" y="${Y(q)+4}">${q}</text>`);
const c=new Date(t0);c.setHours(H==24?Math.ceil((c.getHours()+1)/6)*6:24,0,0,0);for(;c<=t1;H==24?c.setHours(c.getHours()+6):c.setDate(c.getDate()+(H==168?W>700?1:2:7)))if(X(+c)>20&&X(+c)<R-20)s+=`<text x="${X(+c)}" y="${h-5}" text-anchor="middle">${H==24?hm(c):dm(c)}</text>`;
return{W,h,t0,t1,L,R,T,Z,X,Y,s}}
function show(G,C,s,n,pick,count,at){G.innerHTML=`<svg class=c tabindex=0 role=img aria-label="${n}" viewBox="0 0 ${C.W} ${C.h}">${C.s}${s}</svg>`;const c=G.firstChild;let i=count-1;
const go=j=>{clearTimeout(G.tm);i=Math.max(0,Math.min(count-1,j));busy=1;pick(i)};const rest=()=>{clearTimeout(G.tm);busy=0;i=count-1;pick(-1)};rest();
c.onpointermove=c.onpointerdown=e=>go(at(C.t0+(e.clientX-c.getBoundingClientRect().left-C.L)/(C.R-C.L)*(C.t1-C.t0)));c.onpointercancel=c.onblur=()=>rest();
// a finger covers the chart, so the value stays for a moment after it is lifted
c.onpointerleave=e=>{if(e.pointerType=="mouse")rest();else if(busy)G.tm=setTimeout(rest,3e3)};
c.onkeydown=e=>{const q={ArrowLeft:-1,ArrowRight:1}[e.key];if(q){e.preventDefault();go(i+(busy?q:0))}};return c}
const none=G=>{clearTimeout(G.tm);G.innerHTML="<p>No readings from this time yet.</p>"};
const EACH=()=>"Highest value "+(H==24?"in each hour":H==168?"in every 6 hours":"of each day");
function bars(G,big){const b=d.bars,N=b.length,mx=Math.max(...b),head=(q="")=>{if(big)$("xl").innerHTML=AIR+"CO2, "+EACH().toLowerCase()+`<em>${q}</em>`};if(mx<=0){head();return none(G)}
const A=d.limit,far=A>2*Math.max(1000,mx),mt=far?mx:Math.max(mx,A),st=mt>10000?5000:mt>4000?2000:1000,hi=Math.max(2000,Math.ceil(mt/st)*st),g=hi==2000?G.clientHeight<170?[0,1000,2000]:[0,500,1000,2000]:Array.from({length:hi/st+1},(_,i)=>i*st),C=grid(G,0,hi,g,"ppm",far?0:A,big?30:10),w=(C.R-C.L)/N,at=i=>C.t0+(C.t1-C.t0)*i/N;let s="";const name=i=>H==24?hm(at(i))+"\u2013"+hm(at(i+1)):H==168?dm(at(i))+", "+hm(at(i))+"\u2013"+hm(at(i+1)):dm(at(i))+" \u2013 "+dm(at(i+1)),mi=b.indexOf(mx),bw=big?w*.72:w-3,
label=(i,f)=>b[i]<0?"":`<text x="${Math.min(C.L+(i+.5)*w,C.R-f*.8)}" y="${C.Y(b[i])-8}" text-anchor=middle style="fill:${WH};font-weight:700;font-size:${f}px;paint-order:stroke;stroke:#242421;stroke-width:6px;stroke-linejoin:round">${b[i]}</text>`;
if(H==24){const e=new Date(C.t1);e.setHours(0,0,0,0);const x=C.X(+e),x8=C.X(d.from*6e4),x20=C.X(Math.min(d.now,d.to)*6e4);
if(x>=C.L&&!big)s+=`<path d="M${x} ${C.T}V${C.Z}" stroke="#77786e" stroke-dasharray="1 4" stroke-linecap="round"/>`;
if(x20-x8>4)s+=`<path d="M${x8+1.5} ${C.Z+4}H${x20-1.5}" stroke="${WH}" stroke-width="2" stroke-linecap="round"/>`}
s+=b.map((q,i)=>`<rect x="${(C.L+i*w+(w-bw)/2).toFixed(1)}" width="${bw.toFixed(1)}" y="${C.Y(Math.max(0,q)).toFixed(1)}" height="${(C.Z-C.Y(Math.max(0,q))).toFixed(1)}" rx="${Math.min(4,w/2-1.5).toFixed(1)}" fill="${!A?"#a89d2a":q>A?Y1:big?"#6b6737":"#5e5b34"}"/>`).join("");
if(A&&!far)s+=`<path d="M${C.L} ${C.Y(A)}H${C.R}" stroke="${WH}" stroke-dasharray="${big?"5 5":"2 5"}" stroke-linecap="round" stroke-width="1.5"/><text x="${C.R+8}" y="${C.Y(A)+4}" style="fill:${WH};font-weight:650">${A}</text>`;
if(big)s+="<g></g>";
show(G,C,s,"Highest CO2 over time",i=>{const c=G.firstChild;if(big){head(i<0?`peak <b>${mx} ppm</b>, ${name(mi)}`:name(i)+(b[i]<0?", no readings":` <b>${b[i]} ppm</b>`));c.lastChild.innerHTML=i<0?label(mi,14)+(N-1-mi>2?label(N-1,14):""):label(i,20)}
else if(i<0)state();else S.innerHTML=`<span>${name(i)}: ${b[i]<0?"no readings":`up to <b>${b[i]} ppm</b>`}</span>`;
c.querySelectorAll("rect").forEach((e,j)=>e.style.opacity=i<0||i==j?1:.45)},N,t=>Math.floor((t-C.t0)/(C.t1-C.t0)*N))}
// one: 1 temperature, 2 humidity; then the elements to fill
function line(one,G,et,ev,eu,er){const D=d.rows.map(r=>[r[0]*6e4,r[1],r[2]/10,r[3]]),[n,u,dec]=M[one],k=one+1,f=q=>q.toFixed(dec),s1=one==1?10:1;eu.textContent=u;et.textContent=n+" now";num(ev,z?f(z[one]):"--");er.innerHTML="";
if(!D.length)return none(G);er.innerHTML=`max<em>${f(d.max[one]/s1)}</em><br>min<em>${f(d.min[one]/s1)}</em>`;
const v=D.map(r=>r[k]);let lo=Math.min(...v),hi=Math.max(...v);if(hi-lo<3){lo-=1.5;hi+=1.5}const st=[1,2,5,10,20,50].find(s=>(hi-lo)/s<=4)||50;lo=Math.floor(lo/st)*st;hi=Math.ceil(hi/st)*st;
const g=[];for(let q=lo;q<=hi;q+=st)g.push(q);const C=grid(G,lo,hi,g,u),{X,Y,Z,T}=C;let w="",a="",f0;
D.forEach((r,i)=>{const gap=!i||r[0]-D[i-1][0]>d.step*15e4,x=X(r[0]).toFixed(1),y=Y(r[k]).toFixed(1);if(gap){if(i)a+=`V${Z}H${f0}Z`;f0=x;a+=`M${x} ${Z}V${y}`;w+=`M${x} ${y}h.1`}else{w+=`L${x} ${y}`;a+=`L${x} ${y}`}});a+=`V${Z}H${f0}Z`;
show(G,C,`<defs><linearGradient id=${G.id}e${one} x2=0 y2=1><stop stop-color=${Y1} stop-opacity=.32 /><stop offset=1 stop-color=${Y1} stop-opacity=0 /></linearGradient></defs><path d="${a}" fill="url(#${G.id}e${one})"/><path d="${w}" fill="none" stroke="${Y1}" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round"/><g></g>`,n+" over time",i=>{
const r=D[i<0?D.length-1:i];et.textContent=i<0?n+" now":dm(r[0])+", "+(H==720?"24 h average":hm(r[0]));num(ev,i<0?z?f(z[one]):"--":f(r[k]));
G.firstChild.lastChild.innerHTML=(i<0?"":`<path d="M${X(r[0])} ${T}V${Z}" stroke="#b4b5aa"/>`)+`<circle cx="${X(r[0])}" cy="${Y(r[k])}" r="10" fill="${Y1}" fill-opacity=".22"/><circle cx="${X(r[0])}" cy="${Y(r[k])}" r="5" fill="${Y1}" stroke="#1b1b19" stroke-width="2"/>`},
D.length,t=>{let i=0;D.forEach((r,j)=>{if(Math.abs(r[0]-t)<Math.abs(D[i][0]-t))i=j});return i})}
B.onclick=e=>{if(e.target.dataset.h)load(+e.target.dataset.h)};K.onclick=e=>{const q=e.target.closest("[data-i]");if(q){one=+q.dataset.i;if(d)draw()}};onresize=()=>d&&draw();
$("d").onclick=()=>{$("n").hidden=!Q.isConnected;if(d)draw()};
const called=()=>{document.title=d.name||"Clock data";$("xn").textContent=d.name};
const again=()=>{if(!document.hidden&&!wait)load(H,1)},timer=setInterval(again,6e4);document.addEventListener("visibilitychange",again);
const AGAIN="To see the data again, hold the RH% button for 5 seconds.",stop=()=>{clearInterval(timer);document.removeEventListener("visibilitychange",again);onresize=null;H=0},noAnswer=()=>{lost=1;if(d)draw()};
$("xh").innerHTML=AIR+"CO2 now<em>ppm</em>";load(24);
// the buttons of the clock, only in the home network
if(!Q.isConnected){const PL=[["Invader",'<svg viewBox="0 0 11 8" fill=currentColor aria-hidden=true><path d="M2 0h1v1H2zM8 0h1v1H8zM3 1h1v1H3zM7 1h1v1H7zM2 2h7v1H2zM1 3h2v1H1zM4 3h3v1H4zM8 3h2v1H8zM0 4h11v1H0zM0 5h1v2H0zM2 5h7v1H2zM10 5h1v2h-1zM2 6h1v1H2zM8 6h1v1H8zM3 7h2v1H3zM6 7h2v1H6z"/></svg>'],["Tetris",'<svg viewBox="0 0 17 11" fill=currentColor aria-hidden=true><path d="M0 0h5v5H0zM6 0h5v5H6zM12 0h5v5h-5zM6 6h5v5H6z"/></svg>']];
document.body.classList.add("hm");$("l").insertAdjacentHTML("afterend",`<button id=c aria-expanded=false aria-controls=y><svg viewBox="0 0 16 16" fill=none stroke=currentColor stroke-width=1.7 stroke-linecap=round aria-hidden=true><circle cx=8 cy=8 r=6.4 /><path d="M8 4.5V8l2.4 1.6"/></svg>Clock</button><div id=y role=group aria-label="Buttons of the clock"><h2>Buttons of the clock<button id=yx aria-label=Close>\u2715</button></h2><p id=yt role=status></p><div>${["TIME","TEMP","RH%","CO2"].map((n,i)=>`<button data-on=${i}>${n}</button>`).join("")}</div><div>${PL.map((p,i)=>`<button data-play=${i+1}>${p[1]}<span>${p[0]}</span></button>`).join("")}</div><a id=yu href=/update title="Update the program of the clock"><svg viewBox="0 0 24 24" fill=none stroke=currentColor stroke-width=2.4 stroke-linecap=round stroke-linejoin=round aria-hidden=true><path d="M12 16V4M7 9l5-5 5 5M5 20h14"/></svg><span>Update</span></a></div>`);
const Y=$("y"),up=()=>Y.classList.contains("up"),seen=()=>!document.hidden&&(BIG.matches||up());let s,tm,no=0;
// the light at the clock: in the dark the matrix rests
const SKY=p=>`<svg viewBox="0 0 24 24" fill="${Y1}" stroke="${Y1}" stroke-width=2.200 stroke-linecap=round stroke-linejoin=round aria-hidden=true>${p}</svg>`,
SUN=SKY('<circle cx=12 cy=12 r=4 /><path d="M12 2v2M12 20v2M2 12h2M20 12h2M4.900 4.900l1.400 1.400M17.700 17.700l1.400 1.400M4.900 19.100l1.400-1.400M17.700 6.300l1.400-1.400"/>'),MOON=SKY('<path d="M20 14.500A8.500 8.500 0 1 1 9.500 4a7 7 0 0 0 10.500 10.500z"/>'),
// yellow: GPS has a signal, gray: it has none
SAT=on=>SKY('<path stroke=none transform="rotate(-45 9.500 9.500)" d="M7 5.500h5v8H7zM.500 7H5.800v5H.500zM13.200 7h5.300v5h-5.300z"/><path fill=none stroke-width=2 d="M17 13.500a4 4 0 0 1-3.500 3.500M21.500 13.500a8 8 0 0 1-8 8"/>').replace("<svg",`<svg class="${on?"gp":"gp no"}"`),
// an icon with its meaning for the mouse and screen readers
SAY=(t,p)=>`<i role=img aria-label="${t}" title="${t}">${p}</i>`;
// s: what the clock answered, or 0
let was;const paint=()=>{const p=s&&s.play,moon=s&&s.dark&&!s.busy&&!p,t=s===0?["No answer from the clock.","No answer"]:p?["The clock is playing an animation.","On the clock"]:moon?["It is dark, so the clock is asleep.","Clock asleep"]:s&&s.busy?["The clock is busy with its network.","Clock is busy"]:["Press to change what the clock shows.","On the clock"];const h=(moon?SAY("Dark: the matrix rests",MOON):s&&!s.dark&&!s.busy?SAY("Light: the matrix works",SUN):"")+(s?SAY(s.gps?"GPS has a signal":"GPS has no signal",SAT(s.gps)):"")+`<span>${t[0]}</span><span>${t[1]}</span>`;if(h!=was)$("yt").innerHTML=was=h;
Y.querySelectorAll("[data-on]").forEach(e=>e.setAttribute("aria-pressed",!!s&&e.dataset.on==s.on));
Y.querySelectorAll("[data-play]").forEach((e,i)=>{const on=p==i+1;e.disabled=!s||p||s.dark||s.busy;e.className=on?"on":"";e.lastChild.textContent=on?"Playing":PL[i][0]})};
// asks what the clock shows, or presses a button; a late answer to an earlier question does not count
const ask=async q=>{clearTimeout(tm);const me=++no;let a=0;try{const r=await fetch(q?"/press":"/buttons",q?{method:"POST",body:new URLSearchParams(q)}:{});if(r.ok)a=await r.json()}catch(e){}if(me!=no)return;s=a;paint();tm=setTimeout(wake,s&&s.play?1000:3000)},
wake=()=>{clearTimeout(tm);if(seen())ask();else tm=setTimeout(wake,3000)},open=on=>{Y.classList.toggle("up",on);$("c").setAttribute("aria-expanded",on);wake()};
Y.onclick=e=>{const q=e.target.closest("[data-on],[data-play]");if(q)ask({...q.dataset})};$("c").onclick=()=>open(!up());$("yx").onclick=()=>{open(false);$("c").focus()};Y.onkeydown=e=>{if(e.key=="Escape"&&up())$("yx").click()};
document.addEventListener("visibilitychange",wake);BIG.addEventListener("change",wake);paint();wake()}
)html";

void data_page_send(WebServer &server, bool can_disconnect) {
  web_send_page(server, "DATA", STYLES, BODY, SCRIPT, can_disconnect);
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
  // with 30 days, changes between day and night would hide the trend
  sum.step = hours == 720 ? 24 * 60 : hours * 60 / N_POINTS;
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
  // empty: the page calls it just "Clock"
  body += "\"name\":\"" + (clock_name_is_default() ? String() : clock_name()) + "\",";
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
  bool broken_off;
  uint32_t since; // minute
  // Converting the time is slow, so it is done once for every 15 minutes
  uint32_t quarter;
  char quarter_text[16]; // "2026-12-30 21:"
  int quarter_minute;
};

static bool send_buffer(CsvWriter &csv) {
  // the phone may have disconnected
  if (!csv.server->client().connected()) {
    csv.broken_off = true;
    return false;
  }
  watchdog_feed();
  csv.server->sendContent(csv.buffer, csv.length);
  csv.length = 0;
  if (csv.n_all > 0) csv.on_progress(csv.n_done >= csv.n_all ? 100 : csv.n_done * 100 / csv.n_all);
  return true;
}

static bool add_csv_line(const LogEntry &entry, void *context) {
  CsvWriter &csv = *(CsvWriter *)context;
  if (entry.minute < csv.since) return true;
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
  uint32_t now = time(nullptr) / 60;
  const uint32_t limit = DATA_LOG_DAYS * 24 * 60;
  if (time_is_known(now)) csv.since = now - limit;
  csv.n_all = std::min<size_t>(data_log_count(), limit);
  on_progress(0);

  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition", "attachment; filename=clock.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "");
  csv.length = snprintf(csv.buffer, sizeof(csv.buffer), "time,co2_ppm,temperature_c,humidity_percent\r\n");
  data_log_for_each(add_csv_line, &csv, csv.since);
  if (csv.broken_off || (csv.length > 0 && !send_buffer(csv))) return;
  server.sendContent("");
  on_progress(100);
}
