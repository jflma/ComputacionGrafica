#include <GL/freeglut.h>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>

#include "Types.h"
#include "Object3D.h"
#include "SceneManager.h"

SceneManager scene;
float cameraAngleX = 20.0f;
float cameraAngleY = -30.0f;
float cameraDistance = 20.0f;
Vector3 cameraTarget = {0.0f, 0.0f, 0.0f};
float cameraFov = 45.0f;
float cameraNear = 0.1f;
float cameraFar = 100.0f;

void applyCamera() {
    float radX = cameraAngleX * M_PI / 180.0f;
    float radY = cameraAngleY * M_PI / 180.0f;
    
    float camX = cameraTarget.x - cameraDistance * cos(radX) * sin(radY);
    float camY = cameraTarget.y + cameraDistance * sin(radX);
    float camZ = cameraTarget.z + cameraDistance * cos(radX) * cos(radY);

    float upX = sin(radX) * sin(radY);
    float upY = cos(radX);
    float upZ = -sin(radX) * cos(radY);

    gluLookAt(camX, camY, camZ,
              cameraTarget.x, cameraTarget.y, cameraTarget.z,
              upX, upY, upZ);
}

enum class EditorState {
    IDLE,
    INPUTTING_CREATION_PARAMS,
    TRANSFORMING_SELECTED_OBJECT,
    INPUTTING_PERSPECTIVE_PARAMS,
    INPUTTING_SAVE_FILENAME,
    INPUTTING_LOAD_FILENAME
};
EditorState currentState = EditorState::IDLE;
ObjectType pendingObjectType;
int startMouseX = 0, startMouseY = 0;

int creationStep = 0;
int perspectiveStep = 0;
Vector3 pendingPos = {0.0f, 0.0f, 0.0f};
float pendingScale = 1.0f;

bool isRotatingCamera = false;
int lastCamMouseX = 0, lastCamMouseY = 0;

enum class EditAxis { X, Y, Z, ALL };
EditAxis currentEditAxis = EditAxis::ALL;
enum class TransformMode { TRANSLATE, ROTATE, SCALE };
TransformMode currentTransformMode = TransformMode::SCALE;

std::string scaleInputBuffer = "";
std::string fileInputBuffer = "";
bool isTypingScale = false;
bool isWireframe = false;
Vector3 initialTransformValue = {1.0f, 1.0f, 1.0f};

Vector3 getMouseToPlaneIntersection(int x, int y, float planeZ) {
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    applyCamera();

    GLint viewport[4];
    GLdouble modelview[16];
    GLdouble projection[16];
    
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    glPopMatrix();

    GLdouble winX = (double)x;
    GLdouble winY = (double)viewport[3] - (double)y;

    GLdouble posX1, posY1, posZ1;
    gluUnProject(winX, winY, 0.0, modelview, projection, viewport, &posX1, &posY1, &posZ1);
    
    GLdouble posX2, posY2, posZ2;
    gluUnProject(winX, winY, 1.0, modelview, projection, viewport, &posX2, &posY2, &posZ2);

    double t = (planeZ - posZ1) / (posZ2 - posZ1);
    return { (float)(posX1 + t * (posX2 - posX1)), (float)(posY1 + t * (posY2 - posY1)), (float)planeZ };
}

