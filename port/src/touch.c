/* Android: controls on the screen for a race. On the left a stick that steers by degrees; it
   comes to where the thumb lands. A finger on a button holds the key bound to its action;
   sliding from one to another changes the key. Places are fractions of the screen's height from
   its left or right edge, clear of the race's HUD. The pictures are drawn here, in the manner of
   the game's menus and dials (none of them the game's own). */
#include "touch.h"
#include "config.h"
#include "dialog.h"
#include "input.h"
#include "race.h"

enum { B_GAS, B_BRAKE, B_TURBO, B_PAUSE, BUTTONS };
#define STICK BUTTONS           /* a finger's "button" when it holds the stick */

static const struct {
    float x, y, r;              /* x < 0: from the right edge; 0 the middle */
    int action;                 /* g_binding's; -1 Escape */
} g_button[BUTTONS] = {
    { -0.17f, 0.54f, 0.14f,  0 },
    { -0.48f, 0.65f, 0.115f, 1 },
    { -0.77f, 0.82f, 0.095f, 6 },
    {  0.00f, 0.09f, 0.065f, -1 },
};

#define STICK_X 0.30f           /* where it rests */
#define STICK_Y 0.72f
#define STICK_R 0.21f
#define STICK_DEAD 0.08f

#define FINGERS 10
static struct {
    SDL_FingerID id;
    int used, button;
} g_finger[FINGERS];
static int g_held[BUTTONS];     /* the key each holds, 0 none */
static int g_w, g_h;
static float g_sx, g_sy;        /* the stick's middle, while held */
static float g_tilt;            /* -1 left .. 1 right */
static SDL_Texture *g_pic[BUTTONS][2], *g_base, *g_knob;
static int g_pic_h;             /* the screen's height they were made for */

int touch_active(void)
{
    return g_racing && !g_playback && !dialog_open();
}

static void key(int vk, int down)
{
    input_key(vk, down);
    race_key(vk, down);
}

static void centre(int b, float *x, float *y)
{
    *x = g_button[b].x * g_h;
    if (g_button[b].x < 0)
        *x += g_w;
    else if (g_button[b].x == 0)
        *x = g_w * 0.5f;
    *y = g_button[b].y * g_h;
}

/* the nearest button within half as much again as its radius */
static int button_at(float px, float py)
{
    int b, best = -1;
    float bd = 1.5f * 1.5f;
    for (b = 0; b < BUTTONS; b++) {
        float x, y, r = g_button[b].r * g_h, d;
        centre(b, &x, &y);
        d = ((px - x) * (px - x) + (py - y) * (py - y)) / (r * r);
        if (d < bd)
            bd = d, best = b;
    }
    return best;
}

/* the keys follow the fingers */
static void update(void)
{
    int b, i;
    for (b = 0; b < B_PAUSE; b++) {
        int on = 0;
        for (i = 0; i < FINGERS; i++)
            on |= g_finger[i].used && g_finger[i].button == b;
        if (on && !g_held[b] && g_binding[g_button[b].action][0] > 0)
            key(g_held[b] = g_binding[g_button[b].action][0], 1);
        else if (!on && g_held[b]) {
            key(g_held[b], 0);
            g_held[b] = 0;
        }
    }
}

void touch_release(void)
{
    SDL_memset(g_finger, 0, sizeof g_finger);
    g_tilt = 0;
    update();
}

int touch_steer(void)
{
    float a = SDL_fabsf(g_tilt);
    if (a < STICK_DEAD)
        return 0x8000;
    a = (a - STICK_DEAD) / (1 - STICK_DEAD);
    a *= 0.45f + 0.55f * a;             /* fine near the middle */
    return 0x8000 + (int)((g_tilt < 0 ? -a : a) * 0x7fff);
}

static int stick_held(void)
{
    int i;
    for (i = 0; i < FINGERS; i++)
        if (g_finger[i].used && g_finger[i].button == STICK)
            return 1;
    return 0;
}

static void tilt(float px)
{
    float t = (px - g_sx) / (STICK_R * g_h);
    g_tilt = t < -1 ? -1 : t > 1 ? 1 : t;
}

void touch_frame(void)
{
    if (!touch_active())
        touch_release();
}

