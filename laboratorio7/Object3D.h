#pragma once
#include "Types.h"

class Object3D {
public:
    int id;
    ObjectType type;
    Vector3 position;
    Vector3 rotation;
    Vector3 scale;
    Color color;
    float rotationMatrix[16];

    Object3D(int id, ObjectType type);
    void bakeRotation();
    void draw(bool isSelected = false);
};
