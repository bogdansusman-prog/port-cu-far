#ifndef Seagulls_hpp
#define Seagulls_hpp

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

    // pescarusii: generati dinamic in timpul rularii; fiecare vine din larg, se roteste
    // in jurul farului o vreme, apoi pleaca si e sters
    class Seagulls {
    public:
        void init();                       // construieste geometria (corp + aripa) direct in cod
        void update(float dt);             // misca pescarusii, genereaza noi, sterge pe cei plecati
        void spawn();                      // un pescarus nou (apelat si de tasta G)
        void draw(GLuint shaderProgram);   // trimite "model" pentru fiecare parte si deseneaza
        void cleanup();

    private:
        enum State { ARRIVING, CIRCLING, LEAVING };

        struct Gull {
            State state;
            float stateTime;        // secunde petrecute in starea curenta
            glm::vec3 center;       // centrul cercului pe care zboara
            float radius;
            float height;
            float angularSpeed;     // radiani pe secunda (semnul = sensul de rotatie)
            float angle;            // pozitia curenta pe cerc
            float flapPhase;        // ca aripile sa nu bata toate sincron
            float circleDuration;   // cat timp sta pe cerc
            glm::vec3 arriveFrom;   // de unde vine
            glm::vec3 position;
            glm::vec3 velocity;
        };

        std::vector<Gull> gulls;
        float spawnTimer = 0.0f;
        float flapTime = 0.0f;

        GLuint bodyVAO = 0, bodyVBO = 0, wingVAO = 0, wingVBO = 0;
        GLsizei bodyCount = 0, wingCount = 0;

        float random01();
        glm::vec3 circlePoint(const Gull& g, float angle);
    };
}

#endif