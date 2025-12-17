#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <cmath>
#include <vector>
#include <map>
#include <functional> 
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "include/sphere.hpp"
// #include "include/polygon.hpp"
#include <GL/gl.h>
#include <GL/glx.h>
#include <GL/glu.h>

#include <GL/glxext.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrender.h>
#include <X11/Xutil.h>
#include <X11/Xlib.h>


#include <gtk/gtk.h>

#include <chrono> 
#include <thread> 

#include <cstdio>
#include <memory>
#include <stdexcept>
#include <array>
#include <dirent.h>

#include <fstream>
#include <sstream>
#include <unordered_map>

#include <string>
#include <iostream> // For C++ I/O operations
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"// Assuming you're using stb_image for texture loading
#define USE_CHOOSE_FBCONFIG

#include <filesystem>
using namespace std;

// Déclarations de variables globales
Display *dpy;
Window win;
GLXContext ctx;
bool is_pause = false;
bool no_border = true;
bool screen_maximized = false;

static void fatalError(const char *why)
{
    fprintf(stderr, "%s", why);
    exit(0x666);
}

static int Xscreen;
static Atom del_atom;
static Colormap cmap;
static Display *Xdisplay;
static XVisualInfo *visual;
static XRenderPictFormat *pict_format;
static GLXFBConfig *fbconfigs, fbconfig;
static int numfbconfigs;
static GLXContext render_context;
static Window Xroot, window_handle;
static GLXWindow glX_window_handle;
static int width, height;

static GLfloat ring_width = 1.0;
static GLfloat sphere_width = 0.2;
static GLfloat sphere_height = 1.0;


int numFaces = 8;
GLuint *textureIDs = nullptr;
float sphereScaleFactor = 1.0f;
vector<vector<GLfloat>> polygonVertices;

static int mouseX = 0;
static int mouseY = 0;

// Variable globale pour stocker l'indice de la boule sélectionnée
int selectedBallIndex = -1;
// Variable pour stocker le temps d'activation de l'animation
chrono::steady_clock::time_point animationStartTime;
GLboolean test= false;

GLfloat lowerRadius;

GLfloat haloRadius;
int haloed[] = {};
int pushed_sphere_index;

double time_length = 2;
bool is_ring_shrinked = false;

static int VisData[] = {
    GLX_RENDER_TYPE, GLX_RGBA_BIT,
    GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
    GLX_DOUBLEBUFFER, True,
    GLX_RED_SIZE, 8,
    GLX_GREEN_SIZE, 8,
    GLX_BLUE_SIZE, 8,
    GLX_ALPHA_SIZE, 8,
    GLX_DEPTH_SIZE, 16,
    None
};

int saved_x, saved_y, saved_width, saved_height;

unordered_map<string, string> readTextureActions(const string& filename) {
    unordered_map<string, string> textureActions;
    ifstream file(filename);
    if (!file.is_open()) {
        // Gérer l'erreur si le fichier ne peut pas être ouvert
        cerr << "Erreur: Impossible d'ouvrir le fichier " << filename << endl;
        return textureActions;
    }

    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        string texture, action;
        if (getline(iss, texture, '|') && getline(iss, action)) {
            // Enlever les espaces de début et de fin
            texture.erase(0, texture.find_first_not_of(" \t\r\n"));
            texture.erase(texture.find_last_not_of(" \t\r\n") + 1);
            action.erase(0, action.find_first_not_of(" \t\r\n"));
            action.erase(action.find_last_not_of(" \t\r\n") + 1);
            textureActions[texture] = action;
        }
    }
    return textureActions;
}

string findActionForTexture(const string& texture, const string& filename) {
    unordered_map<string, string> textureActions = readTextureActions(filename);
    auto it = textureActions.find(texture);
    if (it != textureActions.end()) {
        return it->second;
    } else {
        // Si l'action pour la texture n'est pas trouvée
        return "";
    }
}

