// ALGER HOMTI — Linux host player (software GLES3 via ANGLE/SwiftShader).
// Renders the shared ElBahdja NativeEngine and streams PNG frames over HTTP so the
// game can be played in a browser without a GPU, X11 or Android SDK.
#include "NativeEngine.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>

using namespace ElBahdja::Android;

namespace {
int gW = 480, gH = 270;
std::mutex gFrameMtx;
std::vector<uint8_t> gLatestPng;
bool gFrameJpeg = false;
uint64_t gFrameSerial = 0;

std::atomic<float> gMoveX{0}, gMoveY{0}, gCamDx{0}, gCamDy{0};
std::atomic<int> gAction{-1}, gActionParam{0}, gSetting{-1};
std::atomic<float> gSettingValue{0};
std::atomic<bool> gRunning{true};
std::atomic<float> gTel[213];
std::atomic<float> gRenderFps{0};
std::string gVehicleName;
std::mutex gVehicleMtx;

uint32_t Crc32(const uint8_t* d, size_t n) {
    static uint32_t table[256]; static bool init = false;
    if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; table[i] = c; } init = true; }
    uint32_t c = 0xFFFFFFFFu; for (size_t i = 0; i < n; i++) c = table[(c ^ d[i]) & 0xFF] ^ (c >> 8); return c ^ 0xFFFFFFFFu;
}
void PutBE32(std::vector<uint8_t>& v, uint32_t x) { v.push_back(x >> 24); v.push_back(x >> 16); v.push_back(x >> 8); v.push_back(x); }
void Chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    PutBE32(out, (uint32_t)data.size()); size_t start = out.size();
    out.insert(out.end(), type, type + 4); out.insert(out.end(), data.begin(), data.end());
    PutBE32(out, Crc32(out.data() + start, out.size() - start));
}
// Minimal valid PNG encoder using zlib "stored" deflate blocks (no compression dependency).
std::vector<uint8_t> EncodePng(const uint8_t* rgba, int w, int h) {
    std::vector<uint8_t> raw; raw.reserve((size_t)h * (w * 4 + 1));
    for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgba + (size_t)(h - 1 - y) * w * 4, rgba + (size_t)(h - y) * w * 4); }
    std::vector<uint8_t> z; z.push_back(0x78); z.push_back(0x01);
    size_t off = 0;
    while (off < raw.size()) {
        size_t block = std::min<size_t>(65535, raw.size() - off);
        z.push_back(off + block == raw.size() ? 1 : 0);
        z.push_back((uint8_t)(block & 0xFF)); z.push_back((uint8_t)(block >> 8));
        z.push_back((uint8_t)(~block & 0xFF)); z.push_back((uint8_t)((~block >> 8) & 0xFF));
        z.insert(z.end(), raw.begin() + off, raw.begin() + off + block); off += block;
    }
    uint32_t a = 1, b = 0; for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    PutBE32(z, (b << 16) | a);
    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> ihdr; PutBE32(ihdr, w); PutBE32(ihdr, h); ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});
    Chunk(out, "IHDR", ihdr); Chunk(out, "IDAT", z); Chunk(out, "IEND", {});
    return out;
}

