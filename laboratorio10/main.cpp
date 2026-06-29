#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <GL/glut.h>
#else
#include <GL/glut.h>
#endif

#include "params.h"
#include "boid.h"
#include "hud.h"

int   g_n       = 50;
float g_sep_r   = 25.0f;
float g_ali_r   = 60.0f;
float g_coh_r   = 80.0f;
float g_w_sep   = 1.5f;
float g_w_ali   = 1.0f;
float g_w_coh   = 0.8f;
float g_spd_min = 40.0f;
float g_spd_max = 120.0f;
int   g_toroidal = 0;
float g_width   = 800.0f;
float g_height  = 600.0f;

static Boid flock[MAX_BOIDS];
static int  win_w = 800, win_h = 600;
static int  prev_t = 0;

static void reset_flock() {
    for (int i = 0; i < g_n; i++)
        flock[i].init(g_width, g_height);
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, win_w, 0, win_h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    for (int i = 0; i < g_n; i++)
        flock[i].draw();

    hud_draw(g_n, g_sep_r, g_ali_r, g_coh_r,
             g_w_sep, g_w_ali, g_w_coh,
             g_spd_min, g_spd_max, g_toroidal);

    glutSwapBuffers();
}

static void idle() {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - prev_t) / 1000.0f;
    if (dt > 0.05f) dt = 0.05f;
    prev_t = now;

    for (int i = 0; i < g_n; i++)
        flock[i].update(flock, g_n, dt, g_width, g_height);

    glutPostRedisplay();
}

static void reshape(int w, int h) {
    win_w = w; win_h = h;
    g_width  = static_cast<float>(w);
    g_height = static_cast<float>(h);
    glViewport(0, 0, w, h);
}

static void keyboard(unsigned char k, int /*x*/, int /*y*/) {
    switch (k) {
        case '+': case '=':
            if (g_n < MAX_BOIDS) { flock[g_n].init(g_width, g_height); g_n++; }
            break;
        case '-':
            if (g_n > MIN_BOIDS) g_n--;
            break;

        case '[': g_sep_r -= 5.0f; if (g_sep_r < 5) g_sep_r = 5; break;
        case ']': g_sep_r += 5.0f; break;

        case ';':  g_ali_r -= 5.0f; if (g_ali_r < 5) g_ali_r = 5; break;
        case ':': g_ali_r += 5.0f; break;

        case ',': g_coh_r -= 5.0f; if (g_coh_r < 5) g_coh_r = 5; break;
        case '.': g_coh_r += 5.0f; break;

        case 'q': g_w_sep += 0.1f; break;
        case 'a': g_w_sep -= 0.1f; if (g_w_sep < 0) g_w_sep = 0; break;

        case 'w': g_w_ali += 0.1f; break;
        case 's': g_w_ali -= 0.1f; if (g_w_ali < 0) g_w_ali = 0; break;

        case 'e': g_w_coh += 0.1f; break;
        case 'd': g_w_coh -= 0.1f; if (g_w_coh < 0) g_w_coh = 0; break;

        case 't': case 'T': g_toroidal = !g_toroidal; break;

        case 'r': case 'R': reset_flock(); break;

        case 27: exit(0);
    }
}

int main(int argc, char **argv) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(win_w, win_h);
    glutCreateWindow("Boids - Comportamiento Colectivo");
    glutFullScreen(); 

    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);

    reset_flock();
    prev_t = glutGet(GLUT_ELAPSED_TIME);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}
