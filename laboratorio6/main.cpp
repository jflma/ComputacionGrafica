#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include "Tipos.h"
#include "ObjetoGrafico.h"
#include "EditorApp.h"

using namespace std;

EditorApp app;

void dibujarLienzo() {
    glClear(GL_COLOR_BUFFER_BIT);
    
    for (auto obj : app.objetos) {
        obj->dibujar();
    }

    if (app.esperandoSegundoPunto && app.modoActual == MODO_LINEA) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glPointSize(5.0f);
        glBegin(GL_POINTS);
        glVertex2f(app.puntoInicioX, app.puntoInicioY);
        glEnd();
    }

    if (app.dibujandoPoly) {
        glColor3f(0.5f, 0.5f, 0.5f);
        glBegin(app.modoActual == MODO_POLIGONO ? GL_LINE_LOOP : GL_LINE_STRIP);
        for (auto &p : app.puntosPoly) glVertex2f(p.first, p.second);
        glEnd();
        
        glPointSize(5.0f);
        glBegin(GL_POINTS);
        for (auto &p : app.puntosPoly) glVertex2f(p.first, p.second);
        glEnd();
    }
    
    if (app.modoActual == MODO_SELECCION && app.arrastrando) {
        glColor3f(0.0f, 0.5f, 1.0f);
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(1, 0x00FF);
        glBegin(GL_LINE_LOOP);
        glVertex2f(app.selBoxStartX, app.selBoxStartY);
        glVertex2f(app.lastMouseX, app.selBoxStartY);
        glVertex2f(app.lastMouseX, app.lastMouseY);
        glVertex2f(app.selBoxStartX, app.lastMouseY);
        glEnd();
        glDisable(GL_LINE_STIPPLE);
    }

    // Dibujar HUD (Textos informativos en pantalla)
    glColor3f(0.0f, 0.0f, 0.0f);
    string txtModo = "Modo: ";
    switch (app.modoActual) {
        case MODO_PUNTO: txtModo += "Punto"; break;
        case MODO_LINEA: txtModo += "Linea"; break;
        case MODO_POLILINEA: txtModo += "Polilinea"; break;
        case MODO_POLIGONO: txtModo += "Poligono"; break;
        case MODO_SELECCION: txtModo += "Seleccion"; break;
        case MODO_TRANSFORMACION: 
            txtModo += "Transformacion (";
            if(app.modoTrans == TRANS_TRASLACION) txtModo += "Trasladar)";
            else if(app.modoTrans == TRANS_ROTACION) txtModo += "Rotar)";
            else txtModo += "Escalar)";
            break;
    }
    
    glRasterPos2f(10.0f, app.alto - 20.0f);
    for (char c : txtModo) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    string txtContorno = "Color Contorno: " + app.nombreColorContorno;
    glRasterPos2f(10.0f, app.alto - 40.0f);
    for (char c : txtContorno) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    
    string txtRelleno = "Color Relleno: " + app.nombreColorRelleno + (app.rellenoActivado ? " (ON)" : " (OFF)");
    glRasterPos2f(10.0f, app.alto - 60.0f);
    for (char c : txtRelleno) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glutSwapBuffers();
}

void manejarTeclado(unsigned char key, int x, int y) {
    switch (key) {
        case 'p': case 'P': app.setModo(MODO_PUNTO); break;
        case 'l': case 'L': app.setModo(MODO_LINEA); break;
        case 'o': case 'O': app.setModo(MODO_POLILINEA); break;
        case 'g': case 'G': app.setModo(MODO_POLIGONO); break;
        case 's': case 'S': app.setModo(MODO_SELECCION); break;
        case 'f': case 'F': 
            app.rellenoActivado = !app.rellenoActivado;
            for (auto obj : app.objetos) if (obj->seleccionado) obj->conRelleno = app.rellenoActivado;
            break;
        case 't': case 'T': app.setModoTrans(TRANS_TRASLACION); break;
        case 'r': case 'R': app.setModoTrans(TRANS_ROTACION); break;
        case 'e': case 'E': app.setModoTrans(TRANS_ESCALAMIENTO); break;
        case 27:
            if (app.modoActual == MODO_POLILINEA || app.modoActual == MODO_POLIGONO) {
                if (app.dibujandoPoly) {
                    if (app.puntosPoly.size() >= (app.modoActual == MODO_POLIGONO ? 3 : 2)) {
                        FiguraMultiVertice* fig = new FiguraMultiVertice(app.modoActual == MODO_POLIGONO);
                        fig->vertices = app.puntosPoly;
                        fig->colorContorno = app.colorActualContorno;
                        fig->colorRelleno = app.colorActualRelleno;
                        fig->conRelleno = app.rellenoActivado;
                        app.objetos.push_back(fig);
                    } else {
                        cout << "Puntos insuficientes para la figura." << endl;
                    }
                    app.resetDrawState();
                }
            } else if (app.modoActual == MODO_SELECCION || app.modoActual == MODO_TRANSFORMACION) {
                app.deseleccionarTodo();
            }
            break;
    }
    glutPostRedisplay();
}

