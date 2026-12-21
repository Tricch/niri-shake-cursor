#define _GNU_SOURCE
// Shows a transparent fullscreen overlay whose only job is to give the pointer a big cursor.
// Runs until killed (SIGTERM); the compositor restores the normal cursor when the surface goes away.
#include <wayland-client.h>
#include <wayland-cursor.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include "wlr-layer-shell-client.h"
#include "wp-viewporter-client.h"

static struct wl_compositor *comp; static struct wl_shm *shm; static struct wl_seat *seat;
static struct zwlr_layer_shell_v1 *shell; static struct wl_surface *surf, *csurf;
static struct wl_cursor_image *img, *img_big, *shown; static struct wl_pointer *ptr;
static struct wp_viewporter *vpr; static struct wp_viewport *vp;
static uint32_t pserial; static volatile sig_atomic_t quit;
#define MIN_PX 24.0
#define MAX_PX 320.0
#define CHASE_MS 70.0  /* smoothing time constant */
#define SHRINK_MS 280.0
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void apply(double px) {
    if (!pserial) return;
    // sharp 256px art once it's big, the regular 64px art while small (downscaling 256 -> 24 would alias)
    struct wl_cursor_image *use = (img_big && px > 96) ? img_big : img;
    if (use != shown) { wl_surface_attach(csurf, wl_cursor_image_get_buffer(use), 0, 0); shown = use; }
    double f = px / use->width;
    int w = (int)(px + .5), h = (int)(use->height * f + .5);
    if (w < 1) w = 1; if (h < 1) h = 1;
    wp_viewport_set_destination(vp, w, h);
    wl_surface_commit(csurf);
    wl_pointer_set_cursor(ptr, pserial, csurf, (int)(use->hotspot_x * f), (int)(use->hotspot_y * f));
}

static void reg(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v) {
    if (!strcmp(i, "wl_compositor")) comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
    else if (!strcmp(i, "wl_shm")) shm = wl_registry_bind(r, n, &wl_shm_interface, 1);
    else if (!strcmp(i, "wl_seat")) seat = wl_registry_bind(r, n, &wl_seat_interface, 1);
    else if (!strcmp(i, "wp_viewporter")) vpr = wl_registry_bind(r, n, &wp_viewporter_interface, 1);
    else if (!strcmp(i, "zwlr_layer_shell_v1")) shell = wl_registry_bind(r, n, &zwlr_layer_shell_v1_interface, 1);
}
static void regrm(void *d, struct wl_registry *r, uint32_t n) {}
static const struct wl_registry_listener rl = { reg, regrm };

static void enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x, wl_fixed_t y) {
    pserial = serial;
    apply(MIN_PX);
}
static void nop() {}
static const struct wl_pointer_listener pl = { enter, nop, nop, nop, nop, nop, nop, nop, nop };

static void conf(void *d, struct zwlr_layer_surface_v1 *ls, uint32_t serial, uint32_t w, uint32_t h) {
    zwlr_layer_surface_v1_ack_configure(ls, serial);
    size_t sz = (size_t)w * h * 4;
    int fd = memfd_create("ov", 0); ftruncate(fd, sz);  // zero-filled = fully transparent
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, sz);
    struct wl_buffer *b = wl_shm_pool_create_buffer(pool, 0, w, h, w * 4, WL_SHM_FORMAT_ARGB8888);
    wl_surface_attach(surf, b, 0, 0); wl_surface_commit(surf);
}
static void closed(void *d, struct zwlr_layer_surface_v1 *ls) { exit(0); }
static const struct zwlr_layer_surface_v1_listener ll = { conf, closed };

static void on_term(int s) { quit = 1; }

