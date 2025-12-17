// #include "polygon.hpp"
#include "../include/polygon.hpp"
#include "../include/sphere.hpp"
// #define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"
#define USE_CHOOSE_FBCONFIG

#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <stdexcept>
using namespace std;
Polygon::Polygon(){
    sphereScaleFactor = 1.0f;
    numFaces = 8;
    ring_width = 1.0;
    sphere_width = 0.2;
    sphere_height = 1.0;
    
    // lowerRadius;
    // haloRadius;
    is_ring_shrinked = false;
    test = false;
    
    // Initialize variables here if needed
}

Polygon::~Polygon() {
    // Cleanup resources here if needed
}

void Polygon::drawTexturedPolygon(int numSides, float radius, float height, bool faceSup, bool faceInf) {
polygonVertices.resize(numSides, std::vector<GLfloat>(3, 0.0f)); 
    const int numVertices = numFaces;
        for (int i = 0; i < numVertices; ++i) {
        float angle = 2.0f * M_PI * i / numVertices;
        polygonVertices[i][0] = radius * cos(angle);
        polygonVertices[i][1] = radius * sin(angle);
        polygonVertices[i][2] = -0.5f;  // Base du polygone
    }
    GLfloat texCoords[numVertices][2] = {
        {0.0f, 0.0f},
        {1.0f, 0.0f},
        {1.0f, 1.0f},
        {0.0f, 1.0f}
    };

    // Define normals for vertices of the polygon
    GLfloat normals[numVertices][3] = {
        {0.0f, 0.0f, 1.0f},   // Sample normal, you should replace with actual normals
        {0.0f, 0.0f, 1.0f},   // Sample normal
        {0.0f, 0.0f, 1.0f},   // Sample normal
        {0.0f, 0.0f, 1.0f}    // Sample normal
    };

    if (faceSup || faceInf) {
        if (faceSup) {
            // Upper face of the polygon
            glBegin(GL_POLYGON);
            for (int i = 0; i < numVertices; ++i) {
                glTexCoord2f(texCoords[i][0], texCoords[i][1]);
                glVertex3f(polygonVertices[i][0], polygonVertices[i][1], polygonVertices[i][2]);
                glEnable(GL_TEXTURE_2D);
                if (textureIDs != nullptr) { glBindTexture(GL_TEXTURE_2D, textureIDs[0]);}
                glDisable(GL_TEXTURE_2D);
            }
            glEnd();
        }
        if (faceInf) {
            // Lower face of the polygon
            glBegin(GL_POLYGON);
            for (int i = 0; i < numVertices; ++i) {
                glTexCoord2f(texCoords[i][0], texCoords[i][1]);
                glVertex3f(polygonVertices[i][0], polygonVertices[i][1], polygonVertices[i][2] + height);
                glEnable(GL_TEXTURE_2D);
                if (textureIDs != nullptr) { glBindTexture(GL_TEXTURE_2D, textureIDs[0]);}
                glDisable(GL_TEXTURE_2D);

            }
            glEnd();
        }
    }

    // Each face
    for (int i = 0; i < numVertices; ++i) {

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnable(GL_TEXTURE_2D);

        GLfloat vertices[] = {
            polygonVertices[i][0], polygonVertices[i][1], polygonVertices[i][2],
            polygonVertices[(i + 1) % numVertices][0], polygonVertices[(i + 1) % numVertices][1], polygonVertices[(i + 1) % numVertices][2],
            polygonVertices[(i + 1) % numVertices][0], polygonVertices[(i + 1) % numVertices][1], polygonVertices[(i + 1) % numVertices][2] + height,
            polygonVertices[i][0], polygonVertices[i][1], polygonVertices[i][2] + height
        };
        glVertexPointer(3, GL_FLOAT, 0, vertices);
        glNormalPointer(GL_FLOAT, 0, normals[i]);
        glTexCoordPointer(2, GL_FLOAT, 0, texCoords);
        if (textureIDs != nullptr) {glBindTexture(GL_TEXTURE_2D, textureIDs[i]);}
        glDrawArrays(GL_QUADS, 0, 4);
        glDisable(GL_TEXTURE_2D);

        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    }
    
}
// // Variable globale pour stocker l'indice de la boule sélectionnée
// int selectedBallIndex = -1;
// // Variable pour stocker le temps d'activation de l'animation
// std::chrono::steady_clock::time_point animationStartTime;

