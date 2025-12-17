#ifndef POLYGON_HPP
#define POLYGON_HPP

#include <chrono>
#include <GL/gl.h>
#include <GL/glx.h>
#include <GL/glu.h>
#include <vector>
#include <string>

class Polygon {
public:
    Display *dpy;
    Window win;
    Polygon();
    ~Polygon();

    void drawTexturedPolygon(int numSides, float radius, float height, bool faceSup, bool faceInf);
    void drawSphereOnFace(float radius, float height, GLboolean halo, GLboolean outlined);
    // void addFace();
    // void removeFace();
    // void reduce_sphere_size(Display* display, GLXDrawable drawable, int x, int y, int width, int height, int numFaces);
    // void grow_sphere_size();
    void initTextures();
    void initTextures(const std::string& directoryPath);
    GLuint loadTexture(const char* filename, Display* display, Window window);

private:
    std::vector<std::vector<GLfloat>> polygonVertices;
    GLuint* textureIDs;
    GLfloat ring_width;
    GLfloat sphere_width;
    GLfloat sphere_height;
    GLfloat lowerRadius;
    GLfloat haloRadius;
    GLfloat sphereScaleFactor;
    int numFaces;
    int selectedBallIndex;
    std::chrono::steady_clock::time_point animationStartTime;
    bool is_ring_shrinked;
    bool test;
    GLint haloed[50];
    int pushed_sphere_index; 

    // void drawCircle(float radius, int slices);
    void halo2Neon();
};

#endif // POLYGON_HPP
