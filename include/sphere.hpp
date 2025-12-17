// #include "../source/sphere.cpp"

#ifndef SPHERE_HPP
#define SPHERE_HPP

class Sphere {
private:
    double radius;

public:
    // Constructors
    Sphere();
    Sphere(double r);

    // Destructor
    ~Sphere();

    // Accessors
    double getRadius() const;

    void setRadius(double r);

    // Modifiers

    void draw(int slices, int stacks);
    void drawOutlined(int slices, int stacks);

    // Calculations
    double volume() const;
    double surfaceArea() const;
};

#endif // SPHERE_HPP