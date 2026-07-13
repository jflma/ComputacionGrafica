#ifndef M_PI
#  define M_PI 3.14159265358979323846
#endif

#ifdef _WIN32
  #include <windows.h>
#endif

#include <GL/glut.h>
#include <GL/glu.h>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <string>

static const int    WINDOW_W     = 900;
static const int    WINDOW_H     = 600;
static const int    NUM_DROPS    = 1200;

static const float  WORLD_HALF   = 30.0f; 
static const float  FLOOR_Y      = 0.0f;
static const float  SKY_Y        = 20.0f;

static const float  DROP_SPEED   = 14.0f;

static const float  DROP_W       = 0.06f;
static const float  DROP_H       = 0.55f;

static float camX = 0.0f, camY = 2.5f, camZ = 10.0f;
static float yaw   = 180.0f;   
static float pitch = -10.0f;  
static float moveSpeed = 5.0f;

static bool isDragging = false;
static int lastMouseX = 0;
static int lastMouseY = 0;

static bool keys[256] = {false};

static int   lastTime  = 0;
static float totalTime = 0.0f;
static int   frames    = 0;
static float fps       = 0.0f;
static float msFrame   = 0.0f;

struct Drop {
    float x, y, z;   
    float phase;      
    bool isSplashing;
    float splashTimer;
};

static std::vector<Drop> drops(NUM_DROPS);


static void getViewMatrix(float vm[16])
{
    glGetFloatv(GL_MODELVIEW_MATRIX, vm);
}

static void getCameraRightUp(const float vm[16],
                              float right[3], float up[3])
{
    right[0] = vm[0]; right[1] = vm[1]; right[2] = vm[2];
    up[0]    = vm[4]; up[1]    = vm[5]; up[2]    = vm[6];
}