int pickObject(int x, int y) {
    const int BUFSIZE = 512;
    GLuint selectBuf[BUFSIZE];
    glSelectBuffer(BUFSIZE, selectBuf);
    glRenderMode(GL_SELECT);

    glInitNames();
    glPushName(0);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    gluPickMatrix((GLdouble)x, (GLdouble)(viewport[3] - y), 5.0, 5.0, viewport);
    
    float aspect = (float)viewport[2] / (float)viewport[3];
    gluPerspective(cameraFov, aspect, cameraNear, cameraFar);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    applyCamera();

    for (auto& obj : scene.objects) {
        glLoadName(obj.id);
        obj.draw(false);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glFlush();

    GLint hits = glRenderMode(GL_RENDER);
    
    int closestId = -1;
    GLuint minZ = 0xffffffff;

    for (int i = 0; i < hits; i++) {
        GLuint names = selectBuf[i * 4];
        GLuint z1 = selectBuf[i * 4 + 1];
        if (z1 < minZ && names > 0) {
            minZ = z1;
            closestId = selectBuf[i * 4 + 3];
        }
    }

    return closestId;
}


void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); 
    glEnable(GL_DEPTH_TEST);
    
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    
    GLfloat light_position[] = { 5.0f, 5.0f, 5.0f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
}

void drawGizmo() {
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(2.0f, 0.0f, 0.0f);

    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 2.0f, 0.0f);
    
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 2.0f);
    glEnd();

    glColor3f(1.0f, 0.0f, 0.0f);
    glRasterPos3f(2.2f, 0.0f, 0.0f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, 'X');

    glColor3f(0.0f, 1.0f, 0.0f);
    glRasterPos3f(0.0f, 2.2f, 0.0f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, 'Y');

    glColor3f(0.0f, 0.0f, 1.0f);
    glRasterPos3f(0.0f, 0.0f, 2.2f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, 'Z');

    glEnable(GL_LIGHTING);
}

void renderText(float x, float y, const std::string& text) {
    glRasterPos2f(x, y);
    for (char c : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }
}

void drawHUD() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    gluOrtho2D(0, w, h, 0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.0f, 0.0f, 0.0f); 

    if (currentState == EditorState::INPUTTING_PERSPECTIVE_PARAMS) {
        renderText(10, 20, "Modificando Proyeccion en Perspectiva");
        
        std::string prompt;
        if (perspectiveStep == 0) prompt = "FOV (grados, ej. 45): ";
        else if (perspectiveStep == 1) prompt = "Plano Cercano (Near, ej. 0.1): ";
        else if (perspectiveStep == 2) prompt = "Plano Lejano (Far, ej. 100): ";
        
        renderText(10, 45, prompt + scaleInputBuffer + "_");
    } else if (currentState == EditorState::INPUTTING_SAVE_FILENAME) {
        renderText(10, 20, "Guardar Escena");
        renderText(10, 45, "Ingrese nombre de archivo a crear: " + fileInputBuffer + "_");
    } else if (currentState == EditorState::INPUTTING_LOAD_FILENAME) {
        renderText(10, 20, "Cargar Escena");
        renderText(10, 45, "Ingrese nombre de archivo a cargar: " + fileInputBuffer + "_");
    } else if (currentState == EditorState::INPUTTING_CREATION_PARAMS) {
        std::string typeStr = (pendingObjectType == ObjectType::CUBE) ? "Cubo" :
                              (pendingObjectType == ObjectType::SPHERE) ? "Esfera" :
                              (pendingObjectType == ObjectType::TORUS) ? "Toro" : "Tetera";
        renderText(10, 20, "Creando nuevo objeto: " + typeStr);
        
        std::string prompt;
        if (creationStep == 0) prompt = "Posicion X (o Enter para defecto 0): ";
        else if (creationStep == 1) prompt = "Posicion Y (o Enter para defecto 0): ";
        else if (creationStep == 2) prompt = "Posicion Z (o Enter para defecto 0): ";
        else if (creationStep == 3) prompt = "Escala (o Enter para defecto 1): ";
        
        renderText(10, 45, prompt + scaleInputBuffer + "_");
    } else if (scene.selectedObjectId != -1) {
        Object3D* obj = nullptr;
        for (auto& o : scene.objects) {
            if (o.id == scene.selectedObjectId) {
                obj = &o;
                break;
            }
        }
        if (obj) {
            renderText(10, 20, "Objeto Seleccionado ID: " + std::to_string(obj->id));
            std::string modeStr = (currentTransformMode == TransformMode::TRANSLATE) ? "Traslacion" :
                                  (currentTransformMode == TransformMode::ROTATE) ? "Rotacion" : "Escala";
            renderText(10, 45, "Modo: " + modeStr + " (M=Mover, R=Rotar, S=Escalar)");
            std::string axisStr = (currentEditAxis == EditAxis::X) ? "X" :
                                  (currentEditAxis == EditAxis::Y) ? "Y" : 
                                  (currentEditAxis == EditAxis::Z) ? "Z" : "Todos (XYZ)";
            renderText(10, 70, "Eje de edicion (X, Y, Z" + std::string(currentTransformMode == TransformMode::SCALE ? ", T=Todos" : "") + "): " + axisStr);
            char valStr[150];
            if (currentTransformMode == TransformMode::TRANSLATE)
                snprintf(valStr, sizeof(valStr), "Posicion: X=%.2f, Y=%.2f, Z=%.2f", obj->position.x, obj->position.y, obj->position.z);
            else if (currentTransformMode == TransformMode::ROTATE)
                snprintf(valStr, sizeof(valStr), "Rotacion: X=%.2f, Y=%.2f, Z=%.2f", obj->rotation.x, obj->rotation.y, obj->rotation.z);
            else
                snprintf(valStr, sizeof(valStr), "Escala: X=%.2f, Y=%.2f, Z=%.2f", obj->scale.x, obj->scale.y, obj->scale.z);
            renderText(10, 95, valStr);
            renderText(10, 120, "Escriba nuevo valor y presione ENTER: " + scaleInputBuffer + (isTypingScale ? "_" : ""));
            renderText(10, 145, "O arrastre el mouse con click izquierdo para modificar.");
        }
    } else {
        renderText(10, 20, "Ningun objeto seleccionado.");
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    applyCamera();

    drawGizmo();

    if (isWireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    scene.drawAll();
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); 
    drawHUD();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(cameraFov, aspect, cameraNear, cameraFar);
    glMatrixMode(GL_MODELVIEW);
}

