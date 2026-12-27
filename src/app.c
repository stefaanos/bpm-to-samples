/* BPM to Samples: MPC Launcher app. Overlay protocol and font from open-mpc/plugin-manager (MIT, LICENSE.openmpc). */
#define _GNU_SOURCE
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <utime.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "splash_font.h"
#include "core.h"
#define W 1280
#define H 800
#define BG 0x121417
#define CARD 0x1c1f24
#define SURF 0x262a31
#define ACC 0xff6b2b
#define TXT 0xf2f4f8
#define MUTED 0x9aa1ac
#define GREEN 0x2ecc71
#define YELLOW 0xf1c40f

static uint32_t *fb;
static const int RATES[] = {44100, 48000, 96000}, NOTEQ[] = {16, 8, 4, 2, 1},
                 BPMS[] = {90, 100, 120, 140, 150}, MULTS[] = {1, 2, 4, 8, 16, 32};
static int rate = 0, note = 0, bpm10 = 1200, mult = 1, quit;
static long long start;
static int pad;              /* keypad: 0 closed, 1 BPM, 2 multiplier, 3 start */
static char typed[12];

/* ---- drawing, in landscape coordinates ---- */
static void put(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < W && y < H) fb[y * W + x] = c; }
static void rect(int x, int y, int w, int h, uint32_t c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) put(i, j, c);
}
static uint32_t mix(uint32_t a, uint32_t b, int t) {
    uint32_t o = 0;
    for (int s = 0; s <= 16; s += 8) o |= ((((a >> s) & 255) * (255 - t) + ((b >> s) & 255) * t) / 255) << s;
    return o;
}
static void text(const sfont_t *f, int cx, int cy, const char *s, uint32_t col, uint32_t under, int k) {
    int w = 0;
    for (const char *p = s; *p; p++) w += f->g[(*p < 32 || *p > 126 ? '?' : *p) - 32].adv * k;
    int x = cx - w / 2, y = cy - f->h * k / 2;
    for (; *s; s++) {
        const sglyph_t *g = &f->g[(*s < 32 || *s > 126 ? '?' : *s) - 32];
        for (int j = 0; j < f->h; j++) for (int i = 0; i < g->w; i++) {
            int a = f->px[g->off + j * g->w + i];
            if (a) rect(x + (i - SFONT_PAD) * k, y + j * k, k, k, mix(under, col, a));
        }
        x += g->adv * k;
    }
}

