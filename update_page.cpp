#include "update_page.hpp"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_random.h>
#include <mbedtls/sha256.h>
#include <algorithm>

#include "ap_portal.hpp"
#include "config.hpp"
#include "messages.hpp"
#include "web_page.hpp"
#include "wifi_manager.hpp"

// The page looks for this text in the chosen file, to refuse other files and to show the version
static const char VERSION[] = "flipdot-clock-version:" FIRMWARE_VERSION ";";
static const size_t VERSION_START = sizeof("flipdot-clock-version:") - 1;

static const char STYLES[] = R"html(main .v{flex:none;flex-direction:row;justify-content:space-between;align-items:center;background:#242421;border-radius:16px;padding:12px 18px;margin-bottom:14px}.v span,small{color:#b4b5aa;font-size:14px}
.z{display:flex;flex-direction:column;align-items:center;gap:5px;border:1.5px dashed #77786c;border-radius:16px;padding:22px;cursor:pointer;text-align:center}.z.on{border-color:#f2e01e}.z:focus-within{outline:2px solid #f1f1ea;outline-offset:2px}.z svg{width:30px;flex:none}.z b{font-size:17px;overflow-wrap:anywhere}.z small{display:block;white-space:pre-line}.z u{display:none;color:#d3d4c9}.z input{position:absolute;opacity:0;width:1px;height:1px}
.z.ok{flex-direction:row;gap:14px;text-align:left;border-color:#31312a;background:#31312a;padding:15px 17px}.z.ok u{display:block;margin-left:auto;font-size:14px}.z.ok b{font-size:15px}.z.ok{gap:11px}
.c{margin:auto 0;text-align:center;flex:none!important}.c svg{width:84px;margin:0 auto}.c h2{margin:14px 0 0}#pc{font-size:58px;font-weight:700;line-height:1.1;font-variant-numeric:tabular-nums}#br{height:14px;border-radius:9px;background:#33332f;overflow:hidden;margin-top:12px}#br i{display:block;height:100%;width:0;background:#f2e01e}
@media(pointer:coarse){.dr{display:none!important}}@media(min-width:1000px){body{min-height:540px;margin-top:9vh}}</style><title>Clock update</title>
)html";

static const char BODY[] = R"html(<div id=s2 hidden><label class=z id=dz><svg viewBox="0 0 24 24" fill=none stroke=#f2e01e stroke-width=1.8 stroke-linejoin=round stroke-linecap=round aria-hidden=true><path d="M6 3h8l5 5v13H6zM14 3v5h5M12.500 18v-6M10 14.500l2.500-2.500 2.500 2.500"/></svg><div><b id=fn>Choose the .bin file</b><small id=fi></small><small class=dr id=dr>or drop it here</small></div><u>Change</u><input type=file id=fl></label><p id=tx role=status></p><button class=d id=up disabled>Update</button></div>
<div id=s3 class=c hidden><div id=pc>0%</div><div id=br><i></i></div><p>Sending the program<br>Keep this page open and the power on.</p></div>
<div id=s4 hidden><div class=c role=status><svg viewBox="0 0 58 58" fill=none stroke-linecap=round stroke-linejoin=round aria-hidden=true><circle cx=29 cy=29 r=26 /><path stroke=#1b1b19 stroke-width=5 /></svg><h2 id=rt></h2><p id=rp></p></div><button class=d id=ag>Try again</button></div></main>
)html";

