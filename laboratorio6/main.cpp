#include <GL/glut.h>
#include <vector>
#include <iostream>

enum ModoEdicion {
    MODO_PUNTO,
    MODO_LINEA,
    MODO_SELECCION,
    MODO_TRANSFORMACION
};

struct Punto {
    float x, y;
};

struct ObjetoGrafico {
    ModoEdicion tipo;
    Punto p1, p2;
    float r, g, b;
};

std::vector<ObjetoGrafico> objetos;
ModoEdicion modoActual = MODO_PUNTO;
bool esperandoSegundoPunto = false;
Punto puntoInicio;

int anchoVentana = 800;
int altoVentana = 600;

void dibujarLienzo() {
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(5.0f);
    
    for (const auto& obj : objetos) {
        glColor3f(obj.r, obj.g, obj.b);
        
        if (obj.tipo == MODO_PUNTO) {
            glBegin(GL_POINTS);
            glVertex2f(obj.p1.x, obj.p1.y);
            glEnd();
        } 
        else if (obj.tipo == MODO_LINEA) {
            glBegin(GL_LINES);
            glVertex2f(obj.p1.x, obj.p1.y);
            glVertex2f(obj.p2.x, obj.p2.y);
            glEnd();
        }
    }

    if (esperandoSegundoPunto && modoActual == MODO_LINEA) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_POINTS);
        glVertex2f(puntoInicio.x, puntoInicio.y);
        glEnd();
    }

    glutSwapBuffers();
}

void manejarTeclado(unsigned char key, int x, int y) {
    switch (key) {
        case 'p': case 'P':
            modoActual = MODO_PUNTO;
            esperandoSegundoPunto = false;
            std::cout << "Modo: Punto" << std::endl;
            break;
        case 'l': case 'L':
            modoActual = MODO_LINEA;
            esperandoSegundoPunto = false;
            std::cout << "Modo: Linea" << std::endl;
            break;
        case 's': case 'S':
            modoActual = MODO_SELECCION;
            esperandoSegundoPunto = false;
            std::cout << "Modo: Seleccion" << std::endl;
            break;
    }
    glutPostRedisplay();
}

void manejarMouse(int button, int state, int x, int y) {
    float mouseX = (float)x;
    float mouseY = (float)(altoVentana - y); 

    if (button == GLUT_LEFT_BUTTON) {
        if (modoActual == MODO_PUNTO) {
            if (state == GLUT_DOWN) {
                ObjetoGrafico nuevoPunto;
                nuevoPunto.tipo = MODO_PUNTO;
                nuevoPunto.p1 = {mouseX, mouseY};
                nuevoPunto.r = 0.0f; nuevoPunto.g = 0.0f; nuevoPunto.b = 0.0f;
                
                objetos.push_back(nuevoPunto);
                glutPostRedisplay();
            }
        } 
        else if (modoActual == MODO_LINEA) {
            if (state == GLUT_DOWN) {
                if (!esperandoSegundoPunto) {
                    puntoInicio = {mouseX, mouseY};
                    esperandoSegundoPunto = true;
                    glutPostRedisplay();
                } else {
                    ObjetoGrafico nuevaLinea;
                    nuevaLinea.tipo = MODO_LINEA;
                    nuevaLinea.p1 = puntoInicio;
                    nuevaLinea.p2 = {mouseX, mouseY};
                    nuevaLinea.r = 0.0f; nuevaLinea.g = 0.0f; nuevaLinea.b = 0.0f;
                    
                    objetos.push_back(nuevaLinea);
                    esperandoSegundoPunto = false;
                    glutPostRedisplay();
                }
            }
        }
    }
}

void redimensionar(int w, int h) {
    anchoVentana = w;
    altoVentana = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, w, 0.0, h);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(anchoVentana, altoVentana);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Editor Grafico 2D - Interaccion de Primitivas");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glutDisplayFunc(dibujarLienzo);
    glutReshapeFunc(redimensionar);
    glutKeyboardFunc(manejarTeclado);
    glutMouseFunc(manejarMouse);

    std::cout << "Editor Activo.\nControles de Modo:\n P: Herramienta Punto\n L: Herramienta Linea\n S: Modo Seleccion\n";

    glutMainLoop();
    return 0;
}