// void Polygon::drawCircle(float radius, int slices) {
//     glBegin(GL_LINE_LOOP);
//     for (int i = 0; i < slices; i++) {
//         float theta = 2.0f * M_PI * i / slices;
//         float x = radius * cos(theta);
//         float y = radius * sin(theta);
//         glVertex2f(x, y);
//     }
//     glEnd();
// }

void Polygon::drawSphereOnFace(float radius, float height, GLboolean halo, GLboolean outlined) {
    for (int i = 0; i < numFaces; ++i) {
        // Calculer les coordonnées du centre de la face
        float centerX = (polygonVertices[i][0] + polygonVertices[(i + 1) % numFaces][0]) / 2.0f;
        float centerY = (polygonVertices[i][1] + polygonVertices[(i + 1) % numFaces][1]) / 2.0f;
        float centerZ = (polygonVertices[i][2] + polygonVertices[(i + 1) % numFaces][2] + height) / 2.0f;
        Sphere sphere;
        glPushMatrix();
        glScalef(sphereScaleFactor, sphereScaleFactor, sphereScaleFactor);
        // Translation au centre de la sphère
        glTranslatef(centerX, centerY, centerZ);

        // Activation de la texture pour les sphères
        glEnable(GL_TEXTURE_2D);
        float normalX = centerX / radius;
        float normalY = centerY / radius;
        float normalZ = centerZ / radius;
        glNormal3f(normalX, normalY, normalZ);
        if (outlined){
            glBindTexture(GL_TEXTURE_2D, textureIDs[i % numFaces]);
            sphere.setRadius(radius);
            sphere.drawOutlined(10,10);
        }
        else {
            glEnable(GL_LIGHTING);
            glEnable(GL_LIGHT0);
            glEnable(GL_COLOR_MATERIAL);
            glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
            // Liaison de la texture
            glBindTexture(GL_TEXTURE_2D, textureIDs[i % numFaces]);
            // Dessin de la sphère
            if (i == pushed_sphere_index) sphere.setRadius(radius - 0.025);
            else sphere.setRadius(radius);
            sphere.draw(10, 10);
        }
        // Désactivation de la texture après le dessin de la sphère
        glDisable(GL_TEXTURE_2D);

        glPopMatrix();
    }
    if(halo){
        glDisable(GL_LIGHTING); 
        // Dessin de toutes les sphères transparentes après les sphères texturées
        for (int i = 0; i < numFaces; ++i) {
            // Exclure le halo de certaines sphères

            bool skip = false;
            for (size_t k = 0; k < sizeof(haloed) / sizeof(haloed[0]); ++k) if (haloed[k] != i) {skip = true; break;}
            // Passe à l'itération suivante de la boucle externe
            if (skip) continue; 
            
            // Calculer les coordonnées du centre de la face
            float centerX = (polygonVertices[i][0] + polygonVertices[(i + 1) % numFaces][0]) / 2.0f;
            float centerY = (polygonVertices[i][1] + polygonVertices[(i + 1) % numFaces][1]) / 2.0f;
            float centerZ = (polygonVertices[i][2] + polygonVertices[(i + 1) % numFaces][2] + height) / 2.0f;
            
            glPushMatrix();
            glScalef(sphereScaleFactor, sphereScaleFactor, sphereScaleFactor);
            // Translation au centre de la sphère
            glTranslatef(centerX, centerY, centerZ);

            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            for (int j = 1; j <= 30; ++j) {
                Sphere sphere;
                // Suppression du halo en cas d'ascence de sphère
                if(radius <=0) return;
                // Variation de transparence en fonction de la distance
                float transparency = 0.0002f * j; 
                glColor4f(1.0f, 1.0f, 1.0f, transparency);
                // Augmenter légèrement le rayon pour chaque sphère
                GLfloat addRadius = 0.005f * j;
                haloRadius = radius + addRadius;
                // if (test)drawSphere(haloRadius - 0.04, 10, 10);
                // else drawSphere(haloRadius, 10, 10);
                // glEnable(GL_TEXTURE_2D);
                // glBindTexture(GL_TEXTURE_2D, textureIDs[i % numFaces]);
                sphere.setRadius(haloRadius - lowerRadius);
                sphere.draw(10,10);
                // glDisable(GL_TEXTURE_2D);
            }
            glDisable(GL_BLEND);

            glPopMatrix();
        }
    }
}