void manejarMouse(int button, int state, int x, int y) {
    float mouseX = (float)x;
    float mouseY = (float)(app.alto - y); 

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            if (app.modoActual == MODO_PUNTO) {
                PuntoGrafico* p = new PuntoGrafico(mouseX, mouseY);
                p->colorContorno = app.colorActualContorno;
                app.objetos.push_back(p);
            } 
            else if (app.modoActual == MODO_LINEA) {
                if (!app.esperandoSegundoPunto) {
                    app.puntoInicioX = mouseX; app.puntoInicioY = mouseY;
                    app.esperandoSegundoPunto = true;
                } else {
                    LineaGrafica* l = new LineaGrafica(app.puntoInicioX, app.puntoInicioY, mouseX, mouseY);
                    l->colorContorno = app.colorActualContorno;
                    app.objetos.push_back(l);
                    app.esperandoSegundoPunto = false;
                }
            }
            else if (app.modoActual == MODO_POLILINEA || app.modoActual == MODO_POLIGONO) {
                app.dibujandoPoly = true;
                app.puntosPoly.push_back({mouseX, mouseY});
            }
            else if (app.modoActual == MODO_SELECCION) {
                app.arrastrando = true;
                app.selBoxStartX = app.lastMouseX = mouseX;
                app.selBoxStartY = app.lastMouseY = mouseY;
            }
            else if (app.modoActual == MODO_TRANSFORMACION) {
                bool clickedOnSelected = false;
                for (auto obj : app.objetos) {
                    if (obj->seleccionado && obj->contiene(mouseX, mouseY)) {
                        clickedOnSelected = true;
                        break;
                    }
                }
                
                if (clickedOnSelected) {
                    app.arrastrando = true;
                    app.lastMouseX = mouseX;
                    app.lastMouseY = mouseY;
                } else {
                    app.seleccionarObjetoSingular(mouseX, mouseY);
                    bool anySelected = false;
                    for (auto obj : app.objetos) if (obj->seleccionado) anySelected = true;
                    
                    if (anySelected) {
                        app.arrastrando = true;
                        app.lastMouseX = mouseX;
                        app.lastMouseY = mouseY;
                    }
                }
            }
        } else if (state == GLUT_UP) {
            if (app.modoActual == MODO_SELECCION && app.arrastrando) {
                if (abs(mouseX - app.selBoxStartX) < 3 && abs(mouseY - app.selBoxStartY) < 3) {
                    app.seleccionarObjetoSingular(mouseX, mouseY);
                } else {
                    app.seleccionarObjetosCaja(app.selBoxStartX, app.selBoxStartY, mouseX, mouseY);
                }
            }
            app.arrastrando = false;
        }
    }
    glutPostRedisplay();
}

void manejarMotion(int x, int y) {
    float mouseX = (float)x;
    float mouseY = (float)(app.alto - y);
    
    if (app.arrastrando) {
        if (app.modoActual == MODO_SELECCION) {
            app.lastMouseX = mouseX;
            app.lastMouseY = mouseY;
            glutPostRedisplay();
        } else if (app.modoActual == MODO_TRANSFORMACION) {
            float dx = mouseX - app.lastMouseX;
            float dy = mouseY - app.lastMouseY;
            
            float cx = 0, cy = 0;
            int selCount = 0;
            for (auto obj : app.objetos) {
                if (obj->seleccionado) {
                    float ocx, ocy;
                    obj->obtenerCentro(ocx, ocy);
                    cx += ocx; cy += ocy;
                    selCount++;
                }
            }
            
            if (selCount > 0) {
                cx /= selCount; cy /= selCount;
                
                for (auto obj : app.objetos) {
                    if (obj->seleccionado) {
                        if (app.modoTrans == TRANS_TRASLACION) {
                            obj->trasladar(dx, dy);
                        } else if (app.modoTrans == TRANS_ROTACION) {
                            obj->rotar(cx, cy, dx * 0.02f);
                        } else if (app.modoTrans == TRANS_ESCALAMIENTO) {
                            float scaleX = 1.0f + dx * 0.01f;
                            float scaleY = 1.0f + dy * 0.01f;
                            obj->escalar(cx, cy, scaleX, scaleY);
                        }
                    }
                }
            }
            
            app.lastMouseX = mouseX;
            app.lastMouseY = mouseY;
            glutPostRedisplay();
        }
    }
}

