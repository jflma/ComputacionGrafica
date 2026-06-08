#include "Object3D.h"
#include <GL/freeglut.h>

Object3D::Object3D(int id, ObjectType type) : id(id), type(type) {
    position = {0.0f, 0.0f, 0.0f};
    rotation = {0.0f, 0.0f, 0.0f};
    scale = {1.0f, 1.0f, 1.0f};
    color = {1.0f, 1.0f, 1.0f};
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glGetFloatv(GL_MODELVIEW_MATRIX, rotationMatrix);
    glPopMatrix();
}

void Object3D::bakeRotation() {
    if (rotation.x == 0 && rotation.y == 0 && rotation.z == 0) return;
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatef(rotation.x, 1.0f, 0.0f, 0.0f);
    glRotatef(rotation.y, 0.0f, 1.0f, 0.0f);
    glRotatef(rotation.z, 0.0f, 0.0f, 1.0f);
    glMultMatrixf(rotationMatrix);
    glGetFloatv(GL_MODELVIEW_MATRIX, rotationMatrix);
    glPopMatrix();
    rotation = {0.0f, 0.0f, 0.0f};
}

void Object3D::draw(bool isSelected) {
    glPushMatrix();
    
    glTranslatef(position.x, position.y, position.z);
    glRotatef(rotation.x, 1.0f, 0.0f, 0.0f);
    glRotatef(rotation.y, 0.0f, 1.0f, 0.0f);
    glRotatef(rotation.z, 0.0f, 0.0f, 1.0f);
    glMultMatrixf(rotationMatrix);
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
