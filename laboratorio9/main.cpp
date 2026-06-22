#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_SIMD
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

const float PI = 3.14159265f;

float camAngleX = 25.0f, camAngleY = -30.0f, camDist = 35.0f;
int   lastMouseX, lastMouseY;
bool  mouseDown = false;
int   lightMode = 0;
bool  sceneReady = false;

GLuint texGrass, texBrick, texTiles, texWood, texLeaf, texDoor, texWindow;

GLuint loadTexture(const char* path)
{
    int w, h, ch;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* data = stbi_load(path, &w, &h, &ch, 3);

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,     GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,     GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (data) {
        const int MAX_DIM = 512;
        int tw = w, th = h;
        if (tw > MAX_DIM) { th = th * MAX_DIM / tw; tw = MAX_DIM; }
        if (th > MAX_DIM) { tw = tw * MAX_DIM / th; th = MAX_DIM; }

        unsigned char* resized = data;
        if (tw != w || th != h) {
            resized = (unsigned char*)malloc(tw * th * 3);
            stbir_resize_uint8_linear(data, w, h, 0, resized, tw, th, 0, STBIR_RGB);
            stbi_image_free(data);
        }

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, tw, th, GL_RGB, GL_UNSIGNED_BYTE, resized);
        if (resized != data) free(resized); else stbi_image_free(data);

        FILE* log = fopen("tex_log.txt", "a");
        if (log) { fprintf(log, "OK: %s (%dx%d -> %dx%d)\n", path, w, h, tw, th); fclose(log); }
    } else {
        unsigned char fallback[3] = {180, 100, 100};
        FILE* log = fopen("tex_log.txt", "a");
        if (log) { fprintf(log, "FAIL: %s  err=%s\n", path, stbi_failure_reason()); fclose(log); }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, fallback);
    }
    return id;
}

void setMaterial(const GLfloat a[4], const GLfloat d[4],
                 const GLfloat s[4], GLfloat sh)
{
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   a);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   d);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  s);
    glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, sh);
}

void matTerrain() { GLfloat a[]={0.40f,0.40f,0.40f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.02f,0.04f,0.02f,1}; setMaterial(a,d,s,4.f); }
void matWall()    { GLfloat a[]={0.70f,0.70f,0.70f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.20f,0.10f,0.08f,1}; setMaterial(a,d,s,16.f); }
void matRoof()    { GLfloat a[]={0.35f,0.35f,0.38f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.60f,0.60f,0.65f,1}; setMaterial(a,d,s,64.f); }
void matDoor()    { GLfloat a[]={0.30f,0.20f,0.10f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.15f,0.10f,0.04f,1}; setMaterial(a,d,s,8.f); }
void matTrunk()   { GLfloat a[]={0.30f,0.20f,0.10f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.10f,0.06f,0.02f,1}; setMaterial(a,d,s,6.f); }
void matLeaves()  { GLfloat a[]={0.20f,0.35f,0.20f,1},d[]={1.0f,1.0f,1.0f,1},s[]={0.15f,0.30f,0.15f,1}; setMaterial(a,d,s,32.f); }
void matGlass()   { GLfloat a[]={0.05f,0.08f,0.12f,1},d[]={0.10f,0.18f,0.30f,1},s[]={0.90f,0.90f,1.00f,1}; setMaterial(a,d,s,128.f); }

void drawCylinder(float r, float h, int slices)
{
    float step = 2.0f * PI / slices;
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0,-1,0); glTexCoord2f(0.5f,0.5f); glVertex3f(0,0,0);
    for (int i=0;i<=slices;++i){ float a=i*step; glTexCoord2f(0.5f+0.5f*cosf(a),0.5f+0.5f*sinf(a)); glVertex3f(r*cosf(a),0,r*sinf(a)); }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0,1,0); glTexCoord2f(0.5f,0.5f); glVertex3f(0,h,0);
    for (int i=slices;i>=0;--i){ float a=i*step; glTexCoord2f(0.5f+0.5f*cosf(a),0.5f+0.5f*sinf(a)); glVertex3f(r*cosf(a),h,r*sinf(a)); }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (int i=0;i<=slices;++i){ float a=i*step,u=(float)i/slices; glNormal3f(cosf(a),0,sinf(a)); glTexCoord2f(u,0); glVertex3f(r*cosf(a),0,r*sinf(a)); glTexCoord2f(u,1); glVertex3f(r*cosf(a),h,r*sinf(a)); }
    glEnd();
}