GLuint loadTexture(const char* filename, Display* display, Window window) {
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

// void initTextures(Display* display, Window window) {
//     textureIDs = new GLuint[numFaces];

//     string absolutePath = "/home/simon/Téléchargements/sandbox/3d/test/textures/";
//     for (int i = 0; i < numFaces; ++i) {
//         string filename = absolutePath + "texture" + to_string(i) + ".png";
//         textureIDs[i] = loadTexture(filename.c_str(), dpy, win);
//     }
// }

void initTextures(const string& directoryPath) {
    // Ouvrir le répertoire
    const vector<string> validExtensions = {".png", ".jpg", ".jpeg", ".bmp"};
    // Ouvrir le répertoire
    DIR* dir = opendir(directoryPath.c_str());
    if (dir == nullptr) {
        cerr << "Erreur: Impossible d'ouvrir le répertoire." << endl;
        return;
    }

    // Comptez le nombre de fichiers avec des extensions valides dans le répertoire
    int numTextures = 0;
    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        string filename = entry->d_name;
        // cout<< filename;
        for (const string& extension : validExtensions) {
            if (filename.length() >= extension.length() &&
                equal(extension.rbegin(), extension.rend(), filename.rbegin())) {
                ++numTextures;
                break;
            }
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
        string filename = entry->d_name;
        if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".png") {
            string filePath = directoryPath + filename;
            textureIDs[textureIndex] = loadTexture(filePath.c_str(), dpy, win);
            ++textureIndex;
        }
    }
    // Fermer le répertoire
    closedir(dir);
}

void drawTexturedPolygon(int numSides, float radius, float height, bool faceSup, bool faceInf) {
polygonVertices.resize(numSides, vector<GLfloat>(3, 0.0f)); 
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

void drawCircle(float radius, int slices) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < slices; i++) {
        float theta = 2.0f * M_PI * i / slices;
        float x = radius * cos(theta);
        float y = radius * sin(theta);
        glVertex2f(x, y);
    }
    glEnd();
}

void halo2Neon() {
    while (true) {
        test = !test;
        for (int i = 0; i < 50; ++i) {
            if(lowerRadius == 0.02) break;
            lowerRadius += 0.001;
            this_thread::sleep_for(chrono::milliseconds(20));

        }
        this_thread::sleep_for(chrono::milliseconds(500));
        for (int i = 0; i < 50; ++i) {
            if(lowerRadius == 0.145) break;
            lowerRadius -= 0.001;
            this_thread::sleep_for(chrono::milliseconds(20));

        }
        this_thread::sleep_for(chrono::milliseconds(500));
    }
}

void drawSphereOnFace(float radius, float height, GLboolean halo, GLboolean outlined) {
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

void convertMouseCoordinates(int x, int y) {
    mouseX = x;
    mouseY = y;
}

// Fonction pour gérer les événements de la souris
void handleMouseEvent(XEvent event) {
    switch (event.type) {
        case MotionNotify:
            convertMouseCoordinates(event.xmotion.x, event.xmotion.y);
            XSetInputFocus(Xdisplay, window_handle, RevertToParent, CurrentTime);
            break;
    }
}

static Bool WaitForMapNotify(Display *d, XEvent *e, char *arg) {    
    return d && e && arg && (e->type == MapNotify) && (e->xmap.window == *(Window*)arg);
}

static void describe_fbconfig(GLXFBConfig fbconfig)
{
    int doublebuffer;
    int red_bits, green_bits, blue_bits, alpha_bits, depth_bits;

    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_DOUBLEBUFFER, &doublebuffer);
    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_RED_SIZE, &red_bits);
    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_GREEN_SIZE, &green_bits);
    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_BLUE_SIZE, &blue_bits);
    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_ALPHA_SIZE, &alpha_bits);
    glXGetFBConfigAttrib(Xdisplay, fbconfig, GLX_DEPTH_SIZE, &depth_bits);

    fprintf(stderr, "FBConfig selected:\n"
        "Doublebuffer: %s\n"
        "Red Bits: %d, Green Bits: %d, Blue Bits: %d, Alpha Bits: %d, Depth Bits: %d\n",
        doublebuffer == True ? "Yes" : "No", 
        red_bits, green_bits, blue_bits, alpha_bits, depth_bits);
}

