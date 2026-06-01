#ifndef OBJETOGRAFICO_H
#define OBJETOGRAFICO_H

#include <GL/glut.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include "Tipos.h"

using namespace std;

class ObjetoGrafico {
public:
    ColorRGB colorContorno;
    ColorRGB colorRelleno;
    bool conRelleno;
    bool seleccionado;

    ObjetoGrafico() : colorContorno{0,0,0}, colorRelleno{0.5f,0.5f,0.5f}, conRelleno(false), seleccionado(false) {}
    virtual ~ObjetoGrafico() {}
    
    virtual void dibujar() = 0;
    virtual bool contiene(float px, float py) = 0;
    virtual bool estaDentroDe(float bx1, float by1, float bx2, float by2) = 0;
    
    virtual void trasladar(float dx, float dy) = 0;
    virtual void rotar(float cx, float cy, float angulo) = 0;
    virtual void escalar(float cx, float cy, float sx, float sy) = 0;
    virtual void obtenerCentro(float &cx, float &cy) = 0;
};

class PuntoGrafico : public ObjetoGrafico {
public:
    float x, y;
    PuntoGrafico(float x, float y) : x(x), y(y) {}
    
    void dibujar() override {
        if(seleccionado) { glColor3f(1, 0, 0); glPointSize(8.0f); }
        else { glColor3f(colorContorno.r, colorContorno.g, colorContorno.b); glPointSize(5.0f); }
        glBegin(GL_POINTS); glVertex2f(x, y); glEnd();
    }
    
    bool contiene(float px, float py) override {
        return (px-x)*(px-x) + (py-y)*(py-y) <= 25.0f;
    }
    
    bool estaDentroDe(float bx1, float by1, float bx2, float by2) override {
        float minX = min(bx1, bx2), maxX = max(bx1, bx2);
        float minY = min(by1, by2), maxY = max(by1, by2);
        return x >= minX && x <= maxX && y >= minY && y <= maxY;
    }
    
    void trasladar(float dx, float dy) override { x += dx; y += dy; }
    void rotar(float cx, float cy, float angulo) override {
        float nx = cx + (x - cx) * cos(angulo) - (y - cy) * sin(angulo);
        float ny = cy + (x - cx) * sin(angulo) + (y - cy) * cos(angulo);
        x = nx; y = ny;
    }
    void escalar(float cx, float cy, float sx, float sy) override {
        x = cx + (x - cx) * sx; y = cy + (y - cy) * sy;
    }
    void obtenerCentro(float &cx, float &cy) override { cx = x; cy = y; }
};

class LineaGrafica : public ObjetoGrafico {
public:
    float x1, y1, x2, y2;
    LineaGrafica(float x1, float y1, float x2, float y2) : x1(x1), y1(y1), x2(x2), y2(y2) {}
    
    void dibujar() override {
        if(seleccionado) { glColor3f(1, 0, 0); glLineWidth(3.0f); }
        else { glColor3f(colorContorno.r, colorContorno.g, colorContorno.b); glLineWidth(1.0f); }
        glBegin(GL_LINES); glVertex2f(x1, y1); glVertex2f(x2, y2); glEnd();
        glLineWidth(1.0f);
    }
    
    bool contiene(float px, float py) override {
        float l2 = (x1-x2)*(x1-x2) + (y1-y2)*(y1-y2);
        if (l2 == 0.0) return ((px-x1)*(px-x1) + (py-y1)*(py-y1)) <= 25.0f;
        float t = max(0.0f, min(1.0f, ((px - x1) * (x2 - x1) + (py - y1) * (y2 - y1)) / l2));
        float projX = x1 + t * (x2 - x1);
        float projY = y1 + t * (y2 - y1);
        return ((px-projX)*(px-projX) + (py-projY)*(py-projY)) <= 25.0f;
    }
    
    bool estaDentroDe(float bx1, float by1, float bx2, float by2) override {
        float minX = min(bx1, bx2), maxX = max(bx1, bx2);
        float minY = min(by1, by2), maxY = max(by1, by2);
        return x1 >= minX && x1 <= maxX && y1 >= minY && y1 <= maxY &&
               x2 >= minX && x2 <= maxX && y2 >= minY && y2 <= maxY;
    }
    
