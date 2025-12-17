TARGET = executable_orbital_click
CC = g++
GTK_CFLAGS = `pkg-config --cflags gtk+-3.0`
GTK_LIBS = `pkg-config --libs gtk+-3.0`
GTK_INCLUDE = -I/usr/include/gtk-3.0
GTK_LIBDIR = -L/usr/lib/x86_64-linux-gnu
GTK_LIBRARIES = -lgtk-3 
CFLAGS = -Wall -g -std=c++11
LDFLAGS = -lGL -lGLU -lglut -lfreetype -lGLEW -lX11 -lXrender -lXt -lXinerama
# SOURCE = c.cpp source/sphere.cpp
SOURCE = c.cpp source/sphere.cpp source/polygon.cpp 

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS) $(GTK_CFLAGS) $(GTK_INCLUDE) $(GTK_LIBDIR) $(GTK_LIBRARIES) $(GTK_LIBS)

clean:
	rm -f $(TARGET)
