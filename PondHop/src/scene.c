#include "pond.h"
#include "words.h"

#define DEEP 0x083d47
#define MILK 0xfffce3
#define SUN  0xffdf50
#define PINK 0xff7082

static void pill(int x, int y, int w, int r, Ink c)
{
    int half = w / 2 - r;
    box(x - half, y - r, half * 2, r * 2 + 1, c);
    disc(x - half, y, r, c);
    disc(x + half, y, r, c);
}

static void sparkle(int x, int y, int r, Ink c)
{
    star(x, y, r, c);
    if (r >= 4) {
        box(x - 1, y - 1, 3, 3, c);
        box(x, y - 2, 1, 5, MILK);
    }
}

static void ripple(int x, int y, int r, Ink c)
{
    for (int i = 8; i <= 168; i += 4) {
        int dx = wave(i + 90, r), dy = wave(i, r / 2);
        box(x + dx, y + dy, 3, 1, c);
        box(x - dx, y - dy, 3, 1, c);
    }
}

static void lotus(int x, int y, int s)
{
    oval(x, y + 3, s * 2, s / 2, 0x167863);
    for (int i = -2; i <= 2; ++i) {
        int h = s * (4 - mag(i)) / 3;
        int px = x + i * s / 2;
        line(x, y, px, y - h, s / 2, 0xff7d9b);
        oval(px, y - h, s / 3, s / 2, 0xffa9bd);
        oval(px, y - h - 2, s / 4, s / 3, 0xffdfdf);
    }
    for (int i = -1; i <= 1; ++i) {
        oval(x + i * s / 2, y - s / 3, s * 2 / 3, s / 2, 0xff7598);
        oval(x + i * s / 2, y - s / 3 - 2, s / 2, s / 3, 0xffcfdf);
    }
    oval(x, y - 4, s / 2, s / 4, SUN);
    disc(x - 1, y - 6, 2, MILK);
}

static void koi(int x, int y, int dir, int t)
{
    // A chain of shrinking sections bends towards the tail.
    for (int i = 24; i >= 0; --i) {
        int px = x - dir * 2 * i;
        int py = y + wave(t + i * 7, 2 + i / 3);
        int r = i < 6 ? 5 + i : 11 - (i - 6) / 2;
        if (i == 24) {
            for (int a = -1; a <= 1; a += 2)
                line(px, py, px - dir * 11, py + a * 7, 5, 0x85ddc9);
        }
        if (i == 9) oval(px, py, 4, 15, 0x8ee2ce);
        Ink c = i < 5 || (i > 10 && i < 16) || i > 20 ? 0xfc9b6e : 0xc4f1d7;
        disc(px, py, r, c);
        if (i == 2) {
            disc(px, py - 5, 1, DEEP);
            disc(px, py + 5, 1, DEEP);
        }
    }
}

static void water(int t)
{
    gradient(0, 166, 0x087d83, 0x35c2b5);
    gradient(166, 360, 0x35c2b5, 0x09678b);
    koi((t / 36) % 500 - 65, 126 + wave(t / 25, 23), 1, t / 4);
    koi(410 - (t / 45) % 400, 249 + wave(t / 20, 20), -1, t / 5);
    for (int i = 1; i < 90; ++i) {
        int x = (i * 107) % 360 + wave(t / 20 + i * 41, 6);
        int y = (i * i * 13 + i * 36) % 349;
        int w = 4 + i % 23;
        Ink c = mix(0x25a9a9, 0x88fbe1, 40 + wave(t / 10 + i * 31, 32), 100);
        oval(x, y, w, 1, c);
        if (i % 3 == 1) oval(x + w, y + 5, w / 2, 1, c);
        if (i % 4 == 1) sparkle(x - 6, y - 4, 3 + wave(t / 5 + 31 * i, 2), 0xceffec);
    }
    for (int i = 0; i < 12; ++i) {
        int x = (i * 157 + 30) % 360;
        int y = 357 - ((i * 83 + t / 50) % 360);
        ring(x, y, 2 + i % 4, 1, 0x72e7d6);
        box(x - 2, y - 2, 2, 1, MILK);
    }
    // Decorative lily clusters stay at the rim of the display.
    static const int leaves[][3] = {
        {14,104,48},{57,73,34},{25,145,26},{83,49,17},
        {311,53,42},{334,88,29},{348,210,28},{352,239,41},
        {287,311,44},{318,275,24},{70,312,39},{37,271,26},{9,234,24}
    };
    for (int i = 0; i < (int)(sizeof leaves / sizeof *leaves); ++i) {
        int x = leaves[i][0], y = leaves[i][1], r = leaves[i][2];
        oval(x, y + 4, r + 1, r * 2 / 3, 0x096e70);
        oval(x, y, r, r * 2 / 3, 0x6dc663);
        oval(x, y + 2, r, r * 2 / 3, i % 2 ? 0x22a876 : 0x169c6a);
        line(x, y, x + (x < 180 ? r : -r), y, 3, 0x117c63);
        line(x, y, x + (x < 180 ? r : -r) * 2 / 3, y - r / 3, 1, 0x59be72);
    }
    lotus(48, 105 + wave(t / 7, 2), 16);
    lotus(306, 282 + wave(t / 8, 2), 14);
    lotus(78, 319, 11);
}

