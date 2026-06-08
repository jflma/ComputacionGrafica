#pragma once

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