    void trasladar(float dx, float dy) override {
        x1 += dx; y1 += dy; x2 += dx; y2 += dy;
    }
    void rotar(float cx, float cy, float angulo) override {
        float nx1 = cx + (x1 - cx) * cos(angulo) - (y1 - cy) * sin(angulo);
        float ny1 = cy + (x1 - cx) * sin(angulo) + (y1 - cy) * cos(angulo);
        float nx2 = cx + (x2 - cx) * cos(angulo) - (y2 - cy) * sin(angulo);
        float ny2 = cy + (x2 - cx) * sin(angulo) + (y2 - cy) * cos(angulo);
        x1 = nx1; y1 = ny1; x2 = nx2; y2 = ny2;
    }
    void escalar(float cx, float cy, float sx, float sy) override {
        x1 = cx + (x1 - cx) * sx; y1 = cy + (y1 - cy) * sy;
        x2 = cx + (x2 - cx) * sx; y2 = cy + (y2 - cy) * sy;
    }
    void obtenerCentro(float &cx, float &cy) override {
        cx = (x1 + x2) / 2.0f; cy = (y1 + y2) / 2.0f;
    }
};

class FiguraMultiVertice : public ObjetoGrafico {
public:
    vector<pair<float,float>> vertices;
    bool cerrado;
    FiguraMultiVertice(bool cerrado) : cerrado(cerrado) {}
    
    void dibujar() override {
        if (conRelleno && cerrado && vertices.size() >= 3) {
            if(seleccionado) glColor3f(min(1.0f, colorRelleno.r + 0.3f), min(1.0f, colorRelleno.g + 0.3f), min(1.0f, colorRelleno.b + 0.3f));
            else glColor3f(colorRelleno.r, colorRelleno.g, colorRelleno.b);
            glBegin(GL_POLYGON);
            for(auto &p : vertices) glVertex2f(p.first, p.second);
            glEnd();
        }
        
        if(seleccionado) { glColor3f(1, 0, 0); glLineWidth(3.0f); }
        else { glColor3f(colorContorno.r, colorContorno.g, colorContorno.b); glLineWidth(1.0f); }
        
        if (cerrado) glBegin(GL_LINE_LOOP);
        else glBegin(GL_LINE_STRIP);
        for(auto &p : vertices) glVertex2f(p.first, p.second);
        glEnd();
        glLineWidth(1.0f);
    }
    
    bool contiene(float px, float py) override {
        if (cerrado && conRelleno && vertices.size() >= 3) {
            bool inside = false;
            for (size_t i = 0, j = vertices.size() - 1; i < vertices.size(); j = i++) {
                float xi = vertices[i].first, yi = vertices[i].second;
                float xj = vertices[j].first, yj = vertices[j].second;
                if (((yi > py) != (yj > py)) && (px < (xj - xi) * (py - yi) / (yj - yi) + xi))
                    inside = !inside;
            }
            if (inside) return true;
        }
        
        for (size_t i = 0; i < vertices.size() - (cerrado ? 0 : 1); ++i) {
            size_t j = (i + 1) % vertices.size();
            float x1 = vertices[i].first, y1 = vertices[i].second;
            float x2 = vertices[j].first, y2 = vertices[j].second;
            float l2 = (x1-x2)*(x1-x2) + (y1-y2)*(y1-y2);
            float t = (l2 == 0.0) ? 0 : max(0.0f, min(1.0f, ((px - x1) * (x2 - x1) + (py - y1) * (y2 - y1)) / l2));
            float projX = x1 + t * (x2 - x1);
            float projY = y1 + t * (y2 - y1);
            if (((px-projX)*(px-projX) + (py-projY)*(py-projY)) <= 25.0f) return true;
        }
        return false;
    }
    
    bool estaDentroDe(float bx1, float by1, float bx2, float by2) override {
        float minX = min(bx1, bx2), maxX = max(bx1, bx2);
        float minY = min(by1, by2), maxY = max(by1, by2);
        for (auto &p : vertices) {
            if (!(p.first >= minX && p.first <= maxX && p.second >= minY && p.second <= maxY)) return false;
        }
        return vertices.size() > 0;
    }
    
    void trasladar(float dx, float dy) override {
        for(auto &p : vertices) { p.first += dx; p.second += dy; }
    }
    void rotar(float cx, float cy, float angulo) override {
        for(auto &p : vertices) {
            float nx = cx + (p.first - cx) * cos(angulo) - (p.second - cy) * sin(angulo);
            float ny = cy + (p.first - cx) * sin(angulo) + (p.second - cy) * cos(angulo);
            p.first = nx; p.second = ny;
        }
    }
    void escalar(float cx, float cy, float sx, float sy) override {
        for(auto &p : vertices) {
            p.first = cx + (p.first - cx) * sx;
            p.second = cy + (p.second - cy) * sy;
        }
    }
    void obtenerCentro(float &cx, float &cy) override {
        cx = 0; cy = 0;
        for(auto &p : vertices) { cx += p.first; cy += p.second; }
        if(vertices.size() > 0) { cx /= vertices.size(); cy /= vertices.size(); }
    }
};

#endif
