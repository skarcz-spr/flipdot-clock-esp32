#include "web_page.hpp"

#include <string.h>

// colours of the clock: yellow dots on black
static const char START[] = R"html(<!DOCTYPE html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><style>
*{box-sizing:border-box}[hidden]{display:none!important}html{background:#1b1b19;color-scheme:dark}
body{margin:0 auto;max-width:430px;min-height:100vh;min-height:100svh;padding:14px 18px 18px;color:#f1f1ea;font:16px/1.35 system-ui,sans-serif;display:flex;flex-direction:column;-webkit-tap-highlight-color:transparent}
button,a{font:inherit;color:inherit;border:0;background:none;cursor:pointer;text-decoration:none}button:focus-visible,a:focus-visible,.c:focus-visible{outline:2px solid #f1f1ea;outline-offset:2px}
header{display:flex;align-items:center;justify-content:space-between;min-height:40px;margin-bottom:14px}h1{font-size:30px;line-height:1;margin:0}main{display:contents}
.dt{display:inline-block;height:1em;vertical-align:bottom}
#q{display:inline-flex;align-items:center;gap:7px;min-height:40px;padding:9px 15px;border-radius:99px;font-size:14px;white-space:nowrap;box-shadow:inset 0 0 0 1.5px #8b8c81}#q svg{width:16px}#q.on{background:#f2e01e;color:#1b1b19;box-shadow:none;font-weight:650}
.k{display:grid;grid-auto-columns:minmax(0,1fr);grid-auto-flow:column;gap:8px}.k button{background:#242421;border-radius:18px;padding:11px;text-align:left}.k [aria-pressed=true]{background:#33332c;box-shadow:inset 0 0 0 1.5px #f2e01e}.k span{display:block;font-size:12px;color:#b4b5aa}.k strong{display:block;font-size:16px;font-weight:650;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font-variant-numeric:tabular-nums}
.d{display:flex;align-items:center;justify-content:center;gap:9px;font-weight:650;padding:15px;border-radius:18px;background:#f2e01e;color:#1b1b19;margin-top:10px}.d svg{width:17px}.d:active,.k button:active,#q:active{opacity:.75}
.o{margin:auto 0;text-align:center}.o h2{font-size:26px;margin:18px 0 8px;overflow-wrap:anywhere}.o p{color:#b4b5aa;margin:0 auto 12px;max-width:290px;overflow-wrap:anywhere}@media(max-width:345px){.k button{padding:10px 9px}.k strong{font-size:14px}}
)html";

static const char HEADER_BEFORE_NAME[] = R"html(<header><h1 id=l>)html";
static const char HEADER_AFTER_NAME[] = R"html(</h1><button id=q><svg viewBox="0 0 18 18" fill=none stroke=currentColor stroke-width=2.2 stroke-linecap=round aria-hidden=true><path d="M9 2v6.5M5 4.6a6.3 6.3 0 1 0 8 0"/></svg>Disconnect</button></header><div class=o id=o role=status hidden></div>
)html";

static const char SCRIPT[] = R"html(<script>
const $=i=>document.getElementById(i),Q=$("q"),Y1="#f2e01e",WH="#f1f1ea",
// text made of dots; digits as on the matrix, a row of dots is one base 32 digit
GL={"0":"ehhjlphhe","1":"4c444444e","2":"eh1248ggu","3":"eh11e11he","4":"26aiv2222","5":"vgggu11he","6":"ehgguhhhe","7":"v11248ggg","8":"ehha4ahhe","9":"ehhhf111e",":":"022202220","-":"0000f0000",".":"000000033","S":"ehgge11he","E":"vgggugggv","U":"hhhhhhhhe","P":"uhhhugggg","D":"uhhhhhhhu","A":"ehhhvhhhh","T":"v44444444"},GW={":":3,"-":4,".":2};
// w: number of columns, the text is in the middle
function dots(t,col,pad,w){let R=Array(9).fill(pad?"0":"");[...t].forEach((c,i)=>{for(let y=0;y<9;y++)R[y]+=(i?"0":"")+parseInt(GL[c][y],32).toString(2).padStart(GW[c]||5,0)});let on="",off="";if(w)R=R.map(r=>("0".repeat(Math.max(0,w-r.length>>1))+r).padEnd(w-1,0));
R.forEach((r,y)=>{if(pad)r+="0";[...r].forEach((v,x)=>{const p=`M${x+.5} ${y+.5}h0`;v=="1"?on+=p:off+=p})});const n=R[0].length+(pad?1:0);
return`<svg class=dt role=img aria-label="${t}" viewBox="0 0 ${n} 9" style="width:${(n/9).toFixed(3)}em"><g stroke-width=".86" stroke-linecap=round>${pad?`<path stroke="#363632" d="${off}"/>`:""}<path stroke="${col}" d="${on}"/></g></svg>`}
$("l").innerHTML=dots($("l").textContent,Y1,1);
// a message in place of the whole page
function view(t,ps,tick){$("m").hidden=1;$("o").hidden=0;$("o").innerHTML=(tick?`<svg width=64 height=64 viewBox="0 0 64 64"><circle cx=32 cy=32 r=30 fill=#33332c /><path d="M20 33l8 9 17-20" fill=none stroke=${Y1} stroke-width=5 stroke-linecap=round stroke-linejoin=round /></svg>`:"")+"<h2></h2>"+ps.map(()=>"<p></p>").join("");$("o").querySelector("h2").textContent=t;$("o").querySelectorAll("p").forEach((e,i)=>e.textContent=ps[i])}
// two taps, so that nobody disconnects by accident
const QT=Q.innerHTML;let qt;const calm=()=>{Q.classList.remove("on");Q.innerHTML=QT;Q.disabled=false};
Q.onclick=async()=>{clearTimeout(qt);if(!Q.classList.contains("on")){Q.classList.add("on");Q.textContent="Tap again to disconnect";qt=setTimeout(calm,4000);return}
Q.disabled=true;Q.textContent="Disconnecting...";try{if(!(await fetch("/disconnect",{method:"POST"})).ok)throw 0}catch(e){calm();noAnswer();return}
stop();Q.remove();view("Disconnected",["The clock shows the time again. Your phone goes back to its usual WiFi.",AGAIN],1)};
)html";

static const char END[] = "</script></html>";

void web_send_page(WebServer &server, const char *name, const char *styles, const char *body, const char *script,
                   bool can_disconnect) {
  const char *parts[] = {START, styles, HEADER_BEFORE_NAME, name, HEADER_AFTER_NAME, body, SCRIPT, can_disconnect ? "" : "Q.remove();", script, END};
  size_t length = 0;
  for (const char *part : parts) length += strlen(part);

  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(length);
  server.send(200, "text/html", "");
  for (const char *part : parts) server.sendContent(part, strlen(part));
}
