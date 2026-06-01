#include <GL/glut.h>
#include <vector>
#include <iostream>
using namespace std;

enum ModoEdicion {
    MODO_PUNTO,
    MODO_LINEA,
    MODO_POLILINEA,
    MODO_POLIGONO,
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
    vector<Punto> vertices;
};

vector<ObjetoGrafico> objetos;
ModoEdicion modoActual = MODO_PUNTO;
bool esperandoSegundoPunto = false;
Punto puntoInicio;
bool dibujandoPolilinea = false;
Punto ultimoPuntoPolilinea;
bool dibujandoPoligono = false;
vector<Punto> verticesPoligono;

int anchoVentana = 800;
int altoVentana = 600;

void dibujarLienzo() {
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(3.0f);
    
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
        else if (obj.tipo == MODO_POLIGONO) {
            glBegin(GL_LINE_LOOP);
            for (const auto& p : obj.vertices) {
                glVertex2f(p.x, p.y);
            }
            glEnd();
        }
    }

    if (esperandoSegundoPunto && modoActual == MODO_LINEA) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_POINTS);
        glVertex2f(puntoInicio.x, puntoInicio.y);
        glEnd();
    }

    if (dibujandoPolilinea && modoActual == MODO_POLILINEA) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_POINTS);
        glVertex2f(ultimoPuntoPolilinea.x, ultimoPuntoPolilinea.y);
        glEnd();
    }

    if (dibujandoPoligono && modoActual == MODO_POLIGONO) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(GL_LINE_STRIP);
        for (const auto& p : verticesPoligono) {
            glVertex2f(p.x, p.y);
        }
        glEnd();
        glBegin(GL_POINTS);
        for (const auto& p : verticesPoligono) {
            glVertex2f(p.x, p.y);
        }
        glEnd();
    }

    glutSwapBuffers();
}

void manejarTeclado(unsigned char key, int x, int y) {
    switch (key) {
        case 'p': case 'P':
            modoActual = MODO_PUNTO;
            esperandoSegundoPunto = false;
            dibujandoPolilinea = false;
            dibujandoPoligono = false;
            verticesPoligono.clear();
            cout << "Modo: Punto" << endl;
            break;
        case 'l': case 'L':
            modoActual = MODO_LINEA;
            esperandoSegundoPunto = false;
            dibujandoPolilinea = false;
            dibujandoPoligono = false;
            verticesPoligono.clear();
            cout << "Modo: Linea" << endl;
            break;
        case 'o': case 'O':
            modoActual = MODO_POLILINEA;
            esperandoSegundoPunto = false;
            dibujandoPolilinea = false;
            dibujandoPoligono = false;
            verticesPoligono.clear();
            cout << "Modo: Polilinea" << endl;
            break;
        case 'g': case 'G':
            modoActual = MODO_POLIGONO;
            esperandoSegundoPunto = false;
            dibujandoPolilinea = false;
            dibujandoPoligono = false;
            verticesPoligono.clear();
            cout << "Modo: Poligono" << endl;
            break;
        case 's': case 'S':
            modoActual = MODO_SELECCION;
            esperandoSegundoPunto = false;
            dibujandoPolilinea = false;
            dibujandoPoligono = false;
            verticesPoligono.clear();
            cout << "Modo: Seleccion" << endl;
            break;
        case 27: //ESC
            if (modoActual == MODO_POLILINEA) {
                dibujandoPolilinea = false;
                cout << "Polilinea terminada" << endl;
            } else if (modoActual == MODO_POLIGONO && dibujandoPoligono) {
                if (verticesPoligono.size() >= 3) {
                    ObjetoGrafico nuevoPoligono;
                    nuevoPoligono.tipo = MODO_POLIGONO;
                    nuevoPoligono.vertices = verticesPoligono;
                    nuevoPoligono.r = 0.0f; nuevoPoligono.g = 0.0f; nuevoPoligono.b = 0.0f;
                    objetos.push_back(nuevoPoligono);
                    cout << "Poligono terminado" << endl;
                } else {
                    cout << "Poligono cancelado (se necesitan al menos 3 puntos)" << endl;
                }
                dibujandoPoligono = false;
                verticesPoligono.clear();
            }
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
        else if (modoActual == MODO_POLILINEA) {
            if (state == GLUT_DOWN) {
                if (!dibujandoPolilinea) {
                    ultimoPuntoPolilinea = {mouseX, mouseY};
                    dibujandoPolilinea = true;
                    glutPostRedisplay();
                } else {
                    ObjetoGrafico nuevaLinea;
                    nuevaLinea.tipo = MODO_LINEA;
                    nuevaLinea.p1 = ultimoPuntoPolilinea;
                    nuevaLinea.p2 = {mouseX, mouseY};
                    nuevaLinea.r = 0.0f; nuevaLinea.g = 0.0f; nuevaLinea.b = 0.0f;
                    
                    objetos.push_back(nuevaLinea);
                    ultimoPuntoPolilinea = {mouseX, mouseY};
                    glutPostRedisplay();
                }
            }
        }
        else if (modoActual == MODO_POLIGONO) {
            if (state == GLUT_DOWN) {
                dibujandoPoligono = true;
                verticesPoligono.push_back({mouseX, mouseY});
                glutPostRedisplay();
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
    glutCreateWindow("Editor Grafico 2D");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glutDisplayFunc(dibujarLienzo);
    glutReshapeFunc(redimensionar);
    glutKeyboardFunc(manejarTeclado);
    glutMouseFunc(manejarMouse);

    cout << "Editor Activo.\nControles de Modo:\n P: Herramienta Punto\n L: Herramienta Linea\n O: Herramienta Polilinea (ESC para terminar)\n G: Herramienta Poligono (ESC para cerrar)\n S: Modo Seleccion\n";

    glutMainLoop();
    return 0;
}