static void pad(int x, int y, int r, int dir, bool target, int t)
{
    int h = r * 3 / 5;
    ripple(x, y + 9, r + 8 + wave(t / 7, 3), 0x8ff4d3);
    oval(x, y + 9, r + 1, h + 1, 0x0b7c77);
    oval(x, y + 4, r + 1, h + 2, 0x145c46);
    oval(x, y + 3, r, h, 0x4faf42);
    oval(x, y, r, h, 0xe1fa71);
    oval(x, y, r - 2, h - 2, 0x9ae342);
    oval(x, y - 2, r - 8, h - 6, 0x89d83c);
    for (int a = 12; a < 360; a += 40)
        line(x, y, x + wave(a, r - 6), y + wave(a + 90, h - 4), 1, 0xb8ee5b);
    for (int i = r / 3; i <= r; ++i) {
        int cut = (i - r / 3) / 4;
        box(x + dir * i, y - cut, 1, cut * 2 + 1, 0x318c43);
        box(x + dir * i, y - cut + 4, 1, cut * 2, 0x16958a);
    }
    int dx = x - dir * r / 2;
    disc(dx, y - 8, 4, 0x60bb4f);
    disc(dx, y - 9, 3, 0xc5fb8c);
    disc(dx - 1, y - 10, 1, MILK);
    disc(dx - dir * 6, y - 6, 2, MILK);
    if (target) {
        int glow = wave(t / 4, 2);
        oval(x, y, 20 + glow, 12 + glow, 0xfaffbf);
        oval(x, y, 17 + glow, 10 + glow, 0x74c73e);
        oval(x, y, 11, 7, 0xfcffb0);
        oval(x, y, 7, 4, 0xffac30);
        sparkle(x, y - 23 + glow, 7, 0xfff185);
    }
}

// Body, cheeks and eyes share the same squash. Feet stay planted until takeoff.
static void frog(int x, int y, int dir, int squash, int air, int t)
{
    int face = y - 31 + squash;
    int w = 26 + squash / 3;
    bool blink = t % 3000 > 2870 && !air;
    for (int s = -1; s <= 1; s += 2) {
        int foot = x + s * (20 + air / 7);
        if (air) {
            line(x + s * 14, y - 11, foot, y - 5, 10, DEEP);
            line(x + s * 14, y - 11, foot, y - 5, 6, 0x7aea45);
        }
        oval(foot, y - 6, 10, 8, DEEP);
        oval(foot, y - 7, 8, 6, 0x53b941);
        oval(foot, y - 1, 10, 4, DEEP);
        oval(foot, y - 2, 8, 3, 0xc4ef4b);
    }
    oval(x, y - 13, 21, 17, DEEP);
    oval(x, y - 14, 19, 16, 0x6ad236);
    oval(x, y - 10, 14, 12, MILK);
    line(x - dir * 13, face + 13, x - dir * 33, face + 9 + wave(t / 3, 3), 7, 0xbc4249);
    line(x - dir * 13, face + 11, x - dir * 33, face + 7 + wave(t / 3, 3), 5, PINK);
    oval(x, face + 13, 21, 6, 0xc2394b);
    oval(x, face + 12, 21, 4, PINK);
    oval(x, face, w + 2, 19, DEEP);
    for (int s = -1; s <= 1; s += 2) disc(x + s * 15, face - 11, 13, DEEP);
    oval(x, face - 1, w, 18, 0xaff044);
    oval(x, face + 6, w - 4, 10, 0xe3fa82);
    for (int s = -1; s <= 1; s += 2) {
        int eye = x + s * 15;
        disc(eye, face - 11, 11, 0xaff044);
        if (blink) pill(eye, face - 10, 12, 2, DEEP);
        else {
            disc(eye, face - 11, 8, MILK);
            disc(eye + 2 * dir, face - 11, 6, DEEP);
            disc(eye + 2 * dir - 1, face - 13, 2, 0xffffff);
        }
        oval(x + s * 18, face + 3, 5, 3, 0xff897a);
        int hand = x + s * 11;
        oval(hand, y, 6, 5, DEEP);
        oval(hand, y - 1, 4, 4, 0xcefa59);
    }
    if (air) {
        oval(x, face + 4, 6, 6, DEEP);
        oval(x, face + 7, 4, 2, PINK);
    } else {
        for (int i = -7; i <= 7; ++i) box(x + i, face + 5 - i * i / 15, 2, 2, DEEP);
    }
}