// void Polygon::addFace() {
//     numFaces++;
    
//     // Rechargement des textures
//     GLuint* newTextureIDs = new GLuint[numFaces];
//     for (int i = 0; i < numFaces - 1; ++i) {
//         newTextureIDs[i] = textureIDs[i];
//     }
//     string filename = "/home/sdethyre/sandbox/3d/test/texture" + to_string(numFaces - 1) + ".png"; // Chargement de la texture basé sur le nouvel indice de face
//     newTextureIDs[numFaces - 1] = loadTexture(filename.c_str(), dpy, win);

//     // Suppression de l'ancien tableau de textures et affectation du nouveau tableau
//     delete[] textureIDs;
//     textureIDs = newTextureIDs;
// }

// void Polygon::removeFace() {
//     if (numFaces > 0) {
//         numFaces--;
//         // Reload des textures
//         GLuint* newTextureIDs = new GLuint[numFaces];
//         for (int i = 0; i < numFaces; ++i) {
//             newTextureIDs[i] = textureIDs[i];
//         }
//         delete[] textureIDs; // Libération de la mémoire pour l'ancien tableau
//         textureIDs = newTextureIDs; // Affectation du nouveau tableau
//     }
// }



// // void Polygon::reduce_sphere_size(Display* display, GLXDrawable drawable, int x, int y, int width, int height, int numFaces) {
// //     // Implementation goes here
// // }

// // void Polygon::grow_sphere_size() {
// //     // Implementation goes here
// // }

GLuint Polygon::loadTexture(const char* filename, Display* display, Window window) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    int width, height, numChannels;
    unsigned char* data = stbi_load(filename, &width, &height, &numChannels, 0);

    if (data) {
        GLenum format;
        if (numChannels == 1)
            format = GL_RED;
        else if (numChannels == 3)
            format = GL_RGB;
        else if (numChannels == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        // Set texture parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        cout << "Error loading texture: " << stbi_failure_reason() << endl;
    }
    return textureID;
}

void Polygon::initTextures() {
    textureIDs = new GLuint[numFaces];

    string absolutePath = "textures/";
    for (int i = 0; i < numFaces; ++i) {
        string filename = absolutePath + "texture" + to_string(i) + ".png";
        textureIDs[i] = loadTexture(filename.c_str(), dpy, win);
    }
}

void Polygon::initTextures(const std::string& directoryPath) {
    // Ouvrir le répertoire
    DIR* dir = opendir(directoryPath.c_str());
    if (dir == nullptr) {
        cerr << "Erreur: Impossible d'ouvrir le répertoire." << endl;
        return;
    }
    // Comptez le nombre de fichiers PNG dans le répertoire
    int numTextures = 0;
    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string filename = entry->d_name;
        if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".png") {
            ++numTextures;
        }
    }

    // Fermez et rouvrez le répertoire pour revenir au début
    closedir(dir);
    dir = opendir(directoryPath.c_str());

    // Allouer de la mémoire pour stocker les textures
    textureIDs = new GLuint[numTextures];

    // Lire les fichiers du répertoire et charger les textures
    int textureIndex = 0;
    while ((entry = readdir(dir)) != nullptr && textureIndex < numTextures) {
        std::string filename = entry->d_name;
        if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".png") {
            std::string filePath = directoryPath + filename;
            textureIDs[textureIndex] = loadTexture(filePath.c_str(), dpy, win);
            ++textureIndex;
        }
    }

    // Fermer le répertoire
    closedir(dir);
}


// void Polygon::halo2Neon() {
//     // Implementation goes here
// }