static void normalize3(float v[3])
{
    float len = sqrtf(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    if (len > 1e-6f) { v[0]/=len; v[1]/=len; v[2]/=len; }
}

static void initDrops()
{
    srand((unsigned)time(nullptr));
    for (auto &d : drops) {
        d.x = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * WORLD_HALF;
        d.y = ((float)rand()/RAND_MAX) * (SKY_Y - FLOOR_Y) + FLOOR_Y;
        d.z = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * WORLD_HALF;
        d.phase = (float)rand()/RAND_MAX;
        d.isSplashing = false;
        d.splashTimer = 0.0f;
    }
}

static void respawnDrop(Drop &d)
{
    d.x = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * WORLD_HALF;
    d.y = SKY_Y + ((float)rand()/RAND_MAX) * 5.0f;
    d.z = ((float)rand()/RAND_MAX * 2.0f - 1.0f) * WORLD_HALF;
    d.phase = (float)rand()/RAND_MAX;
    d.isSplashing = false;
    d.splashTimer = 0.0f;
}

static void drawFloor()
{
    glColor3f(0.18f, 0.38f, 0.12f);   
    glBegin(GL_QUADS);
        float step = 2.0f;
        for (float x = -WORLD_HALF; x < WORLD_HALF; x += step) {
            for (float z = -WORLD_HALF; z < WORLD_HALF; z += step) {
                int ix = (int)(x/step), iz = (int)(z/step);
                if ((ix + iz) % 2 == 0)
                    glColor3f(0.18f, 0.38f, 0.12f);
                else
                    glColor3f(0.14f, 0.30f, 0.09f);

                glVertex3f(x,        FLOOR_Y, z);
                glVertex3f(x+step,   FLOOR_Y, z);
                glVertex3f(x+step,   FLOOR_Y, z+step);
                glVertex3f(x,        FLOOR_Y, z+step);
            }
        }
    glEnd();
}


static void drawSky()
{
    float S = WORLD_HALF + 2.0f;
    float TOP = SKY_Y + 2.0f;
    float BOT = FLOOR_Y;

    glColor3f(0.05f, 0.07f, 0.18f);   

    glBegin(GL_QUADS);
        glVertex3f(-S, TOP, -S);
        glVertex3f( S, TOP, -S);
        glVertex3f( S, TOP,  S);
        glVertex3f(-S, TOP,  S);

        glVertex3f(-S, BOT,  S);
        glVertex3f( S, BOT,  S);
        glVertex3f( S, TOP,  S);
        glVertex3f(-S, TOP,  S);

        glVertex3f(-S, BOT, -S);
        glVertex3f( S, BOT, -S);
        glVertex3f( S, TOP, -S);
        glVertex3f(-S, TOP, -S);

        glVertex3f( S, BOT, -S);
        glVertex3f( S, BOT,  S);
        glVertex3f( S, TOP,  S);
        glVertex3f( S, TOP, -S);

        glVertex3f(-S, BOT, -S);
        glVertex3f(-S, BOT,  S);
        glVertex3f(-S, TOP,  S);
        glVertex3f(-S, TOP, -S);
    glEnd();
}

static void drawDrop(const Drop &d,
                     const float right[3], const float up[3])
{
    if (d.isSplashing) {
        float progress = 1.0f - (d.splashTimer / 0.15f);
        float sSize = 0.02f + progress * 0.12f; 
        float alpha = 0.82f * (1.0f - progress);
        
        glColor4f(0.7f, 0.85f, 1.0f, alpha);
        
        glBegin(GL_LINE_LOOP);
        for(int i=0; i<8; ++i) {
            float angle = i * (float)(M_PI) / 4.0f;
            glVertex3f(d.x + cosf(angle)*sSize, FLOOR_Y + 0.01f, d.z + sinf(angle)*sSize);
        }
        glEnd();
        
        float bounceH = sinf(progress * (float)(M_PI)) * 0.15f;
        glBegin(GL_LINES);
        for(int i=0; i<3; ++i) {
            float angle = i * (float)(M_PI) * 2.0f / 3.0f;
            float bx = d.x + cosf(angle)*sSize*0.5f;
            float bz = d.z + sinf(angle)*sSize*0.5f;
            glVertex3f(bx, FLOOR_Y + 0.01f, bz);
            glVertex3f(bx, FLOOR_Y + 0.01f + bounceH, bz);
        }
        glEnd();
        
        glColor4f(0.7f, 0.85f, 1.0f, 0.82f);
        return;
    }

    static const float sq[4][2] = {
        {-0.5f, -0.5f},
        { 0.5f, -0.5f},
        { 0.5f,  0.5f},
        {-0.5f,  0.5f}
    };

    float r[3] = {right[0], right[1], right[2]};
    float u[3] = {up[0],    up[1],    up[2]   };

    glBegin(GL_TRIANGLE_STRIP);
        glVertex3f(d.x + r[0]*sq[0][0]*DROP_W + u[0]*sq[0][1]*DROP_H,
                   d.y + r[1]*sq[0][0]*DROP_W + u[1]*sq[0][1]*DROP_H,
                   d.z + r[2]*sq[0][0]*DROP_W + u[2]*sq[0][1]*DROP_H);
        glVertex3f(d.x + r[0]*sq[1][0]*DROP_W + u[0]*sq[1][1]*DROP_H,
                   d.y + r[1]*sq[1][0]*DROP_W + u[1]*sq[1][1]*DROP_H,
                   d.z + r[2]*sq[1][0]*DROP_W + u[2]*sq[1][1]*DROP_H);
        glVertex3f(d.x + r[0]*sq[3][0]*DROP_W + u[0]*sq[3][1]*DROP_H,
                   d.y + r[1]*sq[3][0]*DROP_W + u[1]*sq[3][1]*DROP_H,
                   d.z + r[2]*sq[3][0]*DROP_W + u[2]*sq[3][1]*DROP_H);
        glVertex3f(d.x + r[0]*sq[2][0]*DROP_W + u[0]*sq[2][1]*DROP_H,
                   d.y + r[1]*sq[2][0]*DROP_W + u[1]*sq[2][1]*DROP_H,
                   d.z + r[2]*sq[2][0]*DROP_W + u[2]*sq[2][1]*DROP_H);
    glEnd();
}


static void renderBitmapString(float x, float y,
                                void* font, const char* str)
{
    glRasterPos2f(x, y);
    for (const char *c = str; *c; ++c)
        glutBitmapCharacter(font, *c);
}

static void drawHUD()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    char buf[128];
    float lineH = 18.0f;
    float startY = WINDOW_H - 20.0f;
    void* font = GLUT_BITMAP_8_BY_13;

    glColor3f(0.2f, 1.0f, 0.3f);

    snprintf(buf, sizeof(buf), "Rain Billboard");
    renderBitmapString(10, startY, font, buf);
    snprintf(buf, sizeof(buf), "Gotas: %d", NUM_DROPS);
    renderBitmapString(10, startY - lineH, font, buf);
    snprintf(buf, sizeof(buf), "FPS: %.1f  ms/frame: %.2f", fps, msFrame);
    renderBitmapString(10, startY - 2*lineH, font, buf);

    glColor3f(0.9f, 0.9f, 0.6f);
    snprintf(buf, sizeof(buf), "WASD: mover | Q/E: bajar/subir | Flechas: girar");
    renderBitmapString(10, 10, font, buf);

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

static void getCameraDir(float dir[3])
{
    float yr = yaw   * (float)(M_PI) / 180.0f;
    float pr = pitch * (float)(M_PI) / 180.0f;
    dir[0] = cosf(pr) * sinf(yr);
    dir[1] = sinf(pr);
    dir[2] = cosf(pr) * cosf(yr);
}

static void updateCamera(float dt)
{
    float dir[3];
    getCameraDir(dir);

    float yr = yaw * (float)(M_PI) / 180.0f;
    float right[3] = { cosf(yr), 0.0f, -sinf(yr) };
    
    float forwardXZ[3] = { sinf(yr), 0.0f, cosf(yr) };

    float sp = moveSpeed * dt;
    if (keys['w'] || keys['W']) {
        camX += forwardXZ[0]*sp; camZ += forwardXZ[2]*sp;
    }
    if (keys['s'] || keys['S']) {
        camX -= forwardXZ[0]*sp; camZ -= forwardXZ[2]*sp;
    }
    if (keys['a'] || keys['A']) {
        camX -= right[0]*sp; camZ -= right[2]*sp;
    }
    if (keys['d'] || keys['D']) {
        camX += right[0]*sp; camZ += right[2]*sp;
    }
    if (keys['q'] || keys['Q']) camY -= sp;
    if (keys['e'] || keys['E']) camY += sp;

    if (camY < 0.5f) camY = 0.5f;
    if (camY > SKY_Y - 0.5f) camY = SKY_Y - 0.5f;
}


static void updateDrops(float dt)
{
    float fall = DROP_SPEED * dt;
    for (auto &d : drops) {
        if (d.isSplashing) {
            d.splashTimer -= dt;
            if (d.splashTimer <= 0.0f) {
                respawnDrop(d);
            }
        } else {
            d.y -= fall;
            if (d.y < FLOOR_Y) {
                d.y = FLOOR_Y;
                d.isSplashing = true;
                d.splashTimer = 0.15f; 
            }
        }
    }
}

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float dir[3];
    getCameraDir(dir);
    gluLookAt(camX, camY, camZ,
              camX + dir[0], camY + dir[1], camZ + dir[2],
              0.0f, 1.0f, 0.0f);

    drawSky();
    drawFloor();

    float vm[16];
    getViewMatrix(vm);
    float cRight[3], cUp[3];
    getCameraRightUp(vm, cRight, cUp);
    normalize3(cRight);
    normalize3(cUp);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.7f, 0.85f, 1.0f, 0.82f);

    for (const auto &d : drops) {
        drawDrop(d, cRight, cUp);
    }

    glDisable(GL_BLEND);

    drawHUD();

    glutSwapBuffers();
}

