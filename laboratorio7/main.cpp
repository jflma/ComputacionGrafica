#include <GL/freeglut.h>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>

enum class ObjectType {
    CUBE,
    SPHERE,
    TORUS,
    TEAPOT
};

struct Vector3 {
    float x, y, z;
};

struct Color {
    float r, g, b;
};

class Object3D {
public:
    int id;
    ObjectType type;
    Vector3 position;
    Vector3 rotation;
    Vector3 scale;
    Color color;

    Object3D(int id, ObjectType type) : id(id), type(type) {
        position = {0.0f, 0.0f, 0.0f};
        rotation = {0.0f, 0.0f, 0.0f};
        scale = {1.0f, 1.0f, 1.0f};
        color = {1.0f, 1.0f, 1.0f};
    }

    void draw(bool isSelected = false) {
        glPushMatrix();
        
        glTranslatef(position.x, position.y, position.z);
        glRotatef(rotation.x, 1.0f, 0.0f, 0.0f);
        glRotatef(rotation.y, 0.0f, 1.0f, 0.0f);
        glRotatef(rotation.z, 0.0f, 0.0f, 1.0f);
        glScalef(scale.x, scale.y, scale.z);
        
        glColor3f(color.r, color.g, color.b);

        auto drawShape = [this]() {
            switch (type) {
                case ObjectType::CUBE: glutSolidCube(1.0); break;
                case ObjectType::SPHERE: glutSolidSphere(0.6, 30, 30); break;
                case ObjectType::TORUS: glutSolidTorus(0.2, 0.6, 30, 30); break;
                case ObjectType::TEAPOT: glutSolidTeapot(0.6); break;
            }
        };

        drawShape();

        if (isSelected) {
            glDisable(GL_LIGHTING);
            glColor3f(1.0f, 1.0f, 0.0f);
            glLineWidth(3.0f);
            switch (type) {
                case ObjectType::CUBE: glutWireCube(1.02); break;
                case ObjectType::SPHERE: glutWireSphere(0.62, 15, 15); break;
                case ObjectType::TORUS: glutWireTorus(0.2, 0.62, 15, 15); break;
                case ObjectType::TEAPOT: glutWireTeapot(0.62); break;
            }
            glEnable(GL_LIGHTING);
            glLineWidth(1.0f);
        }
        
        glPopMatrix();
    }
};

class SceneManager {
public:
    std::vector<Object3D> objects;
    int nextId = 1;
    int selectedObjectId = -1;

    void addObject(ObjectType type) {
        Object3D newObj(nextId++, type);
        
        if(type == ObjectType::CUBE) newObj.color = {0.8f, 0.2f, 0.2f};
        else if(type == ObjectType::SPHERE) newObj.color = {0.2f, 0.8f, 0.2f};
        else if(type == ObjectType::TORUS) newObj.color = {0.2f, 0.2f, 0.8f};
        else if(type == ObjectType::TEAPOT) newObj.color = {0.8f, 0.8f, 0.2f};
        
        objects.push_back(newObj);
        std::cout << "Objeto agregado - ID: " << newObj.id << "\n";
    }

    void drawAll() {
        for (auto& obj : objects) {
            obj.draw(obj.id == selectedObjectId);
        }
    }
};

SceneManager scene;
float cameraAngleX = 20.0f;
float cameraAngleY = -30.0f;
float cameraDistance = 10.0f;

enum class EditorState {
    IDLE,
    WAITING_FOR_CENTER,
    SCALING_NEW_OBJECT,
    SCALING_SELECTED_OBJECT
};
EditorState currentState = EditorState::IDLE;
ObjectType pendingObjectType;
int startMouseX = 0, startMouseY = 0;

enum class EditAxis { ALL, X, Y, Z };
EditAxis currentEditAxis = EditAxis::ALL;
std::string scaleInputBuffer = "";
bool isTypingScale = false;
Vector3 initialScale = {1.0f, 1.0f, 1.0f};