static void createTheWindow()
{
    XEvent event;
    int x,y, attr_mask;
    XSizeHints hints;
    XWMHints *startup_state;
    XTextProperty textprop;
    XSetWindowAttributes attr = {0,};
    static char title[] = "";
    int desired_width = 700; // Nouvelle largeur souhaitée
    int desired_height = 450; // Nouvelle hauteur souhaitée

    // Utiliser les dimensions souhaitées pour la fenêtre
    width = desired_width;
    height = desired_height;
    Xdisplay = XOpenDisplay(NULL);
    if (!Xdisplay) {
        fatalError("Couldn't connect to X server\n");
    }
    Xscreen = DefaultScreen(Xdisplay);
    Xroot = RootWindow(Xdisplay, Xscreen);

    fbconfigs = glXChooseFBConfig(Xdisplay, Xscreen, VisData, &numfbconfigs);
    fbconfig = 0;
    for(int i = 0; i<numfbconfigs; i++) {
        visual = (XVisualInfo*) glXGetVisualFromFBConfig(Xdisplay, fbconfigs[i]);
        if(!visual)
            continue;

        pict_format = XRenderFindVisualFormat(Xdisplay, visual->visual);
        if(!pict_format)
            continue;

        fbconfig = fbconfigs[i];
        if(pict_format->direct.alphaMask > 0) {
            break;
        }
        XFree(visual); visual = NULL;
    }

    if( !visual || !fbconfig ) {
        fatalError("No matching FB config found");
    }

    describe_fbconfig(fbconfig);

    /* Create a colormap - only needed on some X clients, eg. IRIX */
    cmap = XCreateColormap(Xdisplay, Xroot, visual->visual, AllocNone);

    attr.colormap = cmap;
    attr.background_pixmap = None;
    attr.border_pixmap = None;
    attr.border_pixel = 0;
    attr.event_mask =
    StructureNotifyMask |
    EnterWindowMask |
    LeaveWindowMask |
    ExposureMask |
    ButtonPressMask |
    ButtonReleaseMask |
    OwnerGrabButtonMask |
    KeyPressMask |
    KeyReleaseMask |
    PointerMotionMask |
    FocusChangeMask;

    attr_mask = 
        CWBackPixmap|
        CWColormap|
        CWBorderPixel|
        CWEventMask;

    width = DisplayWidth(Xdisplay, DefaultScreen(Xdisplay))/2;
    height = DisplayHeight(Xdisplay, DefaultScreen(Xdisplay))/2;
    width = desired_width;
    height = desired_height;
    x=width/2, y=height/2;

    window_handle = XCreateWindow(  Xdisplay,
                    Xroot,
                    x, y, width, height,
                    0,
                    visual->depth,
                    InputOutput,
                    visual->visual,
                    attr_mask, &attr);

    if( !window_handle ) {
        fatalError("Couldn't create the window\n");
    }

#if USE_GLX_CREATE_WINDOW
    int glXattr[] = { None };
    glX_window_handle = glXCreateWindow(Xdisplay, fbconfig, window_handle, glXattr);
    if( !glX_window_handle ) {
        fatalError("Couldn't create the GLX window\n");
    }
#else
    glX_window_handle = window_handle;
#endif

    textprop.value = (unsigned char*)title;
    textprop.encoding = XA_STRING;
    textprop.format = 8;
    textprop.nitems = strlen(title);

    hints.x = x;
    hints.y = y;
    hints.width = width;
    hints.height = height;
    hints.flags = USPosition|USSize;

    startup_state = XAllocWMHints();
    startup_state->initial_state = NormalState;
    startup_state->flags = StateHint;

    XSetWMProperties(Xdisplay, window_handle,&textprop, &textprop,
            NULL, 0,
            &hints,
            startup_state,
            NULL);

    XFree(startup_state);

    XMapWindow(Xdisplay, window_handle);
    XIfEvent(Xdisplay, &event, WaitForMapNotify, (char*)&window_handle);

    if ((del_atom = XInternAtom(Xdisplay, "WM_DELETE_WINDOW", 0)) != None) {
        XSetWMProtocols(Xdisplay, window_handle, &del_atom, 1);
    }
    if (no_border){
        Atom window_type = XInternAtom(Xdisplay, "_NET_WM_WINDOW_TYPE", False);
        long value = XInternAtom(Xdisplay, "_NET_WM_WINDOW_TYPE_DOCK", False);
        XChangeProperty(Xdisplay, window_handle, window_type,
            XA_ATOM, 32, PropModeReplace, (unsigned char *) &value, 1);

    }
}
// static int ctxErrorHandler( Display *dpy, XErrorEvent *ev )
// {
//     fputs("Error at context creation", stderr);
//     return 0;
// }

