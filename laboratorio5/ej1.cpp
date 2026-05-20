#include <GL/glut.h>
#include <iostream>

bool usePerspective = true;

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
        float size = 3.0f;
        glOrtho(-size * aspect, size * aspect, -size, size, 0.1, 100.0);
    }

    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    gluLookAt(5.0, 5.0, 5.0,   
              0.0, 0.0, 0.0,  
              0.0, 1.0, 0.0);  

    glBegin(GL_LINES);
        glColor3f(1.0, 0.0, 0.0); glVertex3f(0,0,0); glVertex3f(3,0,0);
        glColor3f(0.0, 1.0, 0.0); glVertex3f(0,0,0); glVertex3f(0,3,0);
        glColor3f(0.0, 0.0, 1.0); glVertex3f(0,0,0); glVertex3f(0,0,3);
    glEnd();

    glColor3f(0.0f, 0.8f, 1.0f);
    glutWireTeapot(1.5);

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'p':
        case 'P':
            usePerspective = true;
            std::cout << "Modo: gluPerspective()" << std::endl;
            break;
        case 'o':
        case 'O':
            usePerspective = false;
            std::cout << "Modo: glOrtho()" << std::endl;
            break;
        case 27: 
            exit(0);
            break;
    }
    reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Comparacion: glOrtho vs gluPerspective (Presiona P u O)");

    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);

    std::cout << "Controles:\n[P] - Perspectiva\n[O] - Ortografica\n[ESC] - Salir\n";

    glutMainLoop();
    return 0;
}