static int digits(int n)
{
    return n >= 1000 ? 4 : n >= 100 ? 3 : n >= 10 ? 2 : 1;
}

static void number(int n, int x, int y, bool big, Ink c)
{
    int step = big ? 23 : 12;
    x += (digits(n) - 1) * step / 2;
    do {
        const Label *l = &(big ? large : small)[n % 10];
        label(l, x, y + 2, DEEP);
        label(l, x, y, c);
        x -= step;
    } while ((n /= 10) > 0);
}

static void high_score(int n, int y)
{
    int w = 12 * digits(n);
    pill(180, y, w + 64, 15, DEEP);
    label(&best, 176 - w / 2, y, MILK);
    number(n, 198, y, false, SUN);
}

static void button(const Label *word)
{
    pill(180, 301, word->w + 34, 19, DEEP);
    pill(180, 297, word->w + 32, 18, 0xf69d33);
    pill(180, 295, word->w + 32, 17, SUN);
    label(word, 180, 295, DEEP);
}

static int blend(int a, int b, int p)
{
    return a + (b - a) * p / 100;
}

static void spray(int x, int y, int p, bool wet)
{
    for (int i = 0; i < 12; ++i) {
        int dx = wave(i * 137, 20 + i * 4) * p / 100;
        int dy = wave(i * 137 + 90, 26) * p / 100;
        dy -= p * (100 - p) * (i % 3 + 2) / 125;
        int r = 5 - p / 20;
        if (wet) disc(x + dx, y + dy, r, i % 2 ? MILK : 0x86fcec);
        else sparkle(x + dx, y + dy, r, i % 2 ? SUN : MILK);
    }
}

static void volume_button(Volume level)
{
    int x = VOLUME_X, y = VOLUME_Y;
    disc(x, y + 2, 24, DEEP);
    disc(x, y, 24, level == MUTED ? 0xffad98 : SUN);
    disc(x, y, 22, DEEP);
    box(x - 13, y - 4, 6, 9, MILK);
    for (int i = 0; i < 7; ++i)
        box(x - 9 + i, y - 4 - i, 1, 9 + 2 * i, MILK);
    if (level == MUTED) {
        line(x + 3, y - 4, x + 11, y + 4, 3, PINK);
        line(x + 3, y + 4, x + 11, y - 4, 3, PINK);
    } else {
        for (int i = 0; i < (int)level; ++i) {
            int r = 5 + 5 * i;
            for (int a = -46; a <= 46; a += 4)
                box(x - 2 + wave(a + 90, r), y + wave(a, r), 2, 2, SUN);
        }
    }
}

static void logo(void)
{
    label(&rim, 180, 85, DEEP);
    label(&rim, 180, 81, DEEP);
    label(&title, 180, 81, 0xffac35);
    label(&title, 181, 80, 0xfff89e);
    label(&title, 180, 80, 0xfff89e);
}

// The frog hops in from the edge while the hardware plays the startup buffer.
void pond_intro(int ms)
{
    water(ms);
    logo();
    int p = min2(100, ms / 12);
    int pan = clamp((ms - 1650) / 7, 0, 100);
    int shift = 65 * pan * pan * (300 - 2 * pan) / 1000000;
    int x = -28 + 208 * p / 100 - shift;
    int z = p * (100 - p) / 44;
    if (pan > 15) pad(310 - shift, 162, 51 * (pan - 15) / 85, 1, true, ms);
    pad(180 - shift, 235, 56, -1, false, ms);
    if (p == 100) {
        oval(x, 238, 26, 8, 0x53b444);
        if (ms < 1650) spray(x, 235, (ms - 1200) * 100 / 450, true);
    }
    frog(x, 235 - z, 1, p == 100 ? wave(ms / 4, 2) : 0, z, ms);
    if (ms >= 1650) {
        for (int i = 0; i < 6; ++i) {
            int a = i * 60 + ms / 7;
            sparkle(x + wave(a, 70), 202 + wave(a + 90, 54), 4 + wave(a * 3, 2), SUN);
        }
    }
}