static void createTheRenderContext()
{
    int dummy;
    if (!glXQueryExtension(Xdisplay, &dummy, &dummy)) {
        fatalError("OpenGL not supported by X server\n");
    }

#if USE_GLX_CREATE_CONTEXT_ATTRIB
    #define GLX_CONTEXT_MAJOR_VERSION_ARB       0x2091
    #define GLX_CONTEXT_MINOR_VERSION_ARB       0x2092
    render_context = NULL;
    if( isExtensionSupported( glXQueryExtensionsString(Xdisplay, DefaultScreen(Xdisplay)), "GLX_ARB_create_context" ) ) {
        typedef GLXContext (*glXCreateContextAttribsARBProc)(Display*, GLXFBConfig, GLXContext, Bool, const int*);
        glXCreateContextAttribsARBProc glXCreateContextAttribsARB = (glXCreateContextAttribsARBProc)glXGetProcAddressARB( (const GLubyte *) "glXCreateContextAttribsARB" );
        if( glXCreateContextAttribsARB ) {
            int context_attribs[] =
            {
                GLX_CONTEXT_MAJOR_VERSION_ARB, 3,
                GLX_CONTEXT_MINOR_VERSION_ARB, 0,
                //GLX_CONTEXT_FLAGS_ARB        , GLX_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB,
                None
            };

            int (*oldHandler)(Display*, XErrorEvent*) = XSetErrorHandler(&ctxErrorHandler);
            
            render_context = glXCreateContextAttribsARB( Xdisplay, fbconfig, 0, True, context_attribs );

            XSync( Xdisplay, False );
            XSetErrorHandler( oldHandler );

            fputs("glXCreateContextAttribsARB failed", stderr);
        } else {
            fputs("glXCreateContextAttribsARB could not be retrieved", stderr);
        }
    } else {
            fputs("glXCreateContextAttribsARB not supported", stderr);
    }
    if(!render_context)
    {
#else
    {
#endif
        render_context = glXCreateNewContext(Xdisplay, fbconfig, GLX_RGBA_TYPE, 0, True);
        if (!render_context) {
            fatalError("Failed to create a GL context\n");
        }
    }

    if (!glXMakeContextCurrent(Xdisplay, glX_window_handle, glX_window_handle, render_context)) {
        fatalError("glXMakeCurrent failed for window\n");
    }
}

void addFace() {
    numFaces++;
    
    // Rechargement des textures
    GLuint* newTextureIDs = new GLuint[numFaces];
    for (int i = 0; i < numFaces - 1; ++i) {
        newTextureIDs[i] = textureIDs[i];
    }
    // string filename = "/home/simon/Téléchargements/sandbox/3d/test/texture" + to_string(numFaces - 1) + ".png"; // Chargement de la texture basé sur le nouvel indice de face
    string filename = "texture" + to_string(numFaces - 1) + ".png"; // Chargement de la texture basé sur le nouvel indice de face

    newTextureIDs[numFaces - 1] = loadTexture(filename.c_str(), dpy, win);

    // Suppression de l'ancien tableau de textures et affectation du nouveau tableau
    delete[] textureIDs;
    textureIDs = newTextureIDs;
}

void removeFace() {
    if (numFaces > 0) {
        numFaces--;
        // Reload des textures
        GLuint* newTextureIDs = new GLuint[numFaces];
        for (int i = 0; i < numFaces; ++i) {
            newTextureIDs[i] = textureIDs[i];
        }
        delete[] textureIDs; // Libération de la mémoire pour l'ancien tableau
        textureIDs = newTextureIDs; // Affectation du nouveau tableau
    }
}

static void redrawTheWindow();

void update_ring() {
    // clock_t start_time = clock();
    double step =.05; 
    double step2 =.01;
    double step3 =.01;
    if (!is_ring_shrinked) {
        is_ring_shrinked = true;
        while (sphere_width > 0.0) {
            if (ring_width < 0.0 && sphere_width < 0.0) return;
            ring_width -= step;
            sphere_width -= step2;
            sphere_height -= step3;

            cout << "ring_width: " << ring_width << endl;
            cout << "sphere_width: " << sphere_width << endl;
            redrawTheWindow();
            this_thread::sleep_for(chrono::milliseconds(20)); // is_pause d'une seconde
        }
    }
    else {
        is_ring_shrinked = false;
        while (sphere_width < 0.2) {
            if (ring_width > 1.0 && sphere_width > 0.2) return;
            ring_width += step;
            sphere_width += step2;
            sphere_height += step3;

            cout << "ring_width: " << ring_width << endl; // À commenter dans une utilisation réelle
            cout << "sphere_width: " << sphere_width << endl; // À commenter dans une utilisation réelle
            redrawTheWindow();
            this_thread::sleep_for(chrono::milliseconds(10)); // is_pause d'une seconde
        }      
    }
}

void reduce_sphere_size(Display* display, GLXDrawable drawable, int x, int y, int width, int height, int numFaces) {
    GLint viewport[4];
    GLdouble modelview[16];
    GLdouble projection[16];
    GLfloat winX, winY, winZ;
    GLdouble posX, posY, posZ;

    struct FaceAction {
        string name;
        function<void()> action;
        string command;
    };

    glXMakeCurrent(display, drawable, glXGetCurrentContext());

    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    winX = (float)x;
    winY = (float)(height - y);

    glReadPixels(x, int(winY), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);

    gluUnProject(winX, winY, winZ, modelview, projection, viewport, &posX, &posY, &posZ);

    float angle = atan2(posY, posX);
    if (angle < 0)
        angle += 2 * M_PI;

    int clickedFace = int(angle / (2 * M_PI / numFaces));
    pushed_sphere_index=clickedFace;
}

void grow_sphere_size(){
    pushed_sphere_index = 999999999;
}

void createGTKWindow(const gchar *title, const string& text) {
    GtkWidget *window;
    GtkWidget *scrolled_window;  
    GtkWidget *label;

    // Initialisation de GTK
    gtk_init(NULL, NULL);

    // Création de la fenêtre
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), title);
    gtk_container_set_border_width(GTK_CONTAINER(window), 10);
    gtk_widget_set_size_request(window, 500, 800);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);

    // Définir la transparence du fond de la fenêtre
    GdkScreen *screen = gtk_window_get_screen(GTK_WINDOW(window));
    GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
    if (visual != NULL && gdk_screen_is_composited(screen)) {
        gtk_widget_set_visual(window, visual);
    }

    // Utilisation de CSS pour rendre la fenêtre transparente
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider,
        "window {\n"
        "  background-color: rgba(0, 0, 0, 0.3);color:white;\n"
        "}\n",
        -1, NULL);
    GtkStyleContext *context = gtk_widget_get_style_context(window);
    gtk_style_context_add_provider(context,
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);

    // Création d'un widget de défilement
    scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(window), scrolled_window);

    // Création d'une étiquette pour afficher le texte
    label = gtk_label_new(text.c_str());
    gtk_container_add(GTK_CONTAINER(scrolled_window), label);

    // Affichage de la fenêtre
    gtk_widget_show_all(window);

    // Boucle principale GTK
    gtk_main();
}

