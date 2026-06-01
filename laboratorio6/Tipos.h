#ifndef TIPOS_H
#define TIPOS_H

enum ModoEdicion {
    MODO_PUNTO,
    MODO_LINEA,
    MODO_POLILINEA,
    MODO_POLIGONO,
    MODO_SELECCION,
    MODO_TRANSFORMACION
};

enum TransformacionModo {
    TRANS_TRASLACION,
    TRANS_ROTACION,
    TRANS_ESCALAMIENTO
};

struct ColorRGB {
    float r, g, b;
};

#endif