void touch_event(SDL_Renderer *ren, const SDL_Event *e)
{
    int i, slot = -1, lw, lh, wx, wy, b;
    if (e->type == SDL_RENDER_DEVICE_RESET)
        g_pic_h = 0;                    /* the pictures anew */
    if (e->type != SDL_FINGERDOWN && e->type != SDL_FINGERMOTION && e->type != SDL_FINGERUP)
        return;
    for (i = 0; i < FINGERS; i++)
        if (g_finger[i].used && g_finger[i].id == e->tfinger.fingerId)
            slot = i;
    if (e->type == SDL_FINGERUP) {
        if (slot >= 0) {
            if (g_finger[slot].button == STICK)
                g_tilt = 0;
            g_finger[slot].used = 0;
        }
        update();
        return;
    }
    if (!touch_active() || !ren)
        return;
    for (i = 0; slot < 0 && i < FINGERS; i++)
        if (!g_finger[i].used)
            slot = i;
    if (slot < 0)
        return;
    /* SDL gives a finger relative to the logical picture: back to the window */
    SDL_RenderGetLogicalSize(ren, &lw, &lh);
    SDL_RenderLogicalToWindow(ren, e->tfinger.x * lw, e->tfinger.y * lh, &wx, &wy);
    SDL_GetRendererOutputSize(ren, &g_w, &g_h);
    if (slot >= 0 && g_finger[slot].used && g_finger[slot].button == STICK) {
        tilt((float)wx);                /* the stick's finger stays with it */
        return;
    }
    b = button_at((float)wx, (float)wy);
    /* the left of the screen below the HUD: the stick, wherever the thumb lands */
    if (b < 0 && e->type == SDL_FINGERDOWN && !stick_held() && wx < g_w * 0.4f
        && wy > g_h * 0.3f) {
        g_sx = (float)wx, g_sy = (float)wy;
        if (g_sx < STICK_R * g_h)
            g_sx = STICK_R * g_h;
        if (g_sy > g_h - STICK_R * g_h)
            g_sy = g_h - STICK_R * g_h;
        g_finger[slot].used = 1;
        g_finger[slot].id = e->tfinger.fingerId;
        g_finger[slot].button = STICK;
        tilt((float)wx);
        return;
    }
    if (b == B_PAUSE) {
        if (e->type == SDL_FINGERDOWN) {
            touch_release();    /* first: the dialog takes the keys, releases too */
            key(0x1b, 1);
            key(0x1b, 0);
        }
        return;
    }
    g_finger[slot].used = 1;
    g_finger[slot].id = e->tfinger.fingerId;
    g_finger[slot].button = b;
    update();
}

/* ------------------------------------------------------------------ the pictures */

typedef struct { float r, g, b, a; } Col;

static Col col(int r, int g, int b, float a)
{
    Col c = { (float)r, (float)g, (float)b, a };
    return c;
}

static Col mix(Col a, Col b, float t)
{
    Col c;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    c.r = a.r + (b.r - a.r) * t, c.g = a.g + (b.g - a.g) * t;
    c.b = a.b + (b.b - a.b) * t, c.a = a.a + (b.a - a.a) * t;
    return c;
}

/* src over dst, src covering the part k of the pixel */
static void over(Col *dst, Col src, float k)
{
    float a = src.a * (k < 0 ? 0 : k > 1 ? 1 : k), out = a + dst->a * (1 - a);
    if (out <= 0)
        return;
    dst->r = (src.r * a + dst->r * dst->a * (1 - a)) / out;
    dst->g = (src.g * a + dst->g * dst->a * (1 - a)) / out;
    dst->b = (src.b * a + dst->b * dst->a * (1 - a)) / out;
    dst->a = out;
}

/* the words, in strokes on a grid 4 wide and 6 high: x y x y a stroke, a digit each */
static const char *strokes(char c)
{
    switch (c) {
    case 'A': return "0601" "0110" "1030" "3041" "4146" "0343";
    case 'B': return "0006" "0030" "3041" "4142" "4233" "0333" "3344" "4445" "4536" "3606";
    case 'E': return "0006" "0040" "0333" "0646";
    case 'G': return "4130" "3010" "1001" "0105" "0516" "1636" "3645" "4543" "4323";
    case 'K': return "0006" "4003" "1246";
    case 'O': return "1030" "3041" "4145" "4536" "3616" "1605" "0501" "0110";
    case 'R': return "0006" "0030" "3041" "4142" "4233" "3303" "2346";
    case 'S': return "4130" "3010" "1001" "0102" "0213" "1333" "3344" "4445" "4536" "3616" "1605";
    case 'T': return "0040" "2026";
    case 'U': return "0005" "0516" "1636" "3645" "4540";
    }
    return "";
}

/* the distance of (px, py) from the word, h high, its middle at (0, 0), leaning as the
   game's titles do */