void drawSphere(float r, int stacks, int slices)
{
    for (int i=0;i<stacks;++i){
        float phi0=PI*(-0.5f+(float)i/stacks), phi1=PI*(-0.5f+(float)(i+1)/stacks);
        float cp0=cosf(phi0),sp0=sinf(phi0),cp1=cosf(phi1),sp1=sinf(phi1);
        float v0=(float)i/stacks, v1=(float)(i+1)/stacks;
        glBegin(GL_QUAD_STRIP);
        for (int j=0;j<=slices;++j){
            float t=2.f*PI*(float)j/slices, u=(float)j/slices;
            glNormal3f(cp0*cosf(t),sp0,cp0*sinf(t)); glTexCoord2f(u,v0); glVertex3f(r*cp0*cosf(t),r*sp0,r*cp0*sinf(t));
            glNormal3f(cp1*cosf(t),sp1,cp1*sinf(t)); glTexCoord2f(u,v1); glVertex3f(r*cp1*cosf(t),r*sp1,r*cp1*sinf(t));
        }
        glEnd();
    }
}

void drawTerrain()
{
    matTerrain();
    glBindTexture(GL_TEXTURE_2D, texGrass);
    float rep=8.f;
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0);     glVertex3f(-20,0,-20);
    glTexCoord2f(rep,0);   glVertex3f( 20,0,-20);
    glTexCoord2f(rep,rep); glVertex3f( 20,0, 20);
    glTexCoord2f(0,rep);   glVertex3f(-20,0, 20);
    glEnd();
}

void drawWindowFront(float xl, float xr, float yb, float yt, float z, float nz)
{
    matWall(); glBindTexture(GL_TEXTURE_2D, texWindow);
    glBegin(GL_QUADS);
    glNormal3f(0,0,nz);
    glTexCoord2f(0,0); glVertex3f(xl, yb, z+nz*0.02f);
    glTexCoord2f(1,0); glVertex3f(xr, yb, z+nz*0.02f);
    glTexCoord2f(1,1); glVertex3f(xr, yt, z+nz*0.02f);
    glTexCoord2f(0,1); glVertex3f(xl, yt, z+nz*0.02f);
    glEnd();
}

void drawWindowSide(float zl, float zr, float yb, float yt, float x, float nx)
{
    matWall(); glBindTexture(GL_TEXTURE_2D, texWindow);
    glBegin(GL_QUADS);
    glNormal3f(nx,0,0);
    glTexCoord2f(0,0); glVertex3f(x+nx*0.02f, yb, zl);
    glTexCoord2f(1,0); glVertex3f(x+nx*0.02f, yb, zr);
    glTexCoord2f(1,1); glVertex3f(x+nx*0.02f, yt, zr);
    glTexCoord2f(0,1); glVertex3f(x+nx*0.02f, yt, zl);
    glEnd();
}