void asignarColor(int index, ColorRGB &colorOut, string &nombreOut) {
    switch (index) {
        case 0: colorOut = {0,0,0}; nombreOut = "Negro"; break;
        case 1: colorOut = {1,1,1}; nombreOut = "Blanco"; break;
        case 2: colorOut = {0.5,0.5,0.5}; nombreOut = "Gris"; break;
        case 3: colorOut = {1,0,0}; nombreOut = "Rojo"; break;
        case 4: colorOut = {0,1,0}; nombreOut = "Verde"; break;
        case 5: colorOut = {0,0,1}; nombreOut = "Azul"; break;
        case 6: colorOut = {1,1,0}; nombreOut = "Amarillo"; break;
        case 7: colorOut = {0,1,1}; nombreOut = "Cian"; break;
        case 8: colorOut = {1,0,1}; nombreOut = "Magenta"; break;
        case 9: colorOut = {1,0.5,0}; nombreOut = "Naranja"; break;
    }
}

void manejarMenu(int opcion) {
    if(opcion >= 1 && opcion <= 5) {
        app.setModo((ModoEdicion)(opcion - 1));
    } else if (opcion >= 6 && opcion <= 8) {
        app.setModoTrans((TransformacionModo)(opcion - 6));
    } else if (opcion >= 100 && opcion <= 109) {
        asignarColor(opcion - 100, app.colorActualContorno, app.nombreColorContorno);
        for (auto obj : app.objetos) if (obj->seleccionado) obj->colorContorno = app.colorActualContorno;
    } else if (opcion >= 200 && opcion <= 209) {
        asignarColor(opcion - 200, app.colorActualRelleno, app.nombreColorRelleno);
        for (auto obj : app.objetos) if (obj->seleccionado) obj->colorRelleno = app.colorActualRelleno;
    } else if (opcion == 30 || opcion == 31) {
        app.rellenoActivado = (opcion == 30);
        for (auto obj : app.objetos) if (obj->seleccionado) obj->conRelleno = app.rellenoActivado;
    }
    glutPostRedisplay();
}

void redimensionar(int w, int h) {
    app.ancho = w;
    app.alto = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, w, 0.0, h);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(app.ancho, app.alto);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Editor Grafico 2D");

    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

    glutDisplayFunc(dibujarLienzo);
    glutReshapeFunc(redimensionar);
    glutKeyboardFunc(manejarTeclado);
    glutMouseFunc(manejarMouse);
    glutMotionFunc(manejarMotion);

    int menuHerramientas = glutCreateMenu(manejarMenu);
    glutAddMenuEntry("Punto (P)", 1);
    glutAddMenuEntry("Linea (L)", 2);
    glutAddMenuEntry("Polilinea (O)", 3);
    glutAddMenuEntry("Poligono (G)", 4);
    glutAddMenuEntry("Seleccion (S)", 5);
    
    int menuTrans = glutCreateMenu(manejarMenu);
    glutAddMenuEntry("Trasladar (T)", 6);
    glutAddMenuEntry("Rotar (R)", 7);
    glutAddMenuEntry("Escalar (E)", 8);

    int menuContorno = glutCreateMenu(manejarMenu);
    glutAddMenuEntry("Negro", 100);
    glutAddMenuEntry("Blanco", 101);
    glutAddMenuEntry("Gris", 102);
    glutAddMenuEntry("Rojo", 103);
    glutAddMenuEntry("Verde", 104);
    glutAddMenuEntry("Azul", 105);
    glutAddMenuEntry("Amarillo", 106);
    glutAddMenuEntry("Cian", 107);
    glutAddMenuEntry("Magenta", 108);
    glutAddMenuEntry("Naranja", 109);

    int menuRelleno = glutCreateMenu(manejarMenu);
    glutAddMenuEntry("Negro", 200);
    glutAddMenuEntry("Blanco", 201);
    glutAddMenuEntry("Gris", 202);
    glutAddMenuEntry("Rojo", 203);
    glutAddMenuEntry("Verde", 204);
    glutAddMenuEntry("Azul", 205);
    glutAddMenuEntry("Amarillo", 206);
    glutAddMenuEntry("Cian", 207);
    glutAddMenuEntry("Magenta", 208);
    glutAddMenuEntry("Naranja", 209);

    glutCreateMenu(manejarMenu);
    glutAddSubMenu("Herramientas", menuHerramientas);
    glutAddSubMenu("Transformacion", menuTrans);
    glutAddSubMenu("Color Contorno", menuContorno);
    glutAddSubMenu("Color Relleno", menuRelleno);
    glutAddMenuEntry("Activar Relleno", 30);
    glutAddMenuEntry("Desactivar Relleno", 31);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    cout << endl;
    cout << "Usa el Clic Derecho para abrir el menu de opciones.\n";
    cout << "Para transformar (T: Trasladar, R: Rotar, E: Escalar): Arrastra el mouse sobre los objetos seleccionados.\n";
    cout << "Para seleccionar varios objetos: Usa la tecla S y arrastra una caja de seleccion sobre ellos.\n";
    cout << "Presiona ESC para cancelar seleccion o terminar de dibujar.\n";
    
    app.imprimirModo();

    glutMainLoop();
    return 0;
}