void menuCallback(int option) {
    switch (option) {
        case 1: pendingObjectType = ObjectType::CUBE; currentState = EditorState::INPUTTING_CREATION_PARAMS; break;
        case 2: pendingObjectType = ObjectType::SPHERE; currentState = EditorState::INPUTTING_CREATION_PARAMS; break;
        case 3: pendingObjectType = ObjectType::TORUS; currentState = EditorState::INPUTTING_CREATION_PARAMS; break;
        case 4: pendingObjectType = ObjectType::TEAPOT; currentState = EditorState::INPUTTING_CREATION_PARAMS; break;
        case 6: currentState = EditorState::INPUTTING_PERSPECTIVE_PARAMS; break;
        case 7: currentState = EditorState::INPUTTING_SAVE_FILENAME; fileInputBuffer = "escena"; break;
        case 8: currentState = EditorState::INPUTTING_LOAD_FILENAME; fileInputBuffer = "escena"; break;
        case 9: isWireframe = !isWireframe; break;
        case 10: scene.duplicateSelectedObject(); break;
        case 11: scene.deleteSelectedObject(); break;
        case 5: exit(0); break;
    }
    if (option >= 1 && option <= 4) {
        creationStep = 0;
        scaleInputBuffer = "";
    } else if (option == 6) {
        perspectiveStep = 0;
        scaleInputBuffer = "";
    }
    glutPostRedisplay();
}