const char* kHtml = R"HTML(<!doctype html><html><head><meta charset="utf-8"><title>ALGER HOMTI — معاينة حية</title>
<style>html,body{margin:0;background:#0b0e12;color:#e8eef5;font-family:system-ui,Segoe UI,Arial;overflow:hidden}
#wrap{position:relative;width:100vw;height:100vh;display:flex;align-items:center;justify-content:center}
img{max-width:100vw;max-height:100vh;image-rendering:auto;background:#000}
#hud{position:absolute;left:12px;top:10px;background:rgba(8,12,18,.62);padding:8px 12px;border-radius:10px;font-size:13px;line-height:1.55;pointer-events:none;white-space:pre}
#help{position:absolute;right:12px;bottom:10px;background:rgba(8,12,18,.62);padding:8px 12px;border-radius:10px;font-size:12px;line-height:1.5;text-align:right}
#stop{position:absolute;right:12px;top:10px;background:#a33;color:#fff;border:0;border-radius:8px;padding:6px 12px;cursor:pointer}
#note{position:absolute;left:50%;transform:translateX(-50%);bottom:8px;font-size:11px;color:#8fa3b8}
</style></head><body><div id="wrap"><img id="v" alt="live"><div id="hud">جارٍ التشغيل…</div>
<button id="stop">إيقاف</button><div id="help">W/S أو ↑/↓ تحرك · A/D أو ←/→ دوران/تحريف<br>سحب بالفأرة = كاميرا · مسافة = قفزة<br>H بوق · G تحية · V بدّل مركبة · B اركب/انزل · T اسرق سيارة<br>1..5 أحياء · R إعادة ضبط الحركة</div><div id="note">Software GLES3 (SwiftShader) — الإطارات تُولَّد على خادم التطوير ثم تُبَث هنا</div></div>
<script>
const img=document.getElementById('v'),hud=document.getElementById('hud');
let last=performance.now(),fps=0,keys={};const map={KeyW:'y',KeyS:'y',ArrowUp:'y',ArrowDown:'y',KeyA:'x',KeyD:'x',ArrowLeft:'x',ArrowRight:'x'};
function sendMove(){let x=0,y=0;if(keys.KeyW||keys.ArrowUp)y+=1;if(keys.KeyS||keys.ArrowDown)y-=1;if(keys.KeyD||keys.ArrowRight)x+=1;if(keys.KeyA||keys.ArrowLeft)x-=1;
 fetch('/api/move?x='+x+'&y='+y).catch(()=>{});}
addEventListener('keydown',e=>{if(map[e.code]){keys[e.code]=1;sendMove();e.preventDefault();return;}
 const a={KeyH:[6,0],KeyG:[7,0],KeyV:[8,0],KeyB:[1,0],KeyT:[12,0],KeyJ:[4,2],KeyK:[2,0],KeyL:[3,0],KeyR:null,Digit1:null,Digit2:null,Digit3:null,Digit4:null,Digit5:null}[e.code];
 if(e.code==='Space'){fetch('/api/hold?jump=1');setTimeout(()=>fetch('/api/hold?jump=0'),180);e.preventDefault();return;}
 if(e.code==='KeyR'){fetch('/api/move?x=0&y=0').catch(()=>{});return;}
 if(e.code.startsWith('Digit')){fetch('/api/teleport?d='+e.code.slice(5)).catch(()=>{});return;}
 if(a)fetch('/api/action?id='+a[0]+'&p='+a[1]).catch(()=>{});});
addEventListener('keyup',e=>{if(map[e.code]){keys[e.code]=0;sendMove();}});
let drag=false,lx=0,ly=0;img.addEventListener('mousedown',e=>{drag=true;lx=e.clientX;ly=e.clientY;});
addEventListener('mouseup',()=>drag=false);addEventListener('mousemove',e=>{if(!drag)return;let dx=e.clientX-lx,dy=e.clientY-ly;lx=e.clientX;ly=e.clientY;
 fetch('/api/cam?dx='+dx+'&dy='+dy).catch(()=>{});});
document.getElementById('stop').onclick=()=>{fetch('/api/quit');};
function tick(){const now=performance.now();fps=0.9*fps+0.1*(1000/Math.max(1,now-last));last=now;
 fetch('/api/telemetry').then(r=>r.json()).then(t=>{hud.textContent='FPS(عرض) '+fps.toFixed(1)+' · الهندسة '+(t.kTri||0).toFixed(1)+'k مثلث · '+t.draws+' رسمة/إطار\\nالموقع '+t.x.toFixed(1)+', '+t.z.toFixed(1)+' · '+t.place+'\\n'+(t.vehicle||'على الأقدام')+' · عداد '+t.dinar+' دج · نجوم '+t.wanted;}).catch(()=>{});
 setTimeout(tick,900);}tick();
</script></body></html>)HTML";

std::string ReadLine(int fd) {
    // Peek until the first request line is fully available, then consume it.
    std::string buf;
    for (int tries = 0; tries < 500; ++tries) {
        char tmp[1024];
        ssize_t n = recv(fd, tmp, sizeof(tmp), MSG_PEEK | MSG_DONTWAIT);
        if (n > 0) {
            buf.assign(tmp, tmp + n);
            size_t nl = buf.find('\n');
            if (nl != std::string::npos) {
                std::string consumed = buf.substr(0, nl + 1);
                (void)!recv(fd, tmp, consumed.size(), MSG_WAITALL);
                if (!consumed.empty() && consumed.back() == '\n') consumed.pop_back();
                if (!consumed.empty() && consumed.back() == '\r') consumed.pop_back();
                return consumed;
            }
        } else if (n == 0) {
            return "";
        }
        usleep(2000);
    }
    return "";
}
std::string UrlDecode(const std::string& in) { std::string o; for (size_t i = 0; i < in.size(); i++) { if (in[i] == '%' && i + 2 < in.size()) { o.push_back((char)strtol(in.substr(i + 1, 2).c_str(), nullptr, 16)); i += 2; } else if (in[i] == '+') o.push_back(' '); else o.push_back(in[i]); } return o; }
double Param(const std::string& q, const char* key, double def = 0) { std::string k = std::string(key) + "="; size_t p = q.find(k); if (p == std::string::npos) return def; p += k.size(); size_t e = q.find('&', p); return atof(UrlDecode(q.substr(p, e == std::string::npos ? std::string::npos : e - p)).c_str()); }

void SendAll(int fd, const void* data, size_t n) { const char* p = (const char*)data; while (n) { ssize_t k = send(fd, p, n, MSG_NOSIGNAL); if (k <= 0) return; p += k; n -= (size_t)k; } }
void SendStr(int fd, const std::string& s) { SendAll(fd, s.data(), s.size()); }

void HandleRequest(int fd, const std::string& rawTarget) {
    std::string path = rawTarget;
    size_t qpos = path.find('?'); std::string q = qpos == std::string::npos ? "" : path.substr(qpos + 1);
    if (qpos != std::string::npos) path = path.substr(0, qpos);
    if (path == "/" || path == "/index.html") {
        SendStr(fd, "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: " + std::to_string(strlen(kHtml)) + "\r\nConnection: close\r\n\r\n" + std::string(kHtml));
    } else if (path == "/stream") {
        SendStr(fd, "HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
        uint64_t sent = 0;
        while (gRunning) {
            std::vector<uint8_t> png; uint64_t serial;
            { std::lock_guard<std::mutex> lk(gFrameMtx); if (gFrameSerial == sent) png.clear(); else { png = gLatestPng; serial = gFrameSerial; } }
            if (png.empty()) { usleep(120 * 1000); continue; }
            std::string hdr = "\r\n--frame\r\nContent-Type: " + std::string(gFrameJpeg ? "image/jpeg" : "image/png") + "\r\nContent-Length: " + std::to_string(png.size()) + "\r\n\r\n";
            if (send(fd, hdr.data(), hdr.size(), MSG_NOSIGNAL) <= 0) return;
            if (send(fd, png.data(), png.size(), MSG_NOSIGNAL) <= 0) return;
            { std::lock_guard<std::mutex> lk(gFrameMtx); sent = gFrameSerial; }
        }
    } else if (path == "/api/move") { gMoveX = (float)Param(q, "x"); gMoveY = (float)Param(q, "y"); SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); }
    else if (path == "/api/cam") { gCamDx = gCamDx + (float)Param(q, "dx"); gCamDy = gCamDy + (float)Param(q, "dy"); SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); }
    else if (path == "/api/hold") { static bool jump = false; jump = Param(q, "jump") > 0.5; SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); gAction = jump ? 900 : 901; }
    else if (path == "/api/action") { gActionParam = (int)Param(q, "p"); gAction = (int)Param(q, "id"); SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); }
    else if (path == "/api/teleport") { gSettingValue = (float)Param(q, "d"); gSetting = SET_TELEPORT_SPOT; SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); }
    else if (path == "/api/quit") { gRunning = false; SendStr(fd, "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n"); }
    else if (path == "/api/telemetry") {
        char buf[1024];
        static const char* kDistricts[5] = {"الجزائر الوسطى", "المقام الشهيد", "باب الوادي", "الحراش", "بئر مراد رايس"};
        const float px = (float)gTel[0], pz = (float)gTel[2];
        const int district = (pz > 140.0f) ? 1 : (pz < -60.0f) ? 2 : (px > 130.0f) ? 3 : (px < -70.0f) ? 4 : 0;
        const char* vehicle = gVehicleName.empty() ? "على الأقدام (Lacoste)" : gVehicleName.c_str();
        snprintf(buf, sizeof(buf), "{\"x\":%.1f,\"z\":%.1f,\"kTri\":%.1f,\"draws\":%.0f,\"dinar\":%.0f,\"wanted\":%.0f,\"speed\":%.0f,\"fps\":%.1f,\"place\":\"%s\",\"vehicle\":\"%s\"}",
                 px, pz, (float)gTel[195], (float)gTel[194], (float)gTel[105], (float)gTel[104], (float)gTel[4], gRenderFps.load(), kDistricts[district], vehicle);
        std::string body(buf); SendStr(fd, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
    } else SendStr(fd, "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
    close(fd);
}

bool EncodeJpeg(const uint8_t* rgba, int w, int h, std::vector<uint8_t>& out) {
    static bool checked = false, available = false;
    static std::mutex procMtx;
    if (!checked) {
        available = system("command -v ffmpeg >/dev/null 2>&1") == 0;
        const char* env = getenv("ALGIERS_FFMPEG");
        if (env && *env) available = true;
        checked = true;
    }
    if (!available) return false;
    const char* ff = getenv("ALGIERS_FFMPEG");
    std::string exe = (ff && *ff) ? ff : "ffmpeg";
    std::lock_guard<std::mutex> lk(procMtx);
    char tmpl[] = "/tmp/algiers_frame_XXXXXX";
    int tfd = mkstemp(tmpl);
    if (tfd < 0) return false;
    std::vector<uint8_t> rgb((size_t)w * h * 3);
    for (size_t i = 0, j = 0; i < (size_t)w * h; i++) { rgb[j++] = rgba[i * 4]; rgb[j++] = rgba[i * 4 + 1]; rgb[j++] = rgba[i * 4 + 2]; }
    bool ok = write(tfd, rgb.data(), rgb.size()) == (ssize_t)rgb.size();
    close(tfd);
    std::string outPath = std::string(tmpl) + ".jpg";
    std::string cmd = "'" + exe + "' -hide_banner -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + std::to_string(w) + "x" + std::to_string(h) +
                      " -i '" + tmpl + "' -vf vflip -q:v 6 '" + outPath + "' < /dev/null > /dev/null 2>&1";
    ok = ok && system(cmd.c_str()) == 0;
    if (ok) {
        if (FILE* f = fopen(outPath.c_str(), "rb")) {
            fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
            if (n > 0) { out.resize(n); ok = fread(out.data(), 1, n, f) == (size_t)n; } else ok = false;
            fclose(f);
        } else ok = false;
    }
    unlink(tmpl); unlink(outPath.c_str());
    return ok;
}

void ServerThread(int port) {
    int srv = socket(AF_INET, SOCK_STREAM, 0); int one = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { perror("bind"); gRunning = false; return; }
    listen(srv, 8);
    fprintf(stderr, "[player] http://0.0.0.0:%d\n", port);
    while (gRunning) {
        int fd = accept(srv, nullptr, nullptr);
        if (fd < 0) continue;
        std::thread([fd] {
            std::string line = ReadLine(fd);
            size_t m1 = line.find(' ');
            if (m1 == std::string::npos) { close(fd); return; }
            size_t m2 = line.find(' ', m1 + 1);
            HandleRequest(fd, line.substr(m1 + 1, m2 == std::string::npos ? std::string::npos : m2 - m1 - 1));
        }).detach();
    }
    close(srv);
}
} // namespace

