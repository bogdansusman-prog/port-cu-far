#ifndef Rain_hpp
#define Rain_hpp

#if defined (__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <glm/glm.hpp>
#include <vector>

namespace gps {

    // ploaia: picaturi (particule) intr-o cutie care urmeaza camera;
    // fiecare picatura e desenata ca o linie scurta (urma ei de miscare)
    class Rain {
    public:
        // count = numarul de picaturi; areaSize = latura cutiei (m); height = inaltimea cutiei (m)
        void init(int count, float areaSize, float height);
        // muta picaturile; wind = viteza vantului (m/s, orizontala)
        void update(float dt, const glm::vec3& cameraPos, const glm::vec3& wind);
        void draw();
        void cleanup();

    private:
        struct Drop {
            glm::vec3 position;
            float speed;          // viteza de cadere, m/s
        };

        std::vector<Drop> drops;
        std::vector<float> lineVertices;   // 2 varfuri (6 float-uri) pentru fiecare picatura
        float areaSize = 40.0f;
        float height = 25.0f;
        GLuint VAO = 0, VBO = 0;

        void respawn(Drop& drop, const glm::vec3& cameraPos, bool anywhereInHeight);
        float random01();
    };
}

#endif