void createMenu() {
    int menuId = glutCreateMenu(menuCallback);
    glutAddMenuEntry("Agregar Cubo", 1);
    glutAddMenuEntry("Agregar Esfera", 2);
    glutAddMenuEntry("Agregar Toro", 3);
    glutAddMenuEntry("Agregar Tetera", 4);
    glutAddMenuEntry("Modificar Perspectiva", 6);
    glutAddMenuEntry("Guardar Escena", 7);
    glutAddMenuEntry("Cargar Escena", 8);
    glutAddMenuEntry("----------------------", -1);
    glutAddMenuEntry("Modo Wireframe / Solido", 9);
    glutAddMenuEntry("Duplicar Objeto Sel. (Shift+D)", 10);
    glutAddMenuEntry("Eliminar Objeto Sel. (Supr)", 11);
    glutAddMenuEntry("Salir", 5);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

void reshape(int w, int h); 

void keyboard(unsigned char key, int x, int y) {
    if (currentState == EditorState::INPUTTING_SAVE_FILENAME || currentState == EditorState::INPUTTING_LOAD_FILENAME) {
        if (key >= 32 && key <= 126) {
            fileInputBuffer += key;
        } else if (key == 8 && fileInputBuffer.length() > 0) {  
            fileInputBuffer.pop_back();
        } else if (key == 13) { 
            if (!fileInputBuffer.empty()) {
                std::string fullFileName = fileInputBuffer + ".txt";
                if (currentState == EditorState::INPUTTING_SAVE_FILENAME) {
                    scene.saveScene(fullFileName);
                } else {
                    scene.loadScene(fullFileName);
                }
                currentState = EditorState::IDLE;
            }
        }
        glutPostRedisplay();
        return;
    }

    if (currentState == EditorState::INPUTTING_PERSPECTIVE_PARAMS) {
        if (key >= '0' && key <= '9' || key == '.' || key == '-') {
            scaleInputBuffer += key;
        } else if (key == 8 && scaleInputBuffer.length() > 0) {  
            scaleInputBuffer.pop_back();
        } else if (key == 13) { 
            float val = 0.0f;
            bool hasValue = false;
            if (!scaleInputBuffer.empty()) {
                try {
                    val = std::stof(scaleInputBuffer);
                    hasValue = true;
                } catch (...) {}
            }
            
            if (perspectiveStep == 0) {
                if (hasValue && val > 0.0f && val < 180.0f) cameraFov = val;
                perspectiveStep++;
            } else if (perspectiveStep == 1) {
                if (hasValue && val > 0.0f) cameraNear = val;
                perspectiveStep++;
            } else if (perspectiveStep == 2) {
                if (hasValue && val > cameraNear) cameraFar = val;
                
                int w = glutGet(GLUT_WINDOW_WIDTH);
                int h = glutGet(GLUT_WINDOW_HEIGHT);
                reshape(w, h);
                
                currentState = EditorState::IDLE;
            }
            scaleInputBuffer = "";
        }
        glutPostRedisplay();
        return;
    }

    if (currentState == EditorState::INPUTTING_CREATION_PARAMS) {
        if (key >= '0' && key <= '9' || key == '.' || key == '-') {
            scaleInputBuffer += key;
        } else if (key == 8 && scaleInputBuffer.length() > 0) {  
            scaleInputBuffer.pop_back();
        } else if (key == 13) { 
            float val = 0.0f;
            bool hasValue = false;
            if (!scaleInputBuffer.empty()) {
                try {
                    val = std::stof(scaleInputBuffer);
                    hasValue = true;
                } catch (...) {}
            }
            
            if (creationStep == 0) {
                pendingPos.x = hasValue ? val : 0.0f;
                creationStep++;
            } else if (creationStep == 1) {
                pendingPos.y = hasValue ? val : 0.0f;
                creationStep++;
            } else if (creationStep == 2) {
                pendingPos.z = hasValue ? val : 0.0f;
                creationStep++;
            } else if (creationStep == 3) {
                pendingScale = hasValue ? val : 1.0f;
                scene.addObject(pendingObjectType);
                Object3D& newObj = scene.objects.back();
                newObj.position = pendingPos;
                newObj.scale = {pendingScale, pendingScale, pendingScale};
                scene.selectedObjectId = newObj.id;
                currentState = EditorState::IDLE;
            }
            scaleInputBuffer = "";
        }
        glutPostRedisplay();
        return;
    }

    if (scene.selectedObjectId != -1) {
        Object3D* obj = nullptr;
        for (auto& o : scene.objects) {
            if (o.id == scene.selectedObjectId) {
                obj = &o;
                break;
            }
        }
        if (obj) {
            if (key == 'm' || key == 'M') { currentTransformMode = TransformMode::TRANSLATE; if (currentEditAxis == EditAxis::ALL) currentEditAxis = EditAxis::X; scaleInputBuffer = ""; isTypingScale = false; }
            else if (key == 'r' || key == 'R') { currentTransformMode = TransformMode::ROTATE; if (currentEditAxis == EditAxis::ALL) currentEditAxis = EditAxis::X; scaleInputBuffer = ""; isTypingScale = false; }
            else if (key == 's' || key == 'S') { currentTransformMode = TransformMode::SCALE; currentEditAxis = EditAxis::ALL; scaleInputBuffer = ""; isTypingScale = false; }
            else if (key == 'x' || key == 'X') { currentEditAxis = EditAxis::X; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 'y' || key == 'Y') { currentEditAxis = EditAxis::Y; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 'z' || key == 'Z') { currentEditAxis = EditAxis::Z; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 't' || key == 'T') { if (currentTransformMode == TransformMode::SCALE) { currentEditAxis = EditAxis::ALL; isTypingScale = true; scaleInputBuffer = ""; } }
            else if (key == 'D') { scene.duplicateSelectedObject(); } 
            else if (key == 127) { scene.deleteSelectedObject(); } 
            else if (key >= '0' && key <= '9' || key == '.' || key == '-') {
                scaleInputBuffer += key;
                isTypingScale = true;
            }
            else if (key == 8 && scaleInputBuffer.length() > 0) { 
                scaleInputBuffer.pop_back();
            }
            else if (key == 13) { 
                if (!scaleInputBuffer.empty()) {
                    try {
                        float val = std::stof(scaleInputBuffer);
                        Vector3* targetVec = nullptr;
                        if (currentTransformMode == TransformMode::TRANSLATE) targetVec = &obj->position;
                        else if (currentTransformMode == TransformMode::ROTATE) targetVec = &obj->rotation;
                        else targetVec = &obj->scale;

                        bool isAdditive = (currentTransformMode == TransformMode::ROTATE);

                        if (currentEditAxis == EditAxis::ALL) {
                            if (isAdditive) { targetVec->x += val; targetVec->y += val; targetVec->z += val; } 
                            else { targetVec->x = val; targetVec->y = val; targetVec->z = val; }
                        } else if (currentEditAxis == EditAxis::X) {
                            if (isAdditive) targetVec->x += val; else targetVec->x = val;
                        } else if (currentEditAxis == EditAxis::Y) {
                            if (isAdditive) targetVec->y += val; else targetVec->y = val;
                        } else if (currentEditAxis == EditAxis::Z) {
                            if (isAdditive) targetVec->z += val; else targetVec->z = val;
                        }
                        
                        if (currentTransformMode == TransformMode::ROTATE) {
                            obj->bakeRotation();
                        }
                    } catch (...) {}
                    scaleInputBuffer = "";
                    isTypingScale = false;
                }
            }
        }
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    int mod = glutGetModifiers();
    if (mod == GLUT_ACTIVE_SHIFT) {
        switch (key) {
            case GLUT_KEY_UP: cameraTarget.y += 0.5f; break; 
            case GLUT_KEY_DOWN: cameraTarget.y -= 0.5f; break; 
            case GLUT_KEY_LEFT: cameraTarget.x -= 0.5f; break; 
            case GLUT_KEY_RIGHT: cameraTarget.x += 0.5f; break; 
        }
    } else if (mod == GLUT_ACTIVE_CTRL) {
        switch (key) {
            case GLUT_KEY_UP: cameraTarget.z -= 0.5f; break;
            case GLUT_KEY_DOWN: cameraTarget.z += 0.5f; break; 
        }
    } else {
        switch (key) {
            case GLUT_KEY_UP: cameraAngleX -= 5.0f; break;
            case GLUT_KEY_DOWN: cameraAngleX += 5.0f; break;
            case GLUT_KEY_LEFT: cameraAngleY -= 5.0f; break;
            case GLUT_KEY_RIGHT: cameraAngleY += 5.0f; break;
        }
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            if (currentState == EditorState::IDLE) {
                int pickedId = pickObject(x, y);
                scene.selectedObjectId = pickedId;
                if (pickedId != -1) {
                    std::cout << "Objeto seleccionado ID: " << pickedId << "\n";
                    currentState = EditorState::TRANSFORMING_SELECTED_OBJECT;
                    startMouseX = x;
                    startMouseY = y;
                    for (auto& o : scene.objects) {
                        if (o.id == pickedId) {
                            if (currentTransformMode == TransformMode::TRANSLATE) initialTransformValue = o.position;
                            else if (currentTransformMode == TransformMode::ROTATE) initialTransformValue = o.rotation;
                            else initialTransformValue = o.scale;
                            break;
                        }
                    }
                } else {
                    isRotatingCamera = true;
                    lastCamMouseX = x;
                    lastCamMouseY = y;
                }
            }
        } else if (state == GLUT_UP) {
            isRotatingCamera = false;
            if (currentState == EditorState::TRANSFORMING_SELECTED_OBJECT) {
                if (scene.selectedObjectId != -1 && currentTransformMode == TransformMode::ROTATE) {
                    for (auto& o : scene.objects) {
                        if (o.id == scene.selectedObjectId) {
                            o.bakeRotation();
                            break;
                        }
                    }
                }
                currentState = EditorState::IDLE;
            }
        }
    } else if (button == GLUT_MIDDLE_BUTTON) {
        if (state == GLUT_DOWN) {
            isRotatingCamera = true;
            lastCamMouseX = x;
            lastCamMouseY = y;
        } else if (state == GLUT_UP) {
            isRotatingCamera = false;
        }
    }
    glutPostRedisplay();
}

void mouseWheel(int wheel, int direction, int x, int y) {
    Vector3 targetPoint = {0.0f, 0.0f, 0.0f};
    bool hasTarget = false;
    
    if (scene.selectedObjectId != -1) {
        for (const auto& obj : scene.objects) {
            if (obj.id == scene.selectedObjectId) {
                targetPoint = obj.position;
                hasTarget = true;
                break;
            }
        }
    }

    if (direction > 0) {
        cameraDistance = std::max(1.0f, cameraDistance - 1.0f); 
        if (hasTarget) {
            cameraTarget.x += (targetPoint.x - cameraTarget.x) * 0.15f;
            cameraTarget.y += (targetPoint.y - cameraTarget.y) * 0.15f;
            cameraTarget.z += (targetPoint.z - cameraTarget.z) * 0.15f;
        } else {
            cameraTarget.x += (0.0f - cameraTarget.x) * 0.15f;
            cameraTarget.y += (0.0f - cameraTarget.y) * 0.15f;
            cameraTarget.z += (0.0f - cameraTarget.z) * 0.15f;
        }
    } else {
        cameraDistance += 1.0f;
        if (hasTarget) {
            cameraTarget.x -= (targetPoint.x - cameraTarget.x) * 0.15f;
            cameraTarget.y -= (targetPoint.y - cameraTarget.y) * 0.15f;
            cameraTarget.z -= (targetPoint.z - cameraTarget.z) * 0.15f;
        } else {
            cameraTarget.x -= (0.0f - cameraTarget.x) * 0.15f;
            cameraTarget.y -= (0.0f - cameraTarget.y) * 0.15f;
            cameraTarget.z -= (0.0f - cameraTarget.z) * 0.15f;
        }
    }
    glutPostRedisplay();
}

void motion(int x, int y) {
    if (isRotatingCamera) {
        float dx = (float)(x - lastCamMouseX);
        float dy = (float)(y - lastCamMouseY);

        cameraAngleY += dx * 0.4f;
        cameraAngleX += dy * 0.4f;

        if (cameraAngleX > 89.0f) cameraAngleX = 89.0f;
        if (cameraAngleX < -89.0f) cameraAngleX = -89.0f;

        lastCamMouseX = x;
        lastCamMouseY = y;
        glutPostRedisplay();
        return;
    }

    if (currentState == EditorState::TRANSFORMING_SELECTED_OBJECT) {
        if (scene.selectedObjectId != -1) {
            Object3D* obj = nullptr;
            for (auto& o : scene.objects) {
                if (o.id == scene.selectedObjectId) {
                    obj = &o;
                    break;
                }
            }
            if (obj) {
                float dx = (float)(x - startMouseX);
                float dy = (float)(y - startMouseY);
                
                if (currentTransformMode == TransformMode::TRANSLATE) {
                    Vector3 worldPos = getMouseToPlaneIntersection(x, y, initialTransformValue.z);
                    float newX = initialTransformValue.x;
                    float newY = initialTransformValue.y;
                    float newZ = initialTransformValue.z;
                    
                    if (currentEditAxis == EditAxis::X) {
                        newX = worldPos.x;
                    } else if (currentEditAxis == EditAxis::Y) {
                        newY = worldPos.y;
                    }
                    
                    if (currentEditAxis == EditAxis::Z) {
                        newZ += -dy * 0.05f;
                    }
                    
                    obj->position = {newX, newY, newZ};
                } else {
                    float delta = 0.0f;
                    Vector3* targetVec = nullptr;
                    
                    if (currentTransformMode == TransformMode::ROTATE) {
                        delta = (dx - dy) * 1.0f;
                        targetVec = &obj->rotation;
                    } else {
                        delta = (dx - dy) * 0.01f;
                        targetVec = &obj->scale;
                    }

                    float newX = initialTransformValue.x;
                    float newY = initialTransformValue.y;
                    float newZ = initialTransformValue.z;

                    if (currentEditAxis == EditAxis::ALL) {
                        newX += delta; newY += delta; newZ += delta;
                    } else if (currentEditAxis == EditAxis::X) {
                        newX += delta;
                    } else if (currentEditAxis == EditAxis::Y) {
                        newY += delta;
                    } else if (currentEditAxis == EditAxis::Z) {
                        newZ += delta;
                    }

                    if (currentTransformMode == TransformMode::SCALE) {
                        newX = std::max(0.01f, newX);
                        newY = std::max(0.01f, newY);
                        newZ = std::max(0.01f, newZ);
                    }

                    *targetVec = {newX, newY, newZ};
                }
            }
        }
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Editor 3D - Objetos y Creacion Dinamica");

    init();
    createMenu();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMouseWheelFunc(mouseWheel);

    std::cout << "EDITOR 3D \n";
    std::cout << "Click Derecho: Abrir menu para agregar objetos.\n";
    std::cout << "Camara Libre (gluLookAt) y Trackball:\n";
    std::cout << "- Click Izquierdo (en el vacio) + Arrastrar: Rotar camara (Trackball).\n";
    std::cout << "- Rueda del Mouse (Click Central) + Arrastrar: Rotar camara.\n";
    std::cout << "- Flechas: Rotar camara.\n";
    std::cout << "- SHIFT + Flechas: Movimiento Lateral y Vertical.\n";
    std::cout << "- CTRL + Flechas (Arriba/Abajo): Movimiento Frontal (Avanzar/Retroceder).\n";
    std::cout << "- Rueda del Mouse: Zoom.\n";

    glutMainLoop();
    return 0;
}
