#pragma once

struct Boid {
    float x, y;
    float vx, vy;

    void init(float wx, float wy);
    void update(Boid *flock, int n, float dt, float wx, float wy);
    void draw() const;
};
