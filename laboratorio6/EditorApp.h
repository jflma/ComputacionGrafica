#ifndef EDITORAPP_H
#define EDITORAPP_H

#include <vector>
#include <iostream>
#include <string>
#include "Tipos.h"
#include "ObjetoGrafico.h"

using namespace std;

class EditorApp {
public:
    vector<ObjetoGrafico*> objetos;
    ModoEdicion modoActual = MODO_PUNTO;
    TransformacionModo modoTrans = TRANS_TRASLACION;
    
    bool esperandoSegundoPunto = false;
    float puntoInicioX, puntoInicioY;
    bool dibujandoPoly = false;
    vector<pair<float,float>> puntosPoly;
    
    float lastMouseX, lastMouseY;
    bool arrastrando = false;
    float selBoxStartX, selBoxStartY;
    
    ColorRGB colorActualContorno = {0,0,0}; 
    ColorRGB colorActualRelleno = {0.5f, 0.5f, 0.5f};
    string nombreColorContorno = "Negro";
    string nombreColorRelleno = "Gris";
    bool rellenoActivado = true;

    int ancho = 800, alto = 600;

    ~EditorApp() {
        for(auto obj : objetos) delete obj;
    }
    
    void imprimirModo() {
        cout << "Modo Actual: ";
        switch (modoActual) {
            case MODO_PUNTO: cout << "Punto"; break;
            case MODO_LINEA: cout << "Linea"; break;
            case MODO_POLILINEA: cout << "Polilinea"; break;
            case MODO_POLIGONO: cout << "Poligono"; break;
            case MODO_SELECCION: cout << "Seleccion"; break;
            case MODO_TRANSFORMACION: 
                cout << "Transformacion (";
                if(modoTrans == TRANS_TRASLACION) cout << "Trasladar)";
                else if(modoTrans == TRANS_ROTACION) cout << "Rotar)";
                else cout << "Escalar)";
                break;
        }
        cout << endl;
    }

    void setModo(ModoEdicion nuevoModo) {
        if (modoActual != nuevoModo) {
            modoActual = nuevoModo;
            resetDrawState();
            imprimirModo();
        }
    }
    
    void setModoTrans(TransformacionModo nuevoTrans) {
        modoActual = MODO_TRANSFORMACION;
        modoTrans = nuevoTrans;
        resetDrawState();
        imprimirModo();
    }
    
    void resetDrawState() {
        esperandoSegundoPunto = false;
        dibujandoPoly = false;
        puntosPoly.clear();
    }
    
    void deseleccionarTodo() {
        for (auto obj : objetos) obj->seleccionado = false;
    }
    
    void seleccionarObjetoSingular(float x, float y) {
        deseleccionarTodo();
        for (int i = objetos.size() - 1; i >= 0; --i) {
            if (objetos[i]->contiene(x, y)) {
                objetos[i]->seleccionado = true;
                break;
            }
        }
    }
    
    void seleccionarObjetosCaja(float x1, float y1, float x2, float y2) {
        deseleccionarTodo();
        for (auto obj : objetos) {
            if (obj->estaDentroDe(x1, y1, x2, y2)) {
                obj->seleccionado = true;
            }
        }
    }
};

#endif