Vector3 getMouseToPlaneIntersection(int x, int y) {
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -cameraDistance);
    glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);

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

    double t = -posZ1 / (posZ2 - posZ1);
    return { (float)(posX1 + t * (posX2 - posX1)), (float)(posY1 + t * (posY2 - posY1)), 0.0f };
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
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -cameraDistance);
    glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);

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
    glColor3f(0.0f, 0.0f, 0.0f); // black text

    if (scene.selectedObjectId != -1) {
        Object3D* obj = nullptr;
        for (auto& o : scene.objects) {
            if (o.id == scene.selectedObjectId) {
                obj = &o;
                break;
            }
        }
        if (obj) {
            renderText(10, 20, "Objeto Seleccionado ID: " + std::to_string(obj->id));
            std::string axisStr = (currentEditAxis == EditAxis::ALL) ? "Todos" :
                                  (currentEditAxis == EditAxis::X) ? "X" :
                                  (currentEditAxis == EditAxis::Y) ? "Y" : "Z";
            renderText(10, 45, "Eje de edicion (X, Y, Z, T=Todos): " + axisStr);
            char scaleStr[100];
            snprintf(scaleStr, sizeof(scaleStr), "Escala actual: X=%.2f, Y=%.2f, Z=%.2f", obj->scale.x, obj->scale.y, obj->scale.z);
            renderText(10, 70, scaleStr);
            renderText(10, 95, "Escriba nueva escala y presione ENTER: " + scaleInputBuffer + (isTypingScale ? "_" : ""));
            renderText(10, 120, "O arrastre el mouse con click izquierdo para escalar.");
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

    glTranslatef(0.0f, 0.0f, -cameraDistance);
    glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
    glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);

    drawGizmo();

    scene.drawAll();
    
    drawHUD();

    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / (float)h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

void menuCallback(int option) {
    switch (option) {
        case 1: pendingObjectType = ObjectType::CUBE; currentState = EditorState::WAITING_FOR_CENTER; break;
        case 2: pendingObjectType = ObjectType::SPHERE; currentState = EditorState::WAITING_FOR_CENTER; break;
        case 3: pendingObjectType = ObjectType::TORUS; currentState = EditorState::WAITING_FOR_CENTER; break;
        case 4: pendingObjectType = ObjectType::TEAPOT; currentState = EditorState::WAITING_FOR_CENTER; break;
        case 5: exit(0); break;
    }
    if (option >= 1 && option <= 4) {
        std::cout << "Haz click en la ventana para establecer el centro y arrastra para escalar.\n";
    }
    glutPostRedisplay();
}

void createMenu() {
    int menuId = glutCreateMenu(menuCallback);
    glutAddMenuEntry("Agregar Cubo", 1);
    glutAddMenuEntry("Agregar Esfera", 2);
    glutAddMenuEntry("Agregar Toro", 3);
    glutAddMenuEntry("Agregar Tetera", 4);
    glutAddMenuEntry("Salir", 5);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

void keyboard(unsigned char key, int x, int y) {
    if (scene.selectedObjectId != -1) {
        Object3D* obj = nullptr;
        for (auto& o : scene.objects) {
            if (o.id == scene.selectedObjectId) {
                obj = &o;
                break;
            }
        }
        if (obj) {
            if (key == 'x' || key == 'X') { currentEditAxis = EditAxis::X; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 'y' || key == 'Y') { currentEditAxis = EditAxis::Y; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 'z' || key == 'Z') { currentEditAxis = EditAxis::Z; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key == 't' || key == 'T') { currentEditAxis = EditAxis::ALL; isTypingScale = true; scaleInputBuffer = ""; }
            else if (key >= '0' && key <= '9' || key == '.' || key == '-') {
                scaleInputBuffer += key;
                isTypingScale = true;
            }
            else if (key == 8 && scaleInputBuffer.length() > 0) { // Backspace
                scaleInputBuffer.pop_back();
            }
            else if (key == 13) { // Enter
                if (!scaleInputBuffer.empty()) {
                    try {
                        float val = std::stof(scaleInputBuffer);
                        if (currentEditAxis == EditAxis::ALL) {
                            obj->scale = {val, val, val};
                        } else if (currentEditAxis == EditAxis::X) {
                            obj->scale.x = val;
                        } else if (currentEditAxis == EditAxis::Y) {
                            obj->scale.y = val;
                        } else if (currentEditAxis == EditAxis::Z) {
                            obj->scale.z = val;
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
    switch (key) {
        case GLUT_KEY_UP: cameraAngleX -= 5.0f; break;
        case GLUT_KEY_DOWN: cameraAngleX += 5.0f; break;
        case GLUT_KEY_LEFT: cameraAngleY -= 5.0f; break;
        case GLUT_KEY_RIGHT: cameraAngleY += 5.0f; break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            if (currentState == EditorState::WAITING_FOR_CENTER) {
                scene.addObject(pendingObjectType);
                Object3D& newObj = scene.objects.back();
                
                Vector3 pos = getMouseToPlaneIntersection(x, y);
                newObj.position = pos;
                newObj.scale = {0.1f, 0.1f, 0.1f};
                
                scene.selectedObjectId = newObj.id;
                
                currentState = EditorState::SCALING_NEW_OBJECT;
                startMouseX = x;
                startMouseY = y;
            } else if (currentState == EditorState::IDLE) {
                int pickedId = pickObject(x, y);
                scene.selectedObjectId = pickedId;
                if (pickedId != -1) {
                    std::cout << "Objeto seleccionado ID: " << pickedId << "\n";
                    currentState = EditorState::SCALING_SELECTED_OBJECT;
                    startMouseX = x;
                    startMouseY = y;
                    for (auto& o : scene.objects) {
                        if (o.id == pickedId) {
                            initialScale = o.scale;
                            break;
                        }
                    }
                }
            }
        } else if (state == GLUT_UP) {
            if (currentState == EditorState::SCALING_NEW_OBJECT || currentState == EditorState::SCALING_SELECTED_OBJECT) {
                currentState = EditorState::IDLE;
            }
        }
    }
    glutPostRedisplay();
}

void motion(int x, int y) {
    if (currentState == EditorState::SCALING_NEW_OBJECT || currentState == EditorState::SCALING_SELECTED_OBJECT) {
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
                
                if (currentState == EditorState::SCALING_NEW_OBJECT) {
                    float scaleFactor = 0.1f + (sqrt(dx*dx + dy*dy) * 0.01f);
                    obj->scale = {scaleFactor, scaleFactor, scaleFactor};
                } else {
                    float scaleDelta = (dx - dy) * 0.01f;
                    float newScaleX = initialScale.x;
                    float newScaleY = initialScale.y;
                    float newScaleZ = initialScale.z;
                    
                    if (currentEditAxis == EditAxis::ALL) {
                        newScaleX = std::max(0.01f, initialScale.x + scaleDelta);
                        newScaleY = std::max(0.01f, initialScale.y + scaleDelta);
                        newScaleZ = std::max(0.01f, initialScale.z + scaleDelta);
                    } else if (currentEditAxis == EditAxis::X) {
                        newScaleX = std::max(0.01f, initialScale.x + scaleDelta);
                    } else if (currentEditAxis == EditAxis::Y) {
                        newScaleY = std::max(0.01f, initialScale.y + scaleDelta);
                    } else if (currentEditAxis == EditAxis::Z) {
                        newScaleZ = std::max(0.01f, initialScale.z + scaleDelta);
                    }
                    obj->scale = {newScaleX, newScaleY, newScaleZ};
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

    std::cout << "EDITOR 3D \n";
    std::cout << "Click Derecho: Abrir menu para agregar objetos.\n";
    std::cout << "Flechas: Rotar camara.\n";

    glutMainLoop();
    return 0;
}
