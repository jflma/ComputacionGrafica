#include "hud.h"
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#include <GL/glut.h>
#else
#include <GL/glut.h>
#endif

static void draw_str(float x, float y, const char *s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *s++);
}

void hud_draw(int n, float sep_r, float ali_r, float coh_r,
              float w_sep, float w_ali, float w_coh,
              float spd_min, float spd_max, int toroidal) {
    char buf[128];
    float lh = 16.0f;
    float px = 8.0f, py = 8.0f;

    glColor3f(1.0f, 1.0f, 0.0f);

    std::snprintf(buf, sizeof(buf), "Boids: %d  (+/- cambia cantidad)", n);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "Sep radio: %.0f  ([/] ajusta)", sep_r);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "Ali radio: %.0f  (;/' ajusta)", ali_r);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "Coh radio: %.0f  (,/. ajusta)", coh_r);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "W-sep:%.2f  W-ali:%.2f  W-coh:%.2f", w_sep, w_ali, w_coh);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "  (Q/A sep)  (W/S ali)  (E/D coh)");
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "Velocidad: %.1f - %.1f", spd_min, spd_max);
    draw_str(px, py, buf); py += lh;

    std::snprintf(buf, sizeof(buf), "Borde: %s  (T toggle)  R reiniciar", toroidal ? "Toroidal" : "Rebote");
    draw_str(px, py, buf);
}
