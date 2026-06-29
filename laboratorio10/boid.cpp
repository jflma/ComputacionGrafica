#include "boid.h"
#include "params.h"
#include <cstdlib>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#include <GL/glut.h>
#else
#include <GL/glut.h>
#endif

static float randf(float lo, float hi) {
    return lo + (hi - lo) * (static_cast<float>(rand()) / RAND_MAX);
}

static float dist2(float ax, float ay, float bx, float by) {
    float dx = ax - bx, dy = ay - by;
    return dx*dx + dy*dy;
}

void Boid::init(float wx, float wy) {
    x  = randf(0.0f, wx);
    y  = randf(0.0f, wy);
    float angle = randf(0.0f, 6.2831f);
    float spd   = randf(g_spd_min, g_spd_max);
    vx = std::cos(angle) * spd;
    vy = std::sin(angle) * spd;
}

static void clamp_speed(Boid &b) {
    float spd = std::sqrt(b.vx*b.vx + b.vy*b.vy);
    if (spd < 1e-4f) spd = 1e-4f;
    if (spd < g_spd_min) {
        b.vx = b.vx / spd * g_spd_min;
        b.vy = b.vy / spd * g_spd_min;
    } else if (spd > g_spd_max) {
        b.vx = b.vx / spd * g_spd_max;
        b.vy = b.vy / spd * g_spd_max;
    }
}

void Boid::update(Boid *flock, int n, float dt, float wx, float wy) {
    float sx=0, sy=0;
    float ax=0, ay=0;
    float cx=0, cy=0;
    int   ns=0, na=0, nc=0;

    float sr2 = g_sep_r * g_sep_r;
    float ar2 = g_ali_r * g_ali_r;
    float cr2 = g_coh_r * g_coh_r;

    for (int i = 0; i < n; i++) {
        Boid &o = flock[i];
        if (&o == this) continue;
        float d2 = dist2(x, y, o.x, o.y);

        if (d2 < sr2 && d2 > 0.0f) {
            float d = std::sqrt(d2);
            sx += (x - o.x) / d;
            sy += (y - o.y) / d;
            ns++;
        }
        if (d2 < ar2) { ax += o.vx; ay += o.vy; na++; }
        if (d2 < cr2) { cx += o.x;  cy += o.y;  nc++; }
    }

    if (ns > 0) { sx /= ns; sy /= ns; }

    if (na > 0) {
        ax = ax/na - vx;
        ay = ay/na - vy;
    }

    if (nc > 0) {
        float dx = cx/nc - x;
        float dy = cy/nc - y;
        float d  = std::sqrt(dx*dx + dy*dy);
        if (d > 0.0f) { cx = dx/d; cy = dy/d; }
        else          { cx = 0;    cy = 0;    }
    }

    vx += g_w_sep*sx + g_w_ali*ax + g_w_coh*cx;
    vy += g_w_sep*sy + g_w_ali*ay + g_w_coh*cy;

    if (!g_toroidal) {
        const float margin = 40.0f;
        const float wstr   = 1.5f;
        if (x < margin) {
            float t = 1.0f - x / margin;
            vx += wstr * t * t * g_spd_max;
        }
        if (x > wx - margin) {
            float t = 1.0f - (wx - x) / margin;
            vx -= wstr * t * t * g_spd_max;
        }
        if (y < margin) {
            float t = 1.0f - y / margin;
            vy += wstr * t * t * g_spd_max;
        }
        if (y > wy - margin) {
            float t = 1.0f - (wy - y) / margin;
            vy -= wstr * t * t * g_spd_max;
        }
    }

    clamp_speed(*this);

    x += vx * dt;
    y += vy * dt;

    if (g_toroidal) {
        if (x < 0)  x += wx;
        if (x > wx) x -= wx;
        if (y < 0)  y += wy;
        if (y > wy) y -= wy;
    } else {
        if (x < 0)  { x = 0;  vx = fabsf(vx); }
        if (x > wx) { x = wx; vx = -fabsf(vx); }
        if (y < 0)  { y = 0;  vy = fabsf(vy); }
        if (y > wy) { y = wy; vy = -fabsf(vy); }
    }
}

void Boid::draw() const {
    float angle = std::atan2(vy, vx) * 57.2957f;
    glPushMatrix();
        glTranslatef(x, y, 0.0f);
        glRotatef(angle, 0.0f, 0.0f, 1.0f);
        glBegin(GL_TRIANGLES);
            glColor3f(0.2f, 0.8f, 1.0f);
            glVertex2f( 8.0f,  0.0f);
            glColor3f(0.0f, 0.4f, 0.8f);
            glVertex2f(-5.0f,  4.0f);
            glVertex2f(-5.0f, -4.0f);
        glEnd();
    glPopMatrix();
}
