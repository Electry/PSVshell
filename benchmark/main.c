#include <vita2d.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/power.h>
#include <psp2/sysmodule.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define SKY 0xfff3bc68u
#define WHITE 0xfff4f1e8u
#define N 12000
static const char *modes[] = {
    "Low duty (2 Hz)", "Light", "Tiny triangles", "Alpha overdraw",
    "Offscreen 480x272", "Offscreen 960x544", "CPU spin"
};
static volatile unsigned work;

static bool load(int mode) {
    if (mode == 2) {
        vita2d_color_vertex *v = vita2d_pool_memalign(N * sizeof(*v), 16);
        if (!v) return false;
        for (int i = 0; i < N; i += 3) {
            float x = i % 950, y = (i * 37) % 530;
            v[i] = (vita2d_color_vertex){x, y, 0.5f, SKY};
            v[i+1] = (vita2d_color_vertex){x+2, y, 0.5f, SKY};
            v[i+2] = (vita2d_color_vertex){x, y+2, 0.5f, SKY};
        }
        for (int i = 0; i < 8; ++i)
            vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, v, N);
    } else if (mode >= 3 && mode <= 5) {
        for (int i = 0; i < 48; ++i)
            vita2d_draw_rectangle(0, 0, 960, 544, i & 1 ? 0x16543208 : 0x112f7051);
    } else if (mode == 6) {
        uint32_t t = sceKernelGetProcessTimeLow();
        do {
            for (int i = 0; i < 4096; ++i)
                work = work * 1664525u + 1013904223u;
        } while (sceKernelGetProcessTimeLow() - t < 32000);
    }
    return true;
}

static void inventory(FILE *file) {
    SceUID ids[128];
    SceSize count = 128;
    int rc = sceKernelGetModuleList(0xff, ids, &count);
    fprintf(file, "modules_rc=%08x hud_rc=%08x capture_rc=%08x\n", rc,
        sceSysmoduleIsLoaded(SCE_SYSMODULE_RAZOR_HUD),
        sceSysmoduleIsLoaded(SCE_SYSMODULE_RAZOR_CAPTURE));
    for (unsigned i = 0; rc >= 0 && i < count && i < 128; ++i) {
        SceKernelModuleInfo m = { .size = sizeof(m) };
        if (sceKernelGetModuleInfo(ids[i], &m) < 0) continue;
        m.module_name[sizeof(m.module_name)-1] = 0;
        if (strstr(m.module_name, "Gpu") || strstr(m.module_name, "Gxm") ||
            strstr(m.module_name, "Razor"))
            fprintf(file, "%s version_bytes=%02x,%02x\n", m.module_name, m.modver[0], m.modver[1]);
    }
    fputs("process_us,mode,cap_requested,frames,window_us,es4_mhz\n", file);
}

int main(void) {
    if (vita2d_init_advanced(2097152) <= 0) return 1;
    vita2d_pgf *font = vita2d_load_default_pgf();
    if (!font) {
        vita2d_fini();
        return 1;
    }
    vita2d_texture *target[2] = {
        vita2d_create_empty_texture_rendertarget(480, 272, SCE_GXM_TEXTURE_FORMAT_A8B8G8R8),
        vita2d_create_empty_texture_rendertarget(960, 544, SCE_GXM_TEXTURE_FORMAT_A8B8G8R8)
    };
    vita2d_set_clear_color(0xff1c1610);
    vita2d_set_vblank_wait(0);
    FILE *file = fopen("ux0:data/psvs-load.txt", "w");
    if (file) inventory(file);
    int mode = 0, frames = 0, fps = 0, rows = 0;
    bool cap = false;
    uint32_t previous = 0, window = sceKernelGetProcessTimeLow();
    for (;;) {
        uint32_t now = sceKernelGetProcessTimeLow();
        SceCtrlData pad = {0};
        if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0) {
            uint32_t keys = pad.buttons & ~previous;
            previous = pad.buttons;
            if (keys & SCE_CTRL_START) break;
            if (keys & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) {
                if (keys & SCE_CTRL_LEFT) mode = (mode + 6) % 7;
                if (keys & SCE_CTRL_RIGHT) mode = (mode + 1) % 7;
                if (keys & SCE_CTRL_CROSS) cap = !cap;
                window = now;
                frames = fps = 0;
            }
        }
        bool offscreen = mode == 4 || mode == 5;
        bool ok = !offscreen || target[mode - 4] != NULL;
        vita2d_pool_reset();
        if (offscreen && ok) {
            vita2d_start_drawing_advanced(target[mode - 4], 0);
            vita2d_clear_screen();
            load(mode);
            vita2d_end_drawing();
        }
        vita2d_start_drawing_advanced(NULL, 0);
        vita2d_clear_screen();
        if (!offscreen) ok = load(mode);
        vita2d_draw_rectangle(38, 174, 884, 326, 0xee231b14);
        vita2d_draw_rectangle(38, 174, 6, 326, SKY);
        vita2d_pgf_draw_text(font, 72, 222, SKY, 1.1f, "PSVshell   /   GPU LAB");
        vita2d_pgf_draw_textf(font, 72, 283, WHITE, 1.6f, "%02d   %s", mode,
                              ok ? modes[mode] : "Workload unavailable");
        vita2d_pgf_draw_textf(font, 72, 338, SKY, 1.1f, "%d loops/s     %s     %d MHz     log %s",
            fps, mode == 0 ? "2 Hz" : cap ? "30 Hz target" : "No app cap",
            scePowerGetGpuClockFrequency(), file ? "on" : "off");
        vita2d_draw_rectangle(72 + (now / 3000) % 780, 367, 32, 4, SKY);
        vita2d_pgf_draw_text(font, 72, 441, WHITE, 1.0f, "Left / Right    workload       X    pacing       Start    save and quit");
        vita2d_end_drawing();
        vita2d_swap_buffers();
        ++frames;
        uint32_t budget = mode == 0 ? 500000 : cap ? 33333 : 0;
        uint32_t elapsed = sceKernelGetProcessTimeLow() - now;
        if (elapsed < budget) sceKernelDelayThread(budget - elapsed);
        uint32_t end = sceKernelGetProcessTimeLow(), dt = end - window;
        if (dt >= 1000000) {
            fps = (int)((uint64_t)frames * 1000000 / dt);
            if (file && rows < 300) {
                fprintf(file, "%u,%d,%d,%d,%u,%d\n", (unsigned)end, ok ? mode : -1,
                        cap, frames, (unsigned)dt, scePowerGetGpuClockFrequency());
                if (++rows == 300) {
                    fclose(file);
                    file = NULL;
                }
            }
            frames = 0;
            window = end;
        }
    }
    if (file) fclose(file);
    vita2d_wait_rendering_done();
    for (int i = 0; i < 2; ++i)
        if (target[i]) vita2d_free_texture(target[i]);
    vita2d_free_pgf(font);
    vita2d_fini();
    return 0;
}