void displayGLXInfo(const gchar *title, string string_to_print) {
    thread t([title, string_to_print](){
        createGTKWindow(title, string_to_print);
    });
    t.detach();
}

string exec(const char* cmd) {
    // Crée un tampon pour stocker la sortie de la commande
    array<char, 128> buffer;
    string result;

    // Utilise popen() pour exécuter la commande et obtenir un flux de lecture
    shared_ptr<FILE> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        throw runtime_error("popen() failed!");
    }

    // Lit la sortie de la commande ligne par ligne et l'ajoute au résultat
    while (!feof(pipe.get())) {
        if (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }
    }

    return result;
}

string convertGCharToString(const gchar* gstr) {
    // Copie la chaîne const gchar * dans un gchar *
    gchar *temp = g_strdup_printf("%s", gstr);
    // Convertit gchar * en string
    string result(temp);
    // Libère la mémoire allouée par g_strdup_printf
    g_free(temp);
    return result;
}

const gchar* convertStringToGChar(const string& str) {
    // Utilisez c_str() pour obtenir un pointeur const char *
    const char* temp = str.c_str();
    // Convertit const char * en const gchar *
    const gchar* result = reinterpret_cast<const gchar*>(temp);
    return result;
}

string detectClickedFace(Display* display, GLXDrawable drawable, int x, int y, int width, int height, int numFaces) {
    GLint viewport[4];
    GLdouble modelview[16];
    GLdouble projection[16];
    GLfloat winX, winY, winZ;
    GLdouble posX, posY, posZ;

    struct FaceAction {
        string name;
        function<void()> action;
        string command;
        string popup_text;
    };

    glXMakeCurrent(display, drawable, glXGetCurrentContext());

    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    winX = (float)x;
    winY = (float)(height - y);

    glReadPixels(x, int(winY), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);

    gluUnProject(winX, winY, winZ, modelview, projection, viewport, &posX, &posY, &posZ);

    float angle = atan2(posY, posX);
    if (angle < 0)
        angle += 2 * M_PI;

    int clickedFace = int(angle / (2 * M_PI / numFaces));
    
    map<int, FaceAction> faceActions;
    faceActions = {
        {0, {"Terre", nullptr, "", ""}},
        {1, {"Lune", nullptr, "", ""}},
        {2, {"Batman", addFace, "none", ""}},
        {3, {"Jenkins", removeFace, "none", ""}},
        {4, {"Rasta", nullptr, "ls -la", "Contenu de : "}},
        {5, {"Némo", nullptr, "", ""}},
        {6, {"Blue", nullptr, "", ""}},
        {7, {"Zéro", nullptr, "", ""}}
    };
    // Valeur par défaut
    string cubeFace = "absent"; 
    auto it = faceActions.find(clickedFace);
    cout<<it->first;
    haloed[0]=it->first;
    if (it != faceActions.end()) {
        cubeFace = it->second.name;
        // Vérifier si une fonction est associée à cette face
        if (it->second.action != nullptr) {
            it->second.action();
        }
        cout << "Face cliquée : " << cubeFace << endl;

        if (it->second.popup_text != "") {
            const gchar *title = convertStringToGChar(it->second.popup_text);
            string command_result = exec(convertStringToGChar(it->second.command));
            if (it->second.popup_text == "Contenu de : ") {
                string pwd_result = exec("pwd");
                if (pwd_result != ""){
                    string final_string = "\n\n" + pwd_result + "\n\n" +command_result;
                    displayGLXInfo(title, final_string);
                }
                // string ls = exec("ls -la");
                return "";
            }

            string final_string = command_result;
            displayGLXInfo(title, final_string);
            return "";
        }
        if (it->second.command == "none") {
            return "";
        }
        else if (it->second.command != "") {
            int result = system(it->second.command.c_str());
            if (result != 0) {
                cout << "Erreur lors de l'exécution de la commande." << endl;
            }
        }
        else {
            // Exécution de commande
            string command = "chromium --enable-chrome-browser-cloud-management https://www.google.com/search?q=" + cubeFace + "&oq=" + cubeFace;
            if (!command.empty()) {
                int result = system(command.c_str());
                if (result != 0) {
                    cout << "Erreur lors de l'exécution de la commande." << endl;
                }
            }
        }
        return cubeFace;
    } 
    else {
        cout << "Face cliquée inconnue" << endl;
        return "";
    }
}