void pond_draw(const Pond *g)
{
    int t = g->clock;
    water(t);
    if (g->phase == RESULT) {
        pill(180, 172, 222, 85, DEEP);
        pill(180, 169, 214, 81, 0x12605c);
        label(g->record ? &record : &roundScore, 180, 122, SUN);
        number(g->score, 180, 169, true, MILK);
        high_score(g->best, 217);
        if (g->age >= REPLAY_MS) button(&again);
        volume_button(g->level);
        return;
    }

    Target a = g->target;
    int x = 180 - a.dir * a.gap / 2, y = 235;
    int tx = x + a.dir * a.gap, ty = y - a.gap * 9 / 16;
    int fx = x, fy = y, z = 0, squash = wave(t / 5, 1);
    int p = 0;
    if (g->phase == PAN) {
        Target b = g->next;
        p = g->age * 100 / PAN_MS;
        int ease = p * p * (300 - 2 * p) / 10000;
        int nx = 180 - b.dir * b.gap / 2;
        int dx = blend(0, nx - tx, ease), dy = blend(0, y - ty, ease);
        tx += dx;
        ty += dy;
        x += dx;
        y += dy;
        int error = blend(distance_held(g) - a.gap, 0, ease);
        fx = tx + a.dir * error;
        fy = ty - error * 9 / 16;
        squash = max2(0, 9 - p / 4);
        if (p > 20)
            pad(tx + b.dir * b.gap, ty - b.gap * 9 / 16,
                b.radius * min2(65, p - 18) / 65, b.dir, true, t);
    } else if (g->phase == CHARGE) {
        squash = min2(12, g->held / 65);
    } else if (g->phase == AIR || g->phase == SPLASH) {
        p = g->phase == AIR ? g->age * 100 / g->flight : 100;
        int d = distance_held(g) * p / 100;
        if (distance_held(g) <= margin(g->home)) d = d * (100 - p) / 50;
        fx += a.dir * d;
        fy -= d * 9 / 16;
        z = p * (100 - p) * (32 + distance_held(g) / 4) / 2500;
    }
    pad(tx, ty, a.radius, a.dir, g->phase != PAN, t);
    pad(x, y, g->home, -a.dir, false, t);
    if (g->phase == SPLASH) {
        p = g->age * 100 / SPLASH_MS;
        ripple(fx, fy, 15 + p / 2, MILK);
        ripple(fx, fy, 9 + p / 3, 0x9afedc);
        if (p < 30) {
            frog(fx, fy + p / 2, a.dir, 8, 0, t);
            oval(fx, fy + 5, 34, 15, 0x44c4bc);
            ripple(fx, fy, 34, 0xc5fff5);
        }
        for (int i = 0; i < 7; ++i) {
            int dx = wave(i * 51, 11 + p / 3), dy = wave(i * 51 + 90, 8 + p / 6);
            ring(fx + dx, fy + dy, 6 - p / 19, 1, MILK);
        }
        spray(fx, fy, p, true);
    } else {
        oval(fx, fy + 3, 26 - z / 6, 8 - z / 18, z > 20 ? 0x168c83 : 0x53b444);
        frog(fx, fy - z, a.dir, squash, z, t);
    }
    if (g->phase == TITLE) {
        logo();
        high_score(g->best, 37);
        button(&hold);
        volume_button(g->level);
    } else {
        pill(180, 47, digits(g->score) * 23 + 40, 24, DEEP);
        number(g->score, 180, 46, true, MILK);
        if (g->phase == PAN) spray(fx, fy, p, false);
        if (g->phase == PAN || (g->phase == READY && g->award && g->age < 400)) {
            int cx = g->chain ? 202 : 180;
            pill(180, 94, g->chain ? 94 : 55, 15, DEEP);
            if (g->chain) label(&perfect, 164, 94, SUN);
            label(&plus, cx - 8, 94, MILK);
            number(g->award, cx + 7, 94, false, SUN);
        }
    }
}
