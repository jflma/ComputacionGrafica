#include <GL/glut.h>
#include <cmath>
#include <iostream>

struct Planeta {
    float distancia;
    float radio;
    float velocidad;
    float angulo;
    float r, g, b;
    float x, z;   
};

Planeta planetas[8] = {
    {2.0f, 0.2f,  0.040f, 0.0f, 0.6f, 0.6f, 0.6f, 0, 0},
    {3.0f, 0.3f,  0.030f, 0.0f, 0.9f, 0.7f, 0.2f, 0, 0}, 
    {4.5f, 0.35f, 0.020f, 0.0f, 0.2f, 0.3f, 0.9f, 0, 0}, 
    {5.8f, 0.25f, 0.015f, 0.0f, 0.8f, 0.3f, 0.1f, 0, 0},
    {9.0f, 0.8f,  0.008f, 0.0f, 0.8f, 0.6f, 0.4f, 0, 0},
    {12.0f, 0.7f, 0.006f, 0.0f, 0.9f, 0.8f, 0.6f, 0, 0},
    {14.5f, 0.5f, 0.004f, 0.0f, 0.4f, 0.8f, 0.9f, 0, 0},
    {16.5f, 0.45f,0.003f, 0.0f, 0.1f, 0.4f, 0.8f, 0, 0} 
};

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); 
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)w / (float)h, 0.1, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float earthX = planetas[2].x;
    float earthZ = planetas[2].z;

    gluLookAt(earthX, 8.0, earthZ + 12.0, 
              earthX, 0.0, earthZ,       
              0.0, 1.0, 0.0);      

    GLfloat light_pos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.9f, 0.0f); 
    glutSolidSphere(1.2, 30, 30);
    glEnable(GL_LIGHTING);

    for (int i = 0; i < 8; i++) {
        glPushMatrix();
        glTranslatef(planetas[i].x, 0.0f, planetas[i].z);
        glColor3f(planetas[i].r, planetas[i].g, planetas[i].b);
        glutSolidSphere(planetas[i].radio, 20, 20); 
        glPopMatrix();
    }

    glutSwapBuffers();
}

void update(int value) {
    for (int i = 0; i < 8; i++) {
        planetas[i].angulo += planetas[i].velocidad;
        if (planetas[i].angulo > 2 * 3.14159f) {
            planetas[i].angulo -= 2 * 3.14159f;
        }
        planetas[i].x = planetas[i].distancia * cos(planetas[i].angulo);
        planetas[i].z = planetas[i].distancia * sin(planetas[i].angulo);
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0); 
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 700);
    glutCreateWindow("Sistema Solar - Seguimiento a la Tierra");

    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(16, update, 0);

    std::cout << "Renderizando sistema solar. Camara enfocada en la Tierra." << std::endl;

    glutMainLoop();
    return 0;
}