static void reshape(int w, int h)
{
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0f, (float)w/h, 0.1f, 200.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void idle()
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f;
    lastTime = now;

    if (dt > 0.1f) dt = 0.1f;

    totalTime += dt;
    frames++;

    static float fpsTimer = 0.0f;
    static int   fpsCnt   = 0;
    fpsTimer += dt;
    fpsCnt++;
    if (fpsTimer >= 0.5f) {
        fps     = fpsCnt / fpsTimer;
        msFrame = fpsTimer / fpsCnt * 1000.0f;
        fpsTimer = 0.0f;
        fpsCnt   = 0;
    }

    updateCamera(dt);
    updateDrops(dt);

    glutPostRedisplay();
}

static void keyDown(unsigned char k, int, int)
{
    keys[k] = true;
    if (k == 27) exit(0);   
}

static void keyUp(unsigned char k, int, int)
{
    keys[k] = false;
}

static void specialDown(int k, int, int)
{
    float turnSpeed = 2.5f;
    if (k == GLUT_KEY_LEFT)  yaw   -= turnSpeed;
    if (k == GLUT_KEY_RIGHT) yaw   += turnSpeed;
    if (k == GLUT_KEY_UP)    pitch  = fminf(pitch + turnSpeed,  89.0f);
    if (k == GLUT_KEY_DOWN)  pitch  = fmaxf(pitch - turnSpeed, -89.0f);
}

static void mouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            isDragging = true;
            lastMouseX = x;
            lastMouseY = y;
        } else {
            isDragging = false;
        }
    }
}

static void mouseMotion(int x, int y)
{
    if (isDragging) {
        float dx = (float)(x - lastMouseX) * 0.2f; 
        float dy = (float)(y - lastMouseY) * 0.2f; 

        yaw   -= dx; 
        pitch -= dy; 

        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        lastMouseX = x;
        lastMouseY = y;
    }
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Lluvia con Billboards 3D");

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.07f, 0.18f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);

    lastTime = glutGet(GLUT_ELAPSED_TIME);
    initDrops();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0f, (float)WINDOW_W/WINDOW_H, 0.1f, 200.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glutMainLoop();
    return 0;
}