void mouseClick(int button, int state, int x, int y) {
    switch (button) {
        case Button1: // Button1 correspond au clic gauche de la souris
            if (state == ButtonPress) {
                reduce_sphere_size(dpy, win, x, y, width, height, numFaces);
                string face = detectClickedFace(dpy, win, x, y, width, height, numFaces);
                
            }
            if (state == ButtonRelease) {
                grow_sphere_size();
            }
            break;
        case Button3: // Button3 correspond au clic droit de la souris
            if (state == ButtonPress) {
                is_pause = !is_pause;
            }
            break;
        default:
            cout << "Erreur\n";
            // cout << button;
            break;
    }
}

int minimize() {
    // Sauvegarde les dimensions précédentes de la fenêtre
    XWindowAttributes windowAttr;
    XGetWindowAttributes(Xdisplay, window_handle, &windowAttr);
    saved_x = windowAttr.x;
    saved_y = windowAttr.y;
    saved_width = windowAttr.width;
    saved_height = windowAttr.height;

    // Ajuste la taille de la fenêtre pour la minimiser
    XMoveResizeWindow(Xdisplay, window_handle, 0, 0, 1, 1);
    return 0;
}

int maximize() {
    screen_maximized = true;
    // Sauvegarde les dimensions précédentes de la fenêtre
    XWindowAttributes windowAttr;
    XGetWindowAttributes(Xdisplay, window_handle, &windowAttr);
    saved_x = windowAttr.x;
    saved_y = windowAttr.y;
    saved_width = windowAttr.width;
    saved_height = windowAttr.height;

    // Ajuste la taille de la fenêtre pour la maximiser
    XMoveResizeWindow(Xdisplay, window_handle, 0, 0,
                      DisplayWidth(Xdisplay, DefaultScreen(Xdisplay)),
                      DisplayHeight(Xdisplay, DefaultScreen(Xdisplay)));
    glViewport(0, 0, windowAttr.width, windowAttr.height);
    return 0;
}