static const char SCRIPT[] = R"html(const UNLOCK=["/update/unlock","unlock:"],NOPASS="Your WiFi has no password, so anybody could change the program of the clock. Use the USB cable.";
// the version is above the password too, it is not a secret
$("m").insertAdjacentHTML("afterbegin","<div class=v id=vb><span>Installed now</span><b id=iv></b></div>");
function installed(r){$("iv").textContent="Version "+r.version}
function unlocked(r){installed(r);show(2)}
let data;
const OLD="The clock still runs the previous version.",wait=ms=>new Promise(r=>setTimeout(r,ms)),show=n=>{for(let i=1;i<5;i++)$("s"+i).hidden=i!=n;$("bk").hidden=n==3;$("vb").hidden=n>2};
function end(ok,title,text,more){show(4);const s=$("s4").querySelector("svg");s.firstChild.setAttribute("fill",ok?"#4cc26a":"#f59a23");s.lastChild.setAttribute("d",ok?"M18 30l8 9 15-19":"M29 16v16M29 42v.1");$("rt").textContent=title;$("rp").replaceChildren(text,document.createElement("br"),more);$("ag").hidden=ok}
const fail=(t,m=OLD)=>end(0,"Not updated",t,m);
async function choose(f){if(!f)return;data=0;$("up").disabled=true;$("dz").classList.add("ok");$("fn").textContent=f.name;$("fi").textContent=(f.size/1e6).toFixed(2)+" MB";$("dr").hidden=true;$("tx").textContent="";
const bad=t=>$("tx").textContent=t;if(f.size>info.max)return bad("This file is too big. Choose the one with the name ending in .ino.bin.");
let b;try{b=new Uint8Array(await f.arrayBuffer())}catch(e){return bad("The file could not be read.")}
const v=/flipdot-clock-version:([\w :,.-]{1,30});/.exec(new TextDecoder("latin1").decode(b));if(b[0]!=0xE9||!v)return bad("This file is not a program for this clock.");
data=b;$("fi").textContent+="\nVersion "+v[1];bad("Keep the power on. Readings and settings stay on the clock.");$("up").disabled=false}
$("fl").onchange=e=>choose(e.target.files[0]);for(const n of["dragover","dragleave","drop"])addEventListener(n,e=>{e.preventDefault();$("dz").classList.toggle("on",n=="dragover");if(n=="drop"&&!$("s2").hidden)choose(e.dataTransfer.files[0])});
const send=()=>new Promise(done=>{const h=hex(sha(data)),x=new XMLHttpRequest;let all=0;x.open("POST","/update");x.setRequestHeader("X-Update",info.nonce+h+hmac(pass,"update:"+info.nonce+":"+h));x.setRequestHeader("Content-Type","application/octet-stream");
x.upload.onprogress=e=>{const p=Math.min(99,Math.floor(e.loaded*100/data.length));$("pc").textContent=p+"%";$("br").firstChild.style.width=p+"%"};x.upload.onload=()=>all=1;
x.onload=()=>{try{done(JSON.parse(x.responseText))}catch(e){done({result:"failed"})}};x.onerror=()=>done({result:all?"silent":"lost"});x.send(data)});
$("up").onclick=async()=>{$("pc").textContent="0%";$("br").firstChild.style.width=0;show(3);let r,slot;await wait(50);try{for(let i=0;i<2;i++){await ask("/update/info");slot=info.slot;if(info.busy)break;r=await send();if(r.result!="old")break}}catch(e){r={result:"lost"}}
if(info.busy)return fail("The clock has its own network open. Close Clock-Setup or Clock-Data first.");const k=r.result;
if(k=="wrong"||k=="wait"){show(1);wrong(k=="wait"?later(r.wait):"Wrong password.");return}
if(k!="ok"&&k!="silent")return fail(k=="lost"?"The connection was lost.":"The clock did not accept this file.");
// without an answer it is not known yet if the whole file has arrived
const sure=k=="ok";if(sure)end(1,"Updated","The clock is restarting. Do not unplug it for 2 minutes.","The readings open by themselves.");
const t0=Date.now();await wait(4000);for(;Date.now()-t0<18e4;await wait(2000)){const c=new AbortController,t=setTimeout(()=>c.abort(),4000);let q;try{q=await(await fetch("/update/info",{cache:"no-store",signal:c.signal})).json()}catch(e){}clearTimeout(t);
if(!q)continue;const old=q.up*1000>Date.now()-t0+3000;if(old&&sure)continue;if(q.slot!=slot){location="/";return}if(old)return fail("The connection was lost.");return fail("The new version did not start.","The clock went back to the previous one.")}
if(!sure)fail("The clock does not answer.","Check its small display and reload this page.");else end(1,"Updated","The clock has not answered yet.","Check its small display and open the page again.")};
$("ag").onclick=()=>show(2);
)html";

void update_page_send(WebServer &server) { web_send_page(server, "UPDATE", STYLES, BODY, SCRIPT, false, true); }

// The question to answer with the password, each one only once
static String nonce;
static int n_wrong = 0;
static bool blocked = false;
static unsigned long blocked_since_ms = 0;

static void new_nonce() {
  char text[33];
  for (int i = 0; i < 4; i += 1) snprintf(text + 8 * i, 9, "%08lx", (unsigned long)esp_random());
  nonce = text;
}

static int seconds_to_wait() {
  if (!blocked) return 0;
  unsigned long elapsed = millis() - blocked_since_ms;
  if (elapsed < UPDATE_BLOCK_MS) return (UPDATE_BLOCK_MS - elapsed + 999) / 1000;
  blocked = false;
  n_wrong = 0;
  return 0;
}

void update_page_answer(WebServer &server, const char *result, const char *session) {
  if (nonce.isEmpty()) new_nonce();
  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *next = esp_ota_get_next_update_partition(nullptr);
  char text[360];
  snprintf(text, sizeof(text), "{\"result\":\"%s\",\"nonce\":\"%s\",\"version\":\"%.*s\",\"wait\":%d,\"pass\":%d,\"busy\":%d,\"slot\":\"%s\",\"max\":%lu,\"up\":%lu,\"session\":\"%s\"}",
    result, nonce.c_str(), (int)(sizeof(VERSION) - VERSION_START - 2), VERSION + VERSION_START, seconds_to_wait(), wifi_has_password(),
    ap_portal_is_active() || ap_portal_data_is_active(), running ? running->label : "", next ? (unsigned long)next->size : 0UL, millis() / 1000, session);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", text);
}

