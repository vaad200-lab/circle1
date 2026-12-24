#include <stdint.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxpad.h>
#include <psxapi.h>

#define SCREEN_W 320
#define SCREEN_H 240
#define RADIUS   20
#define SPEED    2
#define SEGMENTS 32
#define OT_LEN   8

static DISPENV disp[2];
static DRAWENV draw[2];
static uint32_t ot[2][OT_LEN];
static POLY_F3 circle[2][SEGMENTS];
static uint8_t pad_buf[2][34];
static int db = 0;

static void init(void) {
    ResetGraph(0);

    /* two buffers: draw one while showing the other */
    SetDefDispEnv(&disp[0], 0, 0,        SCREEN_W, SCREEN_H);
    SetDefDrawEnv(&draw[0], 0, SCREEN_H, SCREEN_W, SCREEN_H);
    SetDefDispEnv(&disp[1], 0, SCREEN_H, SCREEN_W, SCREEN_H);
    SetDefDrawEnv(&draw[1], 0, 0,        SCREEN_W, SCREEN_H);

    for (int i = 0; i < 2; i++) {
        setRGB0(&draw[i], 255, 255, 255);   /* white background */
        draw[i].isbg = 1;
    }

    PutDispEnv(&disp[0]);
    PutDrawEnv(&draw[0]);

    InitPAD(pad_buf[0], 34, pad_buf[1], 34);
    StartPAD();
    ChangeClearPAD(0);

    SetDispMask(1);
}

/* the PS1 has no circle primitive, so build it from triangles */
static void draw_circle(int cx, int cy) {
    for (int i = 0; i < SEGMENTS; i++) {
        int a0 = i * 4096 / SEGMENTS;        /* 4096 = 360 degrees */
        int a1 = (i + 1) * 4096 / SEGMENTS;
        POLY_F3 *p = &circle[db][i];

        setPolyF3(p);
        setRGB0(p, 220, 30, 30);
        setXY3(p,
            cx, cy,
            cx + ((icos(a0) * RADIUS) >> 12), cy + ((isin(a0) * RADIUS) >> 12),
            cx + ((icos(a1) * RADIUS) >> 12), cy + ((isin(a1) * RADIUS) >> 12));
        addPrim(&ot[db][0], p);
    }
}

int main(void) {
    int x = SCREEN_W / 2;
    int y = SCREEN_H / 2;

    init();

    while (1) {
        PADTYPE *pad = (PADTYPE *) pad_buf[0];

        if (pad->stat == 0) {                /* controller 1 is connected */
            /* a pressed button reads as 0 */
            if (!(pad->btn & PAD_UP))    y -= SPEED;
            if (!(pad->btn & PAD_DOWN))  y += SPEED;
            if (!(pad->btn & PAD_LEFT))  x -= SPEED;
            if (!(pad->btn & PAD_RIGHT)) x += SPEED;
        }

        /* keep the circle on screen */
        if (x < RADIUS)            x = RADIUS;
        if (x > SCREEN_W - RADIUS) x = SCREEN_W - RADIUS;
        if (y < RADIUS)            y = RADIUS;
        if (y > SCREEN_H - RADIUS) y = SCREEN_H - RADIUS;

        ClearOTagR(ot[db], OT_LEN);
        draw_circle(x, y);

        DrawSync(0);
        VSync(0);
        PutDispEnv(&disp[db]);
        PutDrawEnv(&draw[db]);
        DrawOTag(&ot[db][OT_LEN - 1]);
        db ^= 1;
    }

    return 0;
}