int restore() {
    screen_maximized = false;
    // Utilisez les dimensions précédentes pour restaurer la fenêtre
    XMoveResizeWindow(Xdisplay, window_handle, saved_x, saved_y, saved_width, saved_height);
    // Mise à jour du viewport OpenGL si nécessaire
    glViewport(0, 0, saved_width, saved_height);
    return 0;
}

int closeWindow(){
    exit(0);
}

static int updateTheMessageQueue()
{
    XEvent event;
    XConfigureEvent *xc;
    struct FaceAction {
        function<void()> action;
    };
    map<int, FaceAction> faceActions;
    faceActions = {
        {39, {restore}},
        // {52, {minimize}},
        {53, {closeWindow}},
        {54, {maximize}},
        {65, {update_ring}},
        // {65, {addFace}},
    };

    while (XPending(Xdisplay))
    {
        XNextEvent(Xdisplay, &event);
        if (event.type == ButtonPress || event.type == ButtonRelease) {

            int button = event.xbutton.button;
            int state = (event.type == ButtonPress) ? ButtonPress : ButtonRelease;
            int x = event.xbutton.x;
            int y = event.xbutton.y;
            mouseClick(button, state, x, y);
            XSetInputFocus(Xdisplay, window_handle, RevertToParent, CurrentTime);
        }
        if (event.type == KeyPress || event.type == KeyRelease) {
            if (event.type == KeyPress) {
                int key = event.xkey.keycode;
                cout<<key;
                // int state = (event.type == KeyPress) ? KeyPress : KeyRelease;
                auto it = faceActions.find(key);
                if (it != faceActions.end()) {
                    if (it->second.action != nullptr) it->second.action();
                }
                KeySym keyz;
                char text[255];

                if (XLookupString(&event.xkey, text, 255, &keyz, NULL) == 1) {}
            }
            if (event.type == DestroyNotify) {
                XCloseDisplay(Xdisplay);
                exit(0);
                break;
            }

        }
        
        handleMouseEvent(event); // Gérer les événements de la souris
        switch (event.type)
        {
            case ClientMessage:
                if (static_cast<long>(event.xclient.data.l[0]) == static_cast<long>(del_atom))
                {
                    return 0;
                }
                break;

            case ConfigureNotify:
                xc = &(event.xconfigure);
                width = xc->width;
                height = xc->height;
                break;
        }
    }
    return 1;
}


/* 

    6----7
   /|   /|
  3----2 |
  | 5--|-4
  |/   |/
  0----1

*/

float const light0_dir[]={0,1,0,0};
float const light0_color[]={78./255., 80./255., 184./255.,1};

float const light1_dir[]={-1,1,1,0};
float const light1_color[]={255./255., 220./255., 97./255.,1};

float const light2_dir[]={0,-1,0,0};
float const light2_color[]={31./255., 75./255., 16./255.,1};

float radians(float degrees) {
    return degrees * M_PI / 180.0f;
}

void drawSphereOnCorner(float radius) {
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    gluLookAt(0, 0, 5, 0, 0, 0, 0, 1, 0); // Place la caméra à l'origine et regarde vers le centre de la scène
    glTranslatef(0.5f, 0.5f, 0.0f); // Translation vers le coin supérieur droit
    glColor4f(1.0f, 0.0f, 0.0f, 1.0f); // Rouge
    
    // Dessiner une sphère avec gluSphere()
    GLUquadric *quadric = gluNewQuadric();
    gluQuadricDrawStyle(quadric, GLU_FILL);
    gluSphere(quadric, radius, 20, 20);
    gluDeleteQuadric(quadric);

    glPopMatrix();
}