// "ok", or the reason of refusing for the page
static const char *check_code(const String &used_nonce, const String &code, const char *message_start, const String &message_end) {
  if (!wifi_has_password()) return "wrong";
  if (seconds_to_wait() > 0) return "wait";
  if (nonce.isEmpty() || !(used_nonce == nonce)) return "old";

  String message = message_start;
  message += nonce;
  message += message_end;
  nonce = "";
  if (wifi_password_proves(message, code)) {
    n_wrong = 0;
    return "ok";
  }
  n_wrong += 1;
  if (n_wrong < UPDATE_MAX_WRONG) return "wrong";
  blocked = true;
  blocked_since_ms = millis();
  return "wait";
}

void update_page_send_info(WebServer &server) { update_page_answer(server, ""); }

const char *update_page_check(WebServer &server, const char *start) {
  return check_code(server.arg("nonce"), server.arg("code"), start, "");
}

void update_page_unlock(WebServer &server) { update_page_answer(server, update_page_check(server, "unlock:")); }

// The file being received
static const char *result = "failed";
static bool receiving = false;
static esp_ota_handle_t handle;
static const esp_partition_t *target = nullptr;
static mbedtls_sha256_context checksum;
static String wanted_checksum;
static size_t file_size = 0;
static bool restart_wanted = false;
static unsigned long restart_since_ms = 0;

static void stop_receiving() {
  if (!receiving) return;
  receiving = false;
  esp_ota_abort(handle);
  mbedtls_sha256_free(&checksum);
}

static void start_receiving(WebServer &server) {
  stop_receiving();
  result = "failed";
  if (restart_wanted) return;
  // The server reads headers before the file, but arguments from the address only
  // for other requests. In the header: nonce (32 characters), checksum (64), code (64).
  String header = server.header(UPDATE_HEADER);
  if (header.length() != 160) return;
  wanted_checksum = header.substring(32, 96);
  String end = ":";
  end += wanted_checksum;
  const char *checked = check_code(header.substring(0, 32), header.substring(96), "update:", end);
  if (strcmp(checked, "ok") != 0) {
    result = checked;
    return;
  }

  file_size = server.clientContentLength();
  target = esp_ota_get_next_update_partition(nullptr);
  if (target == nullptr || file_size == 0 || file_size > target->size) return;
  // this program has just shown that it can do it again
  update_page_confirm();
  if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) return;
  mbedtls_sha256_init(&checksum);
  mbedtls_sha256_starts(&checksum, 0);
  receiving = true;
  message("[Update] Receiving a new program.");
}

static void finish_receiving(size_t received) {
  uint8_t sum[32];
  char text[65];
  mbedtls_sha256_finish(&checksum, sum);
  for (int i = 0; i < 32; i += 1) snprintf(text + 2 * i, 3, "%02x", sum[i]);
  if (received != file_size || !(wanted_checksum == text)) {
    stop_receiving();
    return;
  }
  receiving = false;
  mbedtls_sha256_free(&checksum);
  // this also checks if it is a complete program
  if (esp_ota_end(handle) != ESP_OK || esp_ota_set_boot_partition(target) != ESP_OK) return;
  result = "ok";
}

void update_page_receive(WebServer &server, bool allowed, void (*on_progress)(int percent)) {
  HTTPRaw &raw = server.raw();
  switch (raw.status) {
    case RAW_START:
      if (allowed) {
        start_receiving(server);
      } else {
        stop_receiving();
        result = "busy";
      }
      if (receiving) on_progress(0);
      break;
    case RAW_WRITE:
      if (!receiving) break; // refused, the rest is only read
      if (esp_ota_write(handle, raw.buf, raw.currentSize) != ESP_OK) {
        stop_receiving();
        break;
      }
      mbedtls_sha256_update(&checksum, raw.buf, raw.currentSize);
      // 100% only when everything has been checked
      on_progress(std::min<size_t>(99, raw.totalSize * 100 / file_size));
      break;
    case RAW_END:
      if (!receiving) break;
      finish_receiving(raw.totalSize);
      if (strcmp(result, "ok") == 0) on_progress(100);
      break;
    case RAW_ABORTED:
      stop_receiving();
      message("[Update] Broken off, the program is not changed.");
      break;
  }
}

void update_page_finish(WebServer &server) {
  bool good = strcmp(result, "ok") == 0;
  message(good ? "[Update] The new program is ready, restarting." : "[Update] Refused, the program is not changed.");
  update_page_answer(server, result);
  result = "failed";
  if (!good) return;
  restart_wanted = true;
  restart_since_ms = millis();
}

bool update_page_wants_restart() { return restart_wanted && millis() - restart_since_ms >= UPDATE_RESTART_DELAY_MS; }

// Asked by the Arduino core at power-up: don't accept a new program right away
extern "C" bool verifyRollbackLater() { return true; }

void update_page_confirm() {
  static bool done = false;
  if (done) return;
  done = true;
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) return;
  esp_ota_mark_app_valid_cancel_rollback();
  message("[Update] The new program works.");
}
