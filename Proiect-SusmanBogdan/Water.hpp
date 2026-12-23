#ifndef Water_hpp
#define Water_hpp

#if defined (__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

namespace gps {

    // suprafata marii: o grila plata de triunghiuri; valurile se calculeaza in vertex shader
    class Water {
    public:
        // size = latura in metri, resolution = cate patratele pe latura
        void init(float size, int resolution);
        void draw();
        void cleanup();

    private:
        GLuint VAO = 0, VBO = 0, EBO = 0;
        GLsizei indexCount = 0;
    };
}

#endif