static void redrawTheWindow() {

    glXMakeCurrent(dpy, win, glXGetCurrentContext());
    // Définir les angles de rotation et le dézoom
    static float angleX = 90.0f;
    static float angleY = 180.0f;
    static float angleZ = 0.0f;
    static float distanceFromScene = 3.8f; // Contrôle le dézoom de la scène

    // Calculer le facteur de rotation xen fonction de la position de la souris
    float rotationFactorX = radians((mouseY - height / 2.0) / (float)height * 180.0);

    // Ajouter une deadzone au centre de l'image
    int deadzoneWidthLight = 120;
    int deadzoneWidth = 30;
    int deadzoneHeight = 40;
    if (screen_maximized){
        deadzoneWidth = 70;
        deadzoneHeight = 70;
    }
    int deadzoneWidth_up = 250;
    int deadzoneHeight_up = 60;
    if (abs(mouseX - width / 2) < deadzoneWidth && abs(mouseY - height / 2) < deadzoneHeight) {
        rotationFactorX = 0.0; // Aucun mouvement si dans la deadzone
    }
    else if (abs(mouseX - width / 2) > deadzoneWidth_up && abs(mouseY - height / 2) > deadzoneHeight_up && !screen_maximized) {
        rotationFactorX = 0.0; // Aucun mouvement si dans la deadzone
    }
    // Augmenter l'angle de rotation autour de l'axe Y en fonction du facteur de rotation
    angleX -= rotationFactorX * 0.2f;
    float limitAngle = 10.0;
    if(angleX < (90.0 - limitAngle)) {
        angleX = 90.0 - limitAngle;
    }
    else if (angleX > (90.0 + limitAngle)){
        angleX = 90.0 + limitAngle;
    }

    // Calculer la vitesse de rotation en fonction de la distance de la souris depuis le centre
    float speedFactor = (mouseX - width / 2) / (float)width;

    // Appliquer la deadzone également à la vitesse de rotation
    if (abs(speedFactor) < deadzoneWidth / (float)width) {
        speedFactor = 0.0; // Aucun mouvement si dans la deadzone
    }
    else if (abs(speedFactor) > deadzoneWidth_up / (float)width && !screen_maximized) {
        speedFactor = 0.0; // Aucun mouvement si dans la deadzone
    }
    else if (abs(speedFactor) < deadzoneWidthLight / (float)width) {
        if (speedFactor < 0) {
            speedFactor = -0.02; // Rotation vers la gauche dans la sous deadzone
        } else {
            speedFactor = 0.02; // Rotation vers la droite dans la sous deadzone
        }
    }

    // Augmenter la vitesse de rotation autour de l'axe Z en fonction du facteur de vitesse
    angleZ -= speedFactor * 25.0f;

    float const aspect = (float)width / (float)height;

    glDrawBuffer(GL_BACK);

    glViewport(0, 0, width, height);

    // Effacer avec alpha = 0.0, c'est-à-dire transparence totale
    glClearColor(0.0, 0.0, 0.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-aspect, aspect, -1, 1, 2.5, 10);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLightfv(GL_LIGHT0, GL_POSITION, light0_dir);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_color);

    glLightfv(GL_LIGHT1, GL_POSITION, light1_dir);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_color);

    glLightfv(GL_LIGHT2, GL_POSITION, light2_dir);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, light2_color);

    // Appliquer les transformations
    glTranslatef(0., 0., -distanceFromScene); // Dézoomer
    glRotatef(angleX, 1, 0, 0); // Rotation autour de l'axe x
    glRotatef(angleY, 0, 1, 0); // Rotation autour de l'axe y
    glRotatef(angleZ, 0, 0, 1); // Rotation autour de l'axe z

    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHTING);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glColor4f(1., 1., 1., 1.);

    glCullFace(GL_FRONT);
    drawTexturedPolygon(numFaces, ring_width, .0, false, false);

    drawSphereOnFace(sphere_width, 1.0f, true, false); 
    glCullFace(GL_BACK);
    drawTexturedPolygon(numFaces, ring_width, .0, false, false);

    glXSwapBuffers(Xdisplay, glX_window_handle);

} 

int main(int argc, char *argv[]) {
    createTheWindow();
    XInitThreads();
    createTheRenderContext();
    // initTextures(dpy,win);
    initTextures("textures/");
    thread testThread(halo2Neon);
    testThread.detach();
    int screen_width = DisplayWidth(Xdisplay, DefaultScreen(Xdisplay));
    int screen_height = DisplayHeight(Xdisplay, DefaultScreen(Xdisplay));
    
    // Déplacer la fenêtre en bas à droite
    int window_width, window_height;
    XWindowAttributes attr;
    XGetWindowAttributes(Xdisplay, window_handle, &attr);
    window_width = attr.width;
    window_height = attr.height;
    XMoveWindow(Xdisplay, window_handle, screen_width - window_width + 50, screen_height - window_height +155);

    while (updateTheMessageQueue()) {
        if(!is_pause)redrawTheWindow();
    }
    return 0;
}