int main(int argc, char **argv) {
    int size = argc > 2 ? atoi(argv[2]) : 96;
    struct wl_display *dpy = wl_display_connect(NULL);
    if (!dpy) { fprintf(stderr, "no wayland display\n"); return 1; }
    struct wl_registry *r = wl_display_get_registry(dpy);
    wl_registry_add_listener(r, &rl, NULL); wl_display_roundtrip(dpy);
    if (!comp || !shm || !seat || !shell || !vpr) { fprintf(stderr, "missing globals\n"); return 1; }
    struct wl_cursor_theme *th = wl_cursor_theme_load(argc > 1 ? argv[1] : NULL, size, shm);
    struct wl_cursor *c = th ? wl_cursor_theme_get_cursor(th, "default") : NULL;
    if (!c) c = wl_cursor_theme_get_cursor(th, "left_ptr");
    if (!c) { fprintf(stderr, "cursor not found\n"); return 1; }
    img = c->images[0];
    if (argc > 3) {  // optional second theme with large art
        struct wl_cursor_theme *tb = wl_cursor_theme_load(argv[3], 256, shm);
        struct wl_cursor *cb = tb ? wl_cursor_theme_get_cursor(tb, "default") : NULL;
        if (cb) img_big = cb->images[0];
    }
    csurf = wl_compositor_create_surface(comp);
    vp = wp_viewporter_get_viewport(vpr, csurf);
    ptr = wl_seat_get_pointer(seat); wl_pointer_add_listener(ptr, &pl, NULL);
    surf = wl_compositor_create_surface(comp);
    struct zwlr_layer_surface_v1 *ls = zwlr_layer_shell_v1_get_layer_surface(shell, surf, NULL, 3 /*overlay*/, "shake-cursor");
    zwlr_layer_surface_v1_add_listener(ls, &ll, NULL);
    zwlr_layer_surface_v1_set_anchor(ls, 15);
    zwlr_layer_surface_v1_set_exclusive_zone(ls, -1);
    zwlr_layer_surface_v1_set_keyboard_interactivity(ls, 0);
    wl_surface_commit(surf);
    signal(SIGTERM, on_term); signal(SIGINT, on_term);
    // stdin carries target sizes in px, one per line; the cursor chases the latest one.
    double cur = MIN_PX, tgt = MIN_PX, last = now_ms(), ts = 0, fs = 0; int shrinking = 0;
    struct pollfd pfd[2] = { { wl_display_get_fd(dpy), POLLIN, 0 }, { 0, POLLIN, 0 } };
    char buf[256];
    for (;;) {
        while (wl_display_prepare_read(dpy) != 0) wl_display_dispatch_pending(dpy);
        wl_display_flush(dpy);
        int moving = shrinking || fabs(tgt - cur) > 0.3;
        int n = poll(pfd, pfd[1].fd >= 0 ? 2 : 1, moving ? 8 : 100);
        if (n > 0 && (pfd[0].revents & POLLIN)) wl_display_read_events(dpy); else wl_display_cancel_read(dpy);
        wl_display_dispatch_pending(dpy);
        if (n > 0 && pfd[1].fd >= 0 && (pfd[1].revents & (POLLIN | POLLHUP))) {
            ssize_t k = read(0, buf, sizeof buf - 1);
            if (k <= 0) pfd[1].fd = -1;  // parent gone or closed: keep last target
            else { buf[k] = 0; char *l = strrchr(buf, '\n'); if (l) { *l = 0; l = strrchr(buf, '\n'); } 
                   double v = atof(l ? l + 1 : buf); if (v >= MIN_PX && v <= MAX_PX) tgt = v; }
        }
        double now = now_ms(), dt = now - last; last = now;
        if (quit && !shrinking) { shrinking = 1; ts = now; fs = cur; }
        if (shrinking) {
            double g = (now - ts) / SHRINK_MS;
            if (g >= 1) return 0;
            apply(MIN_PX + (fs - MIN_PX) * (1 - g * g));  // ease-in
        } else {
            cur += (tgt - cur) * (1 - exp(-dt / CHASE_MS));
            apply(cur);
        }
    }
}