static float word_distance(const char *w, float h, float px, float py)
{
    float u = h / 6, adv = 5.6f * u, x0 = -((float)SDL_strlen(w) * adv - 1.6f * u) / 2, best = 1e9f;
    px += py * 0.25f;
    for (; *w; w++, x0 += adv) {
        const char *s = strokes(*w);
        for (; *s; s += 4) {
            float ax = x0 + (s[0] - '0') * u, ay = (s[1] - '0') * u - h / 2;
            float bx = x0 + (s[2] - '0') * u, by = (s[3] - '0') * u - h / 2;
            float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy;
            float t = l > 0 ? ((px - ax) * dx + (py - ay) * dy) / l : 0, ex, ey, d;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            ex = px - ax - t * dx, ey = py - ay - t * dy;
            d = SDL_sqrtf(ex * ex + ey * ey);
            if (d < best)
                best = d;
        }
    }
    return best;
}

static void put_word(Col *c, const char *w, float h, float x, float y)
{
    float d = word_distance(w, h, x, y), thick = h * 0.13f;
    over(c, col(20, 10, 10, 0.9f), thick + h * 0.14f - d + 0.5f);
    over(c, col(255, 255, 255, 1), thick - d + 0.5f);
}

/* a chrome ring from radius in to radius 1 (of r pixels) */
static void chrome(Col *c, float d, float r, float in, float y)
{
    float t = (d / r - in) / (1 - in);
    Col m = mix(col(250, 250, 255, 1), col(70, 74, 90, 1), (y / r + 1) / 2);
    if (t > 0.45f && t < 0.65f)
        m = mix(m, col(255, 255, 255, 1), 0.5f);
    over(c, col(10, 10, 14, 1), SDL_min(r - d, d - (in * r - 2)) + 0.5f);
    over(c, m, SDL_min(r - 2 - d, d - in * r - 1) + 0.5f);
}

enum { P_STICK = BUTTONS, P_KNOB };

static Col pixel(int what, int down, float x, float y, float r)
{
    float d = SDL_sqrtf(x * x + y * y), v = (y / r + 1) / 2;
    Col c = col(0, 0, 0, 0);
    if (what == P_STICK) {              /* a dial's face: ticks, red at the full lock */
        float deg = SDL_atan2f(x, -y) * 57.29578f, side = SDL_fabsf(deg);
        over(&c, col(8, 10, 24, 0.55f), r * 0.9f - d + 0.5f);
        if (side > 18 && side < 125) {
            float tick = SDL_fabsf(SDL_fmodf(side, 15.0f) - 7.5f) * d / 57.29578f;
            Col k = side > 80 ? col(235, 40, 25, 1) : col(240, 240, 245, 1);
            over(&c, k, SDL_min(r * 0.016f - tick, SDL_min(r * 0.86f - d, d - r * 0.70f)) + 0.5f);
            if (side > 80)
                over(&c, col(235, 40, 25, 0.8f), SDL_min(r * 0.89f - d, d - r * 0.84f) + 0.5f);
        }
        chrome(&c, d, r, 0.89f, y);
        return c;
    }
    if (what == P_KNOB) {
        float hx = x + r * 0.3f, hy = y + r * 0.35f;
        Col body = mix(col(255, 226, 40, 1), col(225, 45, 20, 1), v * 1.2f - 0.1f);
        float side = SDL_fabsf(x) - r * 0.40f;
        over(&c, body, r * 0.82f - d + 0.5f);
        over(&c, col(255, 255, 255, 0.7f), (r * 0.38f - SDL_sqrtf(hx * hx + hy * hy)) / (r * 0.3f));
        /* the two arrow heads */
        over(&c, col(255, 255, 255, 0.95f),
             SDL_min(SDL_min(side + r * 0.12f, (r * 0.22f - side - SDL_fabsf(y)) * 0.7f),
                     r * 0.5f) + 0.5f);
        chrome(&c, d, r, 0.80f, y);
        return c;
    }
    {
        static const unsigned char top[BUTTONS][3] = {
            { 255, 232, 40 }, { 255, 110, 60 }, { 70, 235, 215 }, { 90, 90, 120 } };
        static const unsigned char low[BUTTONS][3] = {
            { 235, 95, 10 }, { 150, 10, 20 }, { 15, 70, 170 }, { 20, 20, 36 } };
        Col a = col(top[what][0], top[what][1], top[what][2], 1);
        Col b = col(low[what][0], low[what][1], low[what][2], 1);
        Col body = mix(a, b, v);
        float gx = x / (r * 0.70f), gy = (y + r * 0.42f) / (r * 0.34f);
        if (down)
            body = mix(body, col(255, 255, 255, 1), 0.28f);
        over(&c, body, r * 0.86f - d + 0.5f);
        if (what == B_TURBO && d > r * 0.66f && d < r * 0.83f) {    /* the chequered flag */
            int k = (int)((SDL_atan2f(y, x) + 3.14159265f) * 20 / 6.2831853f) + (d > r * 0.745f);
            over(&c, k & 1 ? col(250, 250, 250, 1) : col(10, 20, 40, 1), 1);
        }
        over(&c, col(255, 255, 255, 0.45f * (1 - gy * gy * 0.6f)),    /* the gloss */
             (1 - SDL_sqrtf(gx * gx + gy * gy)) * r * 0.3f);
        chrome(&c, d, r, 0.85f, y);
        if (what == B_GAS)
            put_word(&c, "GAS", r * 0.40f, x, y);
        else if (what == B_BRAKE)
            put_word(&c, "BRAKE", r * 0.30f, x, y);
        else if (what == B_TURBO)
            put_word(&c, "TURBO", r * 0.24f, x, y);
        else {
            float bar = SDL_fabsf(SDL_fabsf(x + y * 0.25f) - r * 0.22f);
            over(&c, col(255, 232, 40, 1), SDL_min(r * 0.11f - bar, r * 0.42f - SDL_fabsf(y)) + 0.5f);
        }
    }
    return c;
}

