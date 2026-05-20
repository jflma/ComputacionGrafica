#include <GL/glut.h>
#include <iostream>

float eyeX = 0.0f, eyeY = 0.0f, eyeZ = 10.0f;
float atX = 0.0f, atY = 0.0f, atZ = 0.0f;
float upX = 0.0f, upY = 1.0f, upZ = 0.0f;

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); 
    glEnable(GL_DEPTH_TEST);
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

    gluLookAt(eyeX, eyeY, eyeZ, 
              atX,  atY,  atZ, 
              upX,  upY,  upZ);

    glColor3f(0.8f, 0.2f, 0.2f);
    glutWireTeapot(1.5); 
    
    glPushMatrix();
    glTranslatef(3.0f, 0.0f, 0.0f);
    glColor3f(0.2f, 0.2f, 0.8f);
    glutWireCube(1.0);   
    glPopMatrix();

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    float speed = 0.5f; 

    switch (key) {
        case 'a': case 'A':
            eyeX -= speed; atX -= speed; break;
        case 'd': case 'D': 
            eyeX += speed; atX += speed; break;
        case 'w': case 'W': 
            eyeY += speed; atY += speed; break;
        case 's': case 'S': 
            eyeY -= speed; atY -= speed; break;
            
        case '+': 
            eyeZ -= speed; break;
        case '-': 
            eyeZ += speed; break;
            
        case 27: 
            exit(0);
    }
    
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Camara con gluLookAt - Controles: WASD y +/-");

    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);

    std::cout << "Controles:\n[W][S] - Arriba/Abajo\n[A][D] - Izquierda/Derecha\n[+][-] - Acercar/Alejar\n";

    glutMainLoop();
    return 0;
}