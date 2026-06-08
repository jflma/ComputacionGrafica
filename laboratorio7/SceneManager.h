#pragma once
#include <vector>
#include <string>
#include "Object3D.h"

class SceneManager {
public:
    std::vector<Object3D> objects;
    int nextId = 1;
    int selectedObjectId = -1;

    void addObject(ObjectType type);
    void drawAll();
    bool saveScene(const std::string& filename);
    bool loadScene(const std::string& filename);
    void duplicateSelectedObject();
    void deleteSelectedObject();
};
