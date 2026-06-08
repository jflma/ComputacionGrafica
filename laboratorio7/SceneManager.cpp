#include "SceneManager.h"
#include <iostream>
#include <fstream>
#include <sstream>

void SceneManager::addObject(ObjectType type) {
    Object3D newObj(nextId++, type);
    
    if(type == ObjectType::CUBE) newObj.color = {0.8f, 0.2f, 0.2f};
    else if(type == ObjectType::SPHERE) newObj.color = {0.2f, 0.8f, 0.2f};
    else if(type == ObjectType::TORUS) newObj.color = {0.2f, 0.2f, 0.8f};
    else if(type == ObjectType::TEAPOT) newObj.color = {0.8f, 0.8f, 0.2f};
    
    objects.push_back(newObj);
    std::cout << "Objeto agregado - ID: " << newObj.id << "\n";
}

void SceneManager::drawAll() {
    for (auto& obj : objects) {
        obj.draw(obj.id == selectedObjectId);
    }
}

void SceneManager::duplicateSelectedObject() {
    if (selectedObjectId == -1) return;
    
    Object3D* src = nullptr;
    for (auto& obj : objects) {
        if (obj.id == selectedObjectId) {
            src = &obj;
            break;
        }
    }
    
    if (src) {
        Object3D newObj = *src; 
        newObj.id = nextId++;
        newObj.position.x += 1.0f;
        objects.push_back(newObj);
        selectedObjectId = newObj.id;
        std::cout << "Objeto clonado - Nuevo ID: " << newObj.id << "\n";
    }
}

void SceneManager::deleteSelectedObject() {
    if (selectedObjectId == -1) return;
    
    for (auto it = objects.begin(); it != objects.end(); ++it) {
        if (it->id == selectedObjectId) {
            objects.erase(it);
            std::cout << "Objeto " << selectedObjectId << " eliminado.\n";
            selectedObjectId = -1;
            break;
        }
    }
}

bool SceneManager::saveScene(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) return false;

    for (const auto& obj : objects) {
        file << (int)obj.type << " "
             << obj.position.x << " " << obj.position.y << " " << obj.position.z << " "
             << obj.rotation.x << " " << obj.rotation.y << " " << obj.rotation.z << " "
             << obj.scale.x << " " << obj.scale.y << " " << obj.scale.z << " "
             << obj.color.r << " " << obj.color.g << " " << obj.color.b << " ";
        for (int i = 0; i < 16; i++) {
            file << obj.rotationMatrix[i] << " ";
        }
        file << "\n";
    }
    
    file.close();
    std::cout << "Escena guardada correctamente en " << filename << "\n";
    return true;
}

bool SceneManager::loadScene(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "No se pudo abrir el archivo " << filename << "\n";
        return false;
    }

    objects.clear();
    selectedObjectId = -1;
    nextId = 1;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        
        int typeInt;
        if (!(ss >> typeInt)) continue;
        
        ObjectType type = static_cast<ObjectType>(typeInt);
        Object3D newObj(nextId++, type);
        
        ss >> newObj.position.x >> newObj.position.y >> newObj.position.z
           >> newObj.rotation.x >> newObj.rotation.y >> newObj.rotation.z
           >> newObj.scale.x >> newObj.scale.y >> newObj.scale.z
           >> newObj.color.r >> newObj.color.g >> newObj.color.b;
           
        for (int i = 0; i < 16; i++) {
            ss >> newObj.rotationMatrix[i];
        }
        
        objects.push_back(newObj);
    }
    
    file.close();
    std::cout << "Escena cargada correctamente desde " << filename << "\n";
    return true;
}
