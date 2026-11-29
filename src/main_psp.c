/* PSP platform layer: GU rendering, input, save file. */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspiofilemgr.h>
#include "game.h"
#include "gfx.h"

PSP_MODULE_INFO("AshenVow", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
PSP_MAIN_THREAD_STACK_SIZE_KB(64);
PSP_HEAP_SIZE_KB(256);                    /* the game itself never calls malloc */

#define BUF_W 512
#define FB_BYTES (BUF_W * SCREEN_H * 2)   /* 16-bit colour: half the fill cost of 32-bit */
#define BATCH 1536                        /* vertices per draw call, multiple of 3 */

static unsigned int __attribute__((aligned(16))) dlist[128 * 1024];   /* 512 KB */
typedef struct { uint32_t color; int16_t x, y, z, pad; } Vtx;
static Vtx *batch;
static int nvtx, total_vtx;
#define MAX_FRAME_VTX 36000               /* 36000 * 12 B = 422 KB, fits the list */

static void flush(void) {
    if (nvtx)
        sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, nvtx, 0, batch);
    batch = 0; nvtx = 0;
}

void gfx_tri3(int x0, int y0, uint32_t c0, int x1, int y1, uint32_t c1, int x2, int y2, uint32_t c2) {
    if (total_vtx + 3 > MAX_FRAME_VTX) return;
    if ((x0 < 0 && x1 < 0 && x2 < 0) || (x0 > SCREEN_W && x1 > SCREEN_W && x2 > SCREEN_W)) return;  /* cull */
    if ((y0 < 0 && y1 < 0 && y2 < 0) || (y0 > SCREEN_H && y1 > SCREEN_H && y2 > SCREEN_H)) return;
    if (!batch) batch = (Vtx *)sceGuGetMemory(BATCH * sizeof(Vtx));
    Vtx *v = batch + nvtx;
    v[0] = (Vtx){ c0, (int16_t)x0, (int16_t)y0, 0, 0 };
    v[1] = (Vtx){ c1, (int16_t)x1, (int16_t)y1, 0, 0 };
    v[2] = (Vtx){ c2, (int16_t)x2, (int16_t)y2, 0, 0 };
    nvtx += 3; total_vtx += 3;
    if (nvtx == BATCH) flush();
}

static volatile int running = 1;
static int exit_cb(int a, int b, void *c) { (void)a; (void)b; (void)c; running = 0; return 0; }
static int cb_thread(SceSize s, void *a) {
    (void)s; (void)a;
    int id = sceKernelCreateCallback("exit", exit_cb, 0);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}

static void gu_init(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, dlist);
    sceGuDrawBuffer(GU_PSM_5650, (void *)0, BUF_W);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void *)FB_BYTES, BUF_W);
    sceGuOffset(2048 - SCREEN_W / 2, 2048 - SCREEN_H / 2);
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);          /* painter's order: no depth buffer */
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_TEXTURE_2D);          /* no textures at all */
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuShadeModel(GU_SMOOTH);           /* gradients and soft light */
    static const ScePspIMatrix4 dither = {  /* hides banding in 16-bit colour */
        { -4, 0, -3, 1 }, { 2, -2, 3, -1 }, { -3, 1, -4, 0 }, { 3, -1, 2, -2 } };
    sceGuSetDither(&dither);
    sceGuEnable(GU_DITHER);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static uint32_t read_input(void) {
    static const unsigned int map[12] = {
        PSP_CTRL_UP, PSP_CTRL_DOWN, PSP_CTRL_LEFT, PSP_CTRL_RIGHT,
        PSP_CTRL_CROSS, PSP_CTRL_CIRCLE, PSP_CTRL_SQUARE, PSP_CTRL_TRIANGLE,
        PSP_CTRL_LTRIGGER, PSP_CTRL_RTRIGGER, PSP_CTRL_START, PSP_CTRL_SELECT };
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    uint32_t out = 0;
    for (int i = 0; i < 12; i++) if (pad.Buttons & map[i]) out |= 1u << i;
    /* Nub: wide dead zone (PSP-1000 nubs drift). Up/down need a firmer push
       than left/right, so running diagonally doesn't turn into a down slash. */
    int ax = (int)pad.Lx - 128, ay = (int)pad.Ly - 128;
    if (ax < -48) out |= BT_LEFT;
    if (ax >  48) out |= BT_RIGHT;
    if (ay < -78) out |= BT_UP;
    if (ay >  78) out |= BT_DOWN;
    return out;
}

static void load_save(void) {
    Save s;
    SceUID fd = sceIoOpen("ashenvow.sav", PSP_O_RDONLY, 0);
    if (fd < 0) return;
    int n = sceIoRead(fd, &s, sizeof s);
    if (n > 0) save_load(&s, n);
    sceIoClose(fd);
}
static void write_save(void) {
    SceUID fd = sceIoOpen("ashenvow.sav", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0) return;
    sceIoWrite(fd, &G.save, sizeof G.save);
    sceIoClose(fd);
}

int main(void) {
    int th = sceKernelCreateThread("callbacks", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    gu_init();
    game_init();
    load_save();

    /* Stock 222 MHz clock is left alone to save battery. */
    while (running && !G.quit) {
        game_update(read_input());
        /* only touch the Memory Stick on menu screens, never mid-fight */
        if (G.save_dirty && (G.save_now || (G.screen != SC_PLAY && G.screen != SC_CONTROLS))) {
            write_save(); G.save_dirty = 0; G.save_now = 0;
        }

        sceGuStart(GU_DIRECT, dlist);
        total_vtx = 0; batch = 0; nvtx = 0;
        game_draw();                      /* first thing drawn covers the screen */
        flush();
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();      /* one logic step per 60 Hz refresh */
        sceGuSwapBuffers();
    }
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
