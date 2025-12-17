// #include "include/sphere.hpp"
#include <GL/gl.h>
#include <filesystem>
#include <cmath>

#include "../include/sphere.hpp"
// #include "sphere.hpp"
// Constructors
Sphere::Sphere() : radius(0) {}

Sphere::Sphere(double r) : radius(r) {}

// Destructor
Sphere::~Sphere() {}

// Accessors
double Sphere::getRadius() const {
    return radius;
}

// Modifiers
void Sphere::setRadius(double r) {
    radius = r;
}

 // Calculations
double Sphere::volume() const {
    return (4.0 / 3.0) * M_PI * pow(radius, 3);
}

double Sphere::surfaceArea() const {
    return 4 * M_PI * pow(radius, 2);
}

void Sphere::draw(int slices, int stacks) {
    for (int i = 0; i < slices; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= stacks; j++) {
            for (int k = 0; k <= 1; k++) {
                float theta = 2.0f * M_PI * (i + k) / slices;
                float phi = M_PI * j / stacks;

                float x = radius * sin(phi) * cos(theta);
                float y = radius * sin(phi) * sin(theta);
                float z = radius * cos(phi);

                float u = static_cast<float>(i + k) / slices;
                float v = static_cast<float>(j) / stacks;

                glTexCoord2f(u, v);
                glVertex3f(x, y, z);
            }
        }
        glEnd();
    }
}

void Sphere::drawOutlined(int slices, int stacks) {
    for (int i = 0; i < slices; i++) {
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j <= stacks; j++) {
            float theta = 2.0f * M_PI * i / slices;
            float phi = M_PI * j / stacks;

            float x = radius * sin(phi) * cos(theta);
            float y = radius * sin(phi) * sin(theta);
            float z = radius * cos(phi);

            glVertex3f(x, y, z);
        }
        glEnd();
    }

    for (int j = 0; j <= stacks; j++) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < slices; i++) {
            float theta = 2.0f * M_PI * i / slices;
            float phi = M_PI * j / stacks;

            float x = radius * sin(phi) * cos(theta);
            float y = radius * sin(phi) * sin(theta);
            float z = radius * cos(phi);

            glVertex3f(x, y, z);
        }
        glEnd();
    }
}