int main(int argc, char** argv) {
    int port = 8080;
    std::string texArg;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--width") && i + 1 < argc) gW = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--height") && i + 1 < argc) gH = atoi(argv[++i]);
        else if (argv[i][0] != '-') texArg = argv[i];
    }
    signal(SIGPIPE, SIG_IGN);

    auto getDisplay = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLint dattr[] = {0x3203, 0x3450, 0x3209, 0x3487, EGL_NONE}; // ANGLE + Vulkan SwiftShader
    EGLDisplay dpy = getDisplay ? getDisplay(0x3202, nullptr, dattr) : eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major = 0, minor = 0;
    if (!eglInitialize(dpy, &major, &minor)) { fprintf(stderr, "EGL init failed\n"); return 1; }
    EGLint cfgAttrs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_DEPTH_SIZE, 24, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig cfg; EGLint n = 0; eglChooseConfig(dpy, cfgAttrs, &cfg, 1, &n);
    EGLint surfAttrs[] = {EGL_WIDTH, gW, EGL_HEIGHT, gH, EGL_NONE};
    EGLSurface surf = eglCreatePbufferSurface(dpy, cfg, surfAttrs);
    EGLint ctxAttrs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctxAttrs);
    if (!eglMakeCurrent(dpy, surf, surf, ctx)) { fprintf(stderr, "eglMakeCurrent failed\n"); return 1; }
    fprintf(stderr, "[player] %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    std::thread server(ServerThread, port);

    NativeEngine game;
    if (!game.InitGL()) { fprintf(stderr, "InitGL: %s\n", game.GetLastInitError().c_str()); return 1; }
    game.Resize(gW, gH);
    game.SetPaused(false);
    game.SetGraphicsSetting(SET_QUALITY, 0);
    game.SetGraphicsSetting(SET_SHADOW_SIZE, 0);        // software rasteriser: skip 2048px shadow atlas
    game.SetGraphicsSetting(SET_TRAFFIC_DENSITY, 12);
    game.SetGraphicsSetting(SET_NPC_DENSITY, 30);
    game.SetGraphicsSetting(SET_CAM_VIEW_MODE, 0);
    game.SetGraphicsSetting(SET_DRAW_DIST, 85.0f);
    game.SetGraphicsSetting(SET_WATER_ULTRA, 0.0f);

    // Optional pre-decoded RGBA texture pack (produced by simulator/prepare_textures.py).
    std::string texPath = texArg;
    if (texPath.empty()) { const char* env = getenv("ALGIERS_TEX_BIN"); if (env) texPath = env; }
    if (texPath.empty()) texPath = "simulator/assets/tex.bin";
    if (FILE* f = fopen(texPath.c_str(), "rb")) {
        int loaded = 0;
        for (int i = 0; i < TEX_COUNT; i++) {
            int32_t sz[2];
            if (fread(sz, 4, 2, f) != 2) break;
            if (sz[0] <= 0 || sz[1] <= 0) continue;
            std::vector<uint8_t> tex((size_t)sz[0] * sz[1] * 4);
            if (fread(tex.data(), 1, tex.size(), f) != tex.size()) break;
            game.UploadTextureRGBA(i, sz[0], sz[1], tex.data());
            loaded++;
        }
        fclose(f);
        fprintf(stderr, "[player] textures: %d slots from %s\n", loaded, texPath.c_str());
    }

    auto prev = std::chrono::steady_clock::now();
    std::vector<uint8_t> pixels((size_t)gW * gH * 4);
    int frames = 0; float fpsAvg = 0;
    while (gRunning) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - prev).count(); prev = now;
        game.SetMoveStick(gMoveX.load(), gMoveY.load());
        float cdx = gCamDx.exchange(0), cdy = gCamDy.exchange(0);
        if (fabsf(cdx) + fabsf(cdy) > 0.01f) game.AddCameraDrag(cdx, cdy);
        int act = gAction.exchange(-1);
        if (act == 900) game.SetHoldFlags(false, false, false, true);
        else if (act == 901) game.SetHoldFlags(false, false, false, false);
        else if (act >= 0) game.TriggerAction(act, gActionParam.load());
        int set = gSetting.exchange(-1);
        if (set >= 0) game.SetGraphicsSetting(set, gSettingValue.load());

        game.RenderFrame(dt);
        glFinish();
        game.CopyHudTelemetry((float*)gTel, 213);
        { std::lock_guard<std::mutex> lk(gVehicleMtx); gVehicleName = game.GetActiveVehicleNameAr(); }
        glReadPixels(0, 0, gW, gH, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        std::vector<uint8_t> out;
        bool jpeg = EncodeJpeg(pixels.data(), gW, gH, out);
        if (!jpeg) out = EncodePng(pixels.data(), gW, gH);
        static bool announced = false;
        if (!announced) { fprintf(stderr, "[player] stream format: %s\n", jpeg ? "JPEG (ffmpeg)" : "PNG (built-in)"); announced = true; }
        { std::lock_guard<std::mutex> lk(gFrameMtx); gLatestPng.swap(out); gFrameJpeg = jpeg; ++gFrameSerial; }
        frames++; fpsAvg = 0.9f * fpsAvg + 0.1f * (1.0f / std::max(dt, 0.001f)); gRenderFps = fpsAvg;
        if (frames % 10 == 0) fprintf(stderr, "[player] frame %d  %.2f fps  draws %.0f  kTri %.1f\n", frames, fpsAvg, (float)gTel[194], (float)gTel[195]);
    }
    fprintf(stderr, "[player] shutting down\n");
    game.ShutdownGL();
    if (server.joinable()) server.detach();
    _exit(0);
}