void drawHouse()
{
    float x0=-3,x1=3,y0=0,y1=4,z0=-3,z1=2;
    float yApex=y1+2.5f, xMid=(x0+x1)/2.f;
    float wW=x1-x0, hW=y1-y0, dW=z1-z0;

    matWall(); glBindTexture(GL_TEXTURE_2D, texBrick);

    glBegin(GL_QUADS); glNormal3f(0,0,1);
    glTexCoord2f(0,0);       glVertex3f(x0,y0,z1);
    glTexCoord2f(wW/2.f,0);  glVertex3f(x1,y0,z1);
    glTexCoord2f(wW/2.f,hW/2.f); glVertex3f(x1,y1,z1);
    glTexCoord2f(0,hW/2.f);  glVertex3f(x0,y1,z1);
    glEnd();

    glBegin(GL_QUADS); glNormal3f(0,0,-1);
    glTexCoord2f(0,0);       glVertex3f(x1,y0,z0);
    glTexCoord2f(wW/2.f,0);  glVertex3f(x0,y0,z0);
    glTexCoord2f(wW/2.f,hW/2.f); glVertex3f(x0,y1,z0);
    glTexCoord2f(0,hW/2.f);  glVertex3f(x1,y1,z0);
    glEnd();

    glBegin(GL_QUADS); glNormal3f(-1,0,0);
    glTexCoord2f(0,0);       glVertex3f(x0,y0,z0);
    glTexCoord2f(dW/2.f,0);  glVertex3f(x0,y0,z1);
    glTexCoord2f(dW/2.f,hW/2.f); glVertex3f(x0,y1,z1);
    glTexCoord2f(0,hW/2.f);  glVertex3f(x0,y1,z0);
    glEnd();

    glBegin(GL_QUADS); glNormal3f(1,0,0);
    glTexCoord2f(0,0);       glVertex3f(x1,y0,z1);
    glTexCoord2f(dW/2.f,0);  glVertex3f(x1,y0,z0);
    glTexCoord2f(dW/2.f,hW/2.f); glVertex3f(x1,y1,z0);
    glTexCoord2f(0,hW/2.f);  glVertex3f(x1,y1,z1);
    glEnd();

    glBegin(GL_TRIANGLES); glNormal3f(0,0,1);
    glTexCoord2f(0,0);        glVertex3f(x0,y1,z1);
    glTexCoord2f(wW/2.f,0);   glVertex3f(x1,y1,z1);
    glTexCoord2f(wW/4.f,1.25f); glVertex3f(xMid,yApex,z1);
    glEnd();

    glBegin(GL_TRIANGLES); glNormal3f(0,0,-1);
    glTexCoord2f(0,0);        glVertex3f(x1,y1,z0);
    glTexCoord2f(wW/2.f,0);   glVertex3f(x0,y1,z0);
    glTexCoord2f(wW/4.f,1.25f); glVertex3f(xMid,yApex,z0);
    glEnd();

    matRoof(); glBindTexture(GL_TEXTURE_2D, texTiles);
    float sl=sqrtf((wW/2.f)*(wW/2.f)+2.5f*2.5f), rR=sl/2.f, dR=dW/2.f;

    glBegin(GL_QUADS); glNormal3f(-0.555f,0.832f,0);
    glTexCoord2f(0,0);    glVertex3f(x0,  y1,    z0);
    glTexCoord2f(dR,0);   glVertex3f(x0,  y1,    z1);
    glTexCoord2f(dR,rR);  glVertex3f(xMid,yApex, z1);
    glTexCoord2f(0,rR);   glVertex3f(xMid,yApex, z0);
    glEnd();

    glBegin(GL_QUADS); glNormal3f(0.555f,0.832f,0);
    glTexCoord2f(0,0);    glVertex3f(x1,  y1,    z1);
    glTexCoord2f(dR,0);   glVertex3f(x1,  y1,    z0);
    glTexCoord2f(dR,rR);  glVertex3f(xMid,yApex, z0);
    glTexCoord2f(0,rR);   glVertex3f(xMid,yApex, z1);
    glEnd();

    matDoor(); glBindTexture(GL_TEXTURE_2D, texDoor);
    glBegin(GL_QUADS); glNormal3f(0,0,1);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.6f, 0.f, z1+0.02f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.6f, 0.f, z1+0.02f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.6f, 2.f, z1+0.02f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.6f, 2.f, z1+0.02f);
    glEnd();

    drawWindowFront(-2.4f,-1.2f, 2.3f,3.5f, z1+0.01f,  1.f);
    drawWindowFront( 1.2f, 2.4f, 2.3f,3.5f, z1+0.01f,  1.f);
    drawWindowFront(-1.0f, 1.0f, 2.0f,3.2f, z0-0.01f, -1.f);

    drawWindowSide(-1.8f,-0.4f, 2.3f,3.5f, x0-0.01f, -1.f);
    drawWindowSide(-1.8f,-0.4f, 2.3f,3.5f, x1+0.01f,  1.f);
}

void drawTree(float x, float z)
{
    glPushMatrix();
    glTranslatef(x, 0.f, z);
    matTrunk(); glBindTexture(GL_TEXTURE_2D, texWood);
    drawCylinder(0.4f,3.f,20);
    glPushMatrix();
    glTranslatef(0.f,4.5f,0.f);
    matLeaves(); glBindTexture(GL_TEXTURE_2D, texLeaf);
    drawSphere(2.f,16,24);
    glPopMatrix();
    glPopMatrix();
}

