#include <GL/glut.h>
#include <iostream>

bool usePerspective = false; 

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); 
    glEnable(GL_DEPTH_TEST);
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (usePerspective) {
        gluPerspective(45.0, aspect, 0.1, 100.0);
    } else {
        float size = 5.0f;
        glOrtho(-size * aspect, size * aspect, -size, size, 0.1, 100.0);
    }

    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    gluLookAt(0.0, 4.0, 12.0,  
              0.0, 0.0, 0.0,   
              0.0, 1.0, 0.0);  

    glPushMatrix();
    glTranslatef(-3.5f, 0.0f, 3.0f); 
    glColor3f(1.0f, 0.0f, 0.0f);
    glutWireCube(2.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    glColor3f(0.0f, 0.6f, 0.0f); 
    glutWireSphere(1.2, 20, 20); 
    glPopMatrix();

    glPushMatrix();
    glTranslatef(3.5f, 0.0f, -3.0f);
    glColor3f(0.0f, 0.0f, 1.0f); 
    glutWireTorus(0.4, 1.2, 15, 30); 
    glPopMatrix();

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'p':
        case 'P':
            usePerspective = true;
            std::cout << "Cambio a: gluPerspective()" << std::endl;
            break;
        case 'o':
        case 'O':
            usePerspective = false;
            std::cout << "Cambio a: glOrtho()" << std::endl;
            break;
        case 27:
            exit(0);
    }
    reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Ortografica vs Perspectiva");

    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);

    std::cout << "Presiona [P] para Perspectiva o [O] para Ortografica.\n";

    glutMainLoop();
    return 0;
}