/* ---- buttons: drawn and hit-tested from one table ---- */
typedef struct { int x, y, w, h, id, v; } btn_t;
static btn_t B[64]; static int nb;
enum { RATE, BPMD, BPMSET, NOTE, MULTD, MULTSET, PAD, KEY, EXIT };
static void button(int x, int y, int w, int h, int id, int v, const char *label, int on) {
    uint32_t c = on ? ACC : SURF;
    rect(x, y, w, h, c);
    text(&sfont_m, x + w / 2, y + h / 2, label, TXT, c, 1);
    B[nb++] = (btn_t){x, y, w, h, id, v};
}
static void draw(void) {
    static const char *rn[] = {"44.1k", "48k", "96k"}, *nn[] = {"1 Bar", "1/2", "1/4", "1/8", "1/16"};
    char s[64]; result_t r = calc(bpm10, RATES[rate], NOTEQ[note], mult);
    nb = 0; rect(0, 0, W, H, BG);
    if (pad) {
        text(&sfont_l, W / 2, 70, pad == 1 ? "Tempo (BPM)" : pad == 2 ? "Multiplier" : "Start Point", MUTED, BG, 1);
        text(&sfont_l, W / 2, 160, typed[0] ? typed : "_", ACC, BG, 2);
        static const char *keys[] = {"1","2","3","4","5","6","7","8","9",".","0","DEL","CANCEL","OK"};
        for (int i = 0; i < 12; i++) button(415 + i % 3 * 155, 240 + i / 3 * 100, 140, 88, KEY, i, keys[i], 0);
        button(415, 650, 217, 88, KEY, 12, keys[12], 0);
        button(647, 650, 218, 88, KEY, 13, keys[13], 1);
        return;
    }
    text(&sfont_l, 260, 45, "BPM to Samples", TXT, BG, 1);
    for (int i = 0; i < 3; i++) button(690 + i * 130, 14, 122, 64, RATE, i, rn[i], rate == i);
    button(1140, 14, 120, 64, EXIT, 0, "EXIT", 0);
    text(&sfont_s, 80, 140, "TEMPO", MUTED, BG, 1);
    button(160, 100, 90, 80, BPMD, -10, "-", 0);
    snprintf(s, sizeof s, "%d.%d", bpm10 / 10, bpm10 % 10); button(260, 100, 200, 80, PAD, 1, s, 0);
    button(470, 100, 90, 80, BPMD, 10, "+", 0);
    for (int i = 0; i < 5; i++) { snprintf(s, sizeof s, "%d", BPMS[i]); button(590 + i * 134, 100, 124, 80, BPMSET, BPMS[i], s, bpm10 == BPMS[i] * 10); }
    text(&sfont_s, 80, 235, "NOTE", MUTED, BG, 1);
    for (int i = 0; i < 5; i++) button(160 + i * 220, 200, 210, 72, NOTE, i, nn[i], note == i);
    text(&sfont_s, 80, 330, "MULT", MUTED, BG, 1);
    button(160, 292, 90, 76, MULTD, -1, "-", 0);
    snprintf(s, sizeof s, "x%d", mult); button(260, 292, 200, 76, PAD, 2, s, 0);
    button(470, 292, 90, 76, MULTD, 1, "+", 0);
    for (int i = 0; i < 6; i++) { snprintf(s, sizeof s, "x%d", MULTS[i]); button(590 + i * 112, 292, 102, 76, MULTSET, MULTS[i], s, mult == MULTS[i]); }
    rect(20, 388, 1240, 220, CARD);
    snprintf(s, sizeof s, "SAMPLE LENGTH (%d Hz)", RATES[rate]); text(&sfont_s, W / 2, 415, s, MUTED, CARD, 1);
    snprintf(s, sizeof s, "%lld", r.samples); text(&sfont_l, W / 2, 495, s, ACC, CARD, 3);
    if (r.exact) snprintf(s, sizeof s, "Exact integer - zero drift");
    else snprintf(s, sizeof s, "Rounded (exact: %.2f)", r.value);
    text(&sfont_m, W / 2, 577, s, r.exact ? GREEN : YELLOW, CARD, 1);
    text(&sfont_s, 160, 656, "START POINT", MUTED, BG, 1);
    snprintf(s, sizeof s, "%lld", start); button(300, 618, 300, 76, PAD, 3, s, 0);
    text(&sfont_s, 730, 656, "END POINT", MUTED, BG, 1);
    snprintf(s, sizeof s, "%lld", start + r.samples); text(&sfont_l, 1010, 656, s, GREEN, BG, 1);
    text(&sfont_m, W / 2, 718, "don't forget to add 1 when you extract or render the sample", MUTED, BG, 1);
}

/* ---- actions ---- */
static int clampi(long long v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : (int)v; }
static void key(int i) {
    size_t n = strlen(typed);
    if (i == 12) pad = 0;
    else if (i == 13) {
        if (typed[0]) {
            if (pad == 1) bpm10 = clampi((long long)(atof(typed) * 10 + 0.5), 200, 4000);
            if (pad == 2) mult = clampi(atoll(typed), 1, 512);
            if (pad == 3) start = atoll(typed);
        }
        pad = 0;
    } else if (i == 11) { if (n) typed[n - 1] = 0; }
    else if (n < 9 && (i != 9 || (pad == 1 && !strchr(typed, '.')))) { typed[n] = "123456789.0"[i]; typed[n + 1] = 0; }
}
static void tap(int x, int y) {
    for (int i = 0; i < nb; i++) {
        btn_t b = B[i];
        if (x < b.x || y < b.y || x >= b.x + b.w || y >= b.y + b.h) continue;
        if (b.id == RATE) rate = b.v;
        if (b.id == BPMD) bpm10 = clampi(bpm10 + b.v, 200, 4000);
        if (b.id == BPMSET) bpm10 = b.v * 10;
        if (b.id == NOTE) note = b.v;
        if (b.id == MULTD) mult = clampi(mult + b.v, 1, 512);
        if (b.id == MULTSET) mult = b.v;
        if (b.id == PAD) { pad = b.v; typed[0] = 0; }
        if (b.id == KEY) key(b.v);
        if (b.id == EXIT) quit = 1;
        return;
    }
}
/* ---- overlay: we are only a client of Plugin Manager 3.0's display add-in inside MPC. MPC is never stopped.
 * DIR/open = "show" heartbeat, DIR/frame.png = our picture, DIR/input.sock = touches and data wheel from the add-in. ---- */