void setupLighting()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glDisable(GL_COLOR_MATERIAL);

    GLfloat globalAmb[] = {0.55f, 0.55f, 0.52f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, 0);

    GLfloat lA[]={0.50f,0.50f,0.48f,1}, lD[]={0.85f,0.83f,0.75f,1}, lS[]={1.f,0.98f,0.90f,1};
    glLightfv(GL_LIGHT0,GL_AMBIENT, lA);
    glLightfv(GL_LIGHT0,GL_DIFFUSE, lD);
    glLightfv(GL_LIGHT0,GL_SPECULAR,lS);

    if (lightMode==0) {
        GLfloat p[]={1.0f, 4.0f, 2.0f, 0.0f};
        glLightfv(GL_LIGHT0,GL_POSITION,p);
        glLightf(GL_LIGHT0,GL_CONSTANT_ATTENUATION,1.f);
        glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,0.f);
        glLightf(GL_LIGHT0,GL_QUADRATIC_ATTENUATION,0.f);
    } else {
        GLfloat p[]={5.f,15.f,5.f,1.f};
        glLightfv(GL_LIGHT0,GL_POSITION,p);
        glLightf(GL_LIGHT0,GL_CONSTANT_ATTENUATION,1.f);
        glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,0.02f);
        glLightf(GL_LIGHT0,GL_QUADRATIC_ATTENUATION,0.002f);
    }
}

void loadTextures()
{
    remove("tex_log.txt");
    texGrass = loadTexture("grass.jpg");
    texBrick = loadTexture("brick2.jpg");
    texTiles = loadTexture("tiles.jpg");
    texWood  = loadTexture("wood.jpg");
    texLeaf  = loadTexture("leaf.jpg");
    texDoor  = loadTexture("door.jpg");
    texWindow= loadTexture("window.jpg");
}

void display()
{
    if (!sceneReady) {
        loadTextures();
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        sceneReady = true;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    float cx=camDist*sinf(camAngleY*PI/180.f)*cosf(camAngleX*PI/180.f);
    float cy=camDist*sinf(camAngleX*PI/180.f);
    float cz=camDist*cosf(camAngleY*PI/180.f)*cosf(camAngleX*PI/180.f);
    gluLookAt(cx,cy,cz, 0,2,0, 0,1,0);
    setupLighting();
    glEnable(GL_TEXTURE_2D);
    drawTerrain();
    drawHouse();
    drawTree(8.f, 2.f);
    drawTree(-7.f, 4.f);
    drawTree(-6.f, -8.f);
    drawTree(11.f, -6.f); 
    glDisable(GL_TEXTURE_2D);
    glutSwapBuffers();
}

void reshape(int w, int h)
{
    if (h==0) h=1;
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0,(double)w/h,0.5,200.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int)
{
    if (key==27||key=='q') exit(0);
    if (key=='+') camDist-=1.5f;
    if (key=='-') camDist+=1.5f;
    if (camDist<5.f)  camDist=5.f;
    if (camDist>80.f) camDist=80.f;
    if (key=='l'||key=='L') lightMode=(lightMode==0)?1:0;
    glutPostRedisplay();
}

void mouseButton(int btn, int state, int x, int y)
{
    if (btn==GLUT_LEFT_BUTTON){ mouseDown=(state==GLUT_DOWN); lastMouseX=x; lastMouseY=y; }
    if (btn==3){ camDist-=1.5f; glutPostRedisplay(); }
    if (btn==4){ camDist+=1.5f; glutPostRedisplay(); }
}

void mouseMotion(int x, int y)
{
    if (!mouseDown) return;
    camAngleY+=(x-lastMouseX)*0.4f;
    camAngleX+=(y-lastMouseY)*0.4f;
    if (camAngleX> 89.f) camAngleX= 89.f;
    if (camAngleX<-10.f) camAngleX=-10.f;
    lastMouseX=x; lastMouseY=y;
    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(900,600);
    glutCreateWindow("Escena 3D - Materiales, Iluminacion y Texturas");

    glShadeModel(GL_SMOOTH);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT,GL_NICEST);
    glClearColor(0.53f,0.81f,0.98f,1.f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);

    glutMainLoop();
    return 0;
}