static SDL_Texture *picture(SDL_Renderer *ren, int what, int down, float r)
{
    int n = (int)(r * 2) + 2, i, j;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_RGBA32);
    SDL_Texture *t;
    if (!s)
        return 0;
    for (j = 0; j < n; j++) {
        Uint8 *p = (Uint8 *)s->pixels + j * s->pitch;
        for (i = 0; i < n; i++, p += 4) {
            Col c = pixel(what, down, i + 0.5f - n * 0.5f, j + 0.5f - n * 0.5f, r);
            p[0] = (Uint8)c.r, p[1] = (Uint8)c.g, p[2] = (Uint8)c.b, p[3] = (Uint8)(c.a * 255);
        }
    }
    t = SDL_CreateTextureFromSurface(ren, s);
    SDL_FreeSurface(s);
    if (t)
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}

static void forget(void)
{
    int b, i;
    for (b = 0; b < BUTTONS; b++)
        for (i = 0; i < 2; i++) {
            SDL_DestroyTexture(g_pic[b][i]);
            g_pic[b][i] = 0;
        }
    SDL_DestroyTexture(g_base);
    SDL_DestroyTexture(g_knob);
    g_base = g_knob = 0;
    g_pic_h = 0;
}

static void make(SDL_Renderer *ren)
{
    int b, i;
    if (g_pic_h == g_h)
        return;
    forget();
    for (b = 0; b < BUTTONS; b++)
        for (i = 0; i < 2; i++)
            g_pic[b][i] = picture(ren, b, i, g_button[b].r * g_h);
    g_base = picture(ren, P_STICK, 0, STICK_R * g_h);
    g_knob = picture(ren, P_KNOB, 0, STICK_R * g_h * 0.5f);
    g_pic_h = g_h;
}

static void show(SDL_Renderer *ren, SDL_Texture *t, float x, float y, float scale, int alpha)
{
    int w, h;
    SDL_FRect to;
    if (!t || SDL_QueryTexture(t, 0, 0, &w, &h))
        return;
    to.w = w * scale, to.h = h * scale;
    to.x = x - to.w / 2, to.y = y - to.h / 2;
    SDL_SetTextureAlphaMod(t, (Uint8)alpha);
    SDL_RenderCopyF(ren, t, 0, &to);
}

void touch_draw(SDL_Renderer *ren)
{
    int b, lw, lh, held = stick_held();
    float sx, sy;
    if (!touch_active())
        return;
    SDL_RenderGetLogicalSize(ren, &lw, &lh);
    SDL_RenderSetLogicalSize(ren, 0, 0);
    SDL_GetRendererOutputSize(ren, &g_w, &g_h);
    make(ren);
    sx = held ? g_sx : STICK_X * g_h;
    sy = held ? g_sy : STICK_Y * g_h;
    show(ren, g_base, sx, sy, 1, held ? 235 : 160);
    show(ren, g_knob, sx + g_tilt * STICK_R * g_h * 0.5f, sy, 1, held ? 255 : 175);
    for (b = 0; b < BUTTONS; b++) {
        float x, y;
        int on = g_held[b] != 0;
        centre(b, &x, &y);
        show(ren, g_pic[b][on], x, y, on ? 0.94f : 1, on ? 255 : 175);
    }
    SDL_RenderSetLogicalSize(ren, lw, lh);
}