static const char *dir = "/run/openmpc-page";
/* stderr goes to log.txt (run.sh); every step says its source line */
#define LOG(...) do { struct timespec t_; clock_gettime(CLOCK_MONOTONIC, &t_); fprintf(stderr, "[%ld.%03ld app.c:%d] ", (long)t_.tv_sec, t_.tv_nsec / 1000000, __LINE__); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); fflush(stderr); } while (0)
static volatile sig_atomic_t stop;
static volatile sig_atomic_t signo;
static void on_signal(int s) { signo = s; stop = 1; }
static const char *in_dir(const char *name) { static char p[4][160]; static int i; i = (i + 1) & 3; snprintf(p[i], sizeof p[i], "%s/%s", dir, name); return p[i]; }
static void be32(unsigned char *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
/* Uncompressed PNG, the exact shape the add-in reads (it ignores checksums). Written aside, then renamed. */
static void present(void) {
    size_t row = 1 + W * 3, raw = row * H, blocks = (raw + 65534) / 65535, z = 2 + raw + blocks * 5 + 4, len = 41 + z + 4 + 12;
    unsigned char *b = calloc(1, len), *px = malloc(raw), *o;
    if (!b || !px) { free(b); free(px); return; }
    for (int y = 0; y < H; y++) { unsigned char *d = px + y * row; *d++ = 0;
        for (int x = 0; x < W; x++) { uint32_t c = fb[y * W + x]; *d++ = c >> 16; *d++ = c >> 8; *d++ = c; } }
    memcpy(b, "\x89PNG\r\n\x1a\n", 8); be32(b + 8, 13); memcpy(b + 12, "IHDR", 4); be32(b + 16, W); be32(b + 20, H); b[24] = 8; b[25] = 2;
    be32(b + 33, z); memcpy(b + 37, "IDAT", 4); b[41] = 0x78; b[42] = 1; o = b + 43;
    for (size_t at = 0; at < raw;) { size_t k = raw - at > 65535 ? 65535 : raw - at;
        *o++ = at + k == raw; *o++ = k; *o++ = k >> 8; *o++ = ~k; *o++ = ~k >> 8; memcpy(o, px + at, k); o += k; at += k; }
    memcpy(b + len - 8, "IEND", 4);
    FILE *f = fopen(in_dir("frame.tmp"), "wb");
    if (f) { int ok = fwrite(b, 1, len, f) == len; ok &= !fclose(f); if (!ok || rename(in_dir("frame.tmp"), in_dir("frame.png"))) LOG("frame.png NOT written: %s", strerror(errno)); }
    else LOG("cannot create frame.tmp: %s", strerror(errno));
    free(b); free(px);
}
static int addin_loaded(void) {   /* DIR/swap holds the pid of the MPC that has the add-in */
    if (getenv("BPM_NOCHECK")) return 1;
    int pid = 0; char path[64], exe[256] = "";
    FILE *f = fopen(in_dir("swap"), "r"); if (!f) { LOG("no %s/swap: %s", dir, strerror(errno)); return 0; }
    if (fscanf(f, "%d", &pid) != 1) pid = 0;
    fclose(f);
    /* the program file, not the process name: MPC names its main thread "MPC 3 Main" */
    snprintf(path, sizeof path, "/proc/%d/exe", pid);
    if (readlink(path, exe, sizeof exe - 1) < 0) { LOG("cannot read %s: %s", path, strerror(errno)); return 0; }
    LOG("add-in pid %d, program '%s'", pid, exe);
    const char *base = strrchr(exe, '/'); base = base ? base + 1 : exe;
    return !strcmp(base, "MPC") || !strcmp(base, "MPC (deleted)");
}
/* The Manager's own daemon owns input.sock: move it aside while we are open and put it back after. */
static void restore(void) {
    unlink(in_dir("open")); unlink(in_dir("frame.png")); unlink(in_dir("frame.tmp"));
    if (!access(in_dir("input.sock.pm"), F_OK)) rename(in_dir("input.sock.pm"), in_dir("input.sock"));
}
/* The session is kept in /run (memory): it survives closing the app, not switching the MPC off. */
static const char *state_file(void) { return getenv("BPM_DIR") ? in_dir("bpm.state") : "/run/bpm-samples.state"; }
static void save(void) {
    FILE *f = fopen(state_file(), "w");
    if (!f) { LOG("cannot save settings: %s", strerror(errno)); return; }
    fprintf(f, "%d %d %d %d %lld\n", rate, note, bpm10, mult, start);
    fclose(f);
}
static void load(void) {
    int r, n, b, m; long long st;
    FILE *f = fopen(state_file(), "r"); if (!f) return;
    if (fscanf(f, "%d %d %d %d %lld", &r, &n, &b, &m, &st) == 5 && r >= 0 && r < 3 && n >= 0 && n < 5 &&
        b >= 200 && b <= 4000 && m >= 1 && m <= 512 && st >= 0 && st <= 999999999) {
        rate = r; note = n; bpm10 = b; mult = m; start = st;
        LOG("previous settings restored");
    }
    fclose(f);
}
static void wheel(int d);
static int run(void) {
    if (getenv("BPM_DIR")) dir = getenv("BPM_DIR");
    LOG("start v1.0.4, page dir %s", dir);
    if (!addin_loaded()) { LOG("STOP: add-in not detected"); fputs("Plugin Manager display add-in not loaded in MPC; nothing changed\n", stderr); return 1; }
    int lock = open(in_dir("bpm.lock"), O_CREAT | O_RDWR, 0644);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) { LOG("STOP: lock failed or already open: %s", strerror(errno)); return 0; }   /* already open */
    restore();                                                /* leftovers of a killed run */
    signal(SIGTERM, on_signal); signal(SIGINT, on_signal);
    if (rename(in_dir("input.sock"), in_dir("input.sock.pm"))) LOG("no Manager socket moved: %s", strerror(errno)); else LOG("Manager socket moved aside");
    struct sockaddr_un a = {.sun_family = AF_UNIX};
    snprintf(a.sun_path, sizeof a.sun_path, "%s", in_dir("input.sock"));
    int s = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a)) { LOG("STOP: socket/bind: %s", strerror(errno)); restore(); return 1; }
    LOG("socket bound, drawing");
    load(); draw(); present();
    int g = open(in_dir("open"), O_CREAT | O_WRONLY, 0644);
    if (g < 0) LOG("cannot create gate: %s", strerror(errno)); else { close(g); LOG("gate created, page should be visible"); }
    int msgs = 0;
    time_t used = time(NULL);
    while (!quit && !stop && time(NULL) - used < 600) {
        struct pollfd p = {s, POLLIN, 0};
        int got = poll(&p, 1, 200);
        if (utime(in_dir("open"), NULL)) { LOG("STOP: gate gone (%s): add-in EXIT or MENU/MAIN", strerror(errno)); break; }   /* the add-in removed it: its EXIT, or MENU/MAIN pressed */
        if (got <= 0) continue;
        char m[64]; int n = recv(s, m, sizeof m - 1, 0), x, y;
        if (n <= 0) continue;
        m[n] = 0;
        if (msgs++ < 40) LOG("from add-in: '%s'", m);
        if (!strcmp(m, "leave")) { LOG("STOP: add-in sent leave"); break; }
        if (sscanf(m, "down %d %d", &x, &y) == 2) tap(x, y);
        else if (sscanf(m, "wheel %d", &x) == 1 && !pad) wheel(x);
        else continue;
        used = time(NULL); save(); draw(); present();
    }
    LOG("end: quit=%d signal=%d idle=%lds", quit, (int)signo, (long)(time(NULL) - used));
    close(s); unlink(a.sun_path); restore();
    return 0;
}
/* The data wheel changes the tempo by 0.1 BPM a step. */
static void wheel(int d) { bpm10 = clampi(bpm10 + d, 200, 4000); }
/* --test [tap:x,y | cc:n,v]... [shot:file.ppm] : no hardware, prints the state after every step. */
static int test(int argc, char **argv) {
    draw();
    for (int i = 2; i < argc; i++) {
        int a, b;
        if (sscanf(argv[i], "tap:%d,%d", &a, &b) == 2) tap(a, b);
        else if (sscanf(argv[i], "wheel:%d", &a) == 1) bpm10 = clampi(bpm10 + a, 200, 4000);
        draw();
        if (!strncmp(argv[i], "shot:", 5)) {
            FILE *f = fopen(argv[i] + 5, "wb"); if (!f) return 1;
            fprintf(f, "P6\n%d %d\n255\n", W, H);
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
                uint32_t c = fb[y * W + x]; unsigned char px[3] = {c >> 16, c >> 8, c}; fwrite(px, 1, 3, f);
            }
            fclose(f);
        }
    }
    result_t r = calc(bpm10, RATES[rate], NOTEQ[note], mult);
    printf("bpm10=%d rate=%d mult=%d len=%lld exact=%d start=%lld end=%lld quit=%d\n",
           bpm10, RATES[rate], mult, r.samples, r.exact, start, start + r.samples, quit);
    return 0;
}
int main(int argc, char **argv) {
    fb = calloc(W * H, 4);
    if (!fb) return 1;
    if (argc > 1 && !strcmp(argv[1], "--test")) return test(argc, argv);
    return run();
}
