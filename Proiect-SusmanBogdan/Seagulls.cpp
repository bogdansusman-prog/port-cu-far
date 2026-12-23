#include "Seagulls.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstdlib>
#include <cmath>

namespace gps {

    static const int MAX_GULLS = 15;
    static const float SPAWN_INTERVAL = 4.0f;   // un pescarus nou la fiecare ~4 s
    static const float ARRIVE_TIME = 8.0f;      // cat dureaza venirea din larg
    static const float LEAVE_TIME = 10.0f;      // dupa cat timp de la plecare e sters

    float Seagulls::random01() {
        return (float)rand() / (float)RAND_MAX;
    }

    // creeaza un VAO dintr-o lista de pozitii (atributul 0)
    static GLuint makeVAO(const std::vector<glm::vec3>& vertices, GLuint& vbo) {
        GLuint vao;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
        return vao;
    }

    void Seagulls::init() {
        // corpul: un octaedru alungit pe Z (capul spre +Z), ~70 cm lungime
        glm::vec3 head(0.0f, 0.0f, 0.35f), tail(0.0f, 0.0f, -0.35f);
        glm::vec3 left(-0.08f, 0.0f, 0.0f), right(0.08f, 0.0f, 0.0f);
        glm::vec3 top(0.0f, 0.07f, 0.0f), bottom(0.0f, -0.06f, 0.0f);
        std::vector<glm::vec3> body = {
            head, top, left,    head, right, top,    head, left, bottom,    head, bottom, right,
            tail, left, top,    tail, top, right,    tail, bottom, left,    tail, right, bottom
        };

        // aripa dreapta: de la umar spre varf (~85 cm), lata la baza, ascutita si trasa spre spate
        std::vector<glm::vec3> wing = {
            glm::vec3(0.06f, 0.0f,  0.12f), glm::vec3(0.06f, 0.0f, -0.12f), glm::vec3(0.50f, 0.0f, -0.05f),
            glm::vec3(0.06f, 0.0f,  0.12f), glm::vec3(0.50f, 0.0f, -0.05f), glm::vec3(0.50f, 0.0f,  0.10f),
            glm::vec3(0.50f, 0.0f,  0.10f), glm::vec3(0.50f, 0.0f, -0.05f), glm::vec3(0.85f, 0.0f, -0.15f)
        };

        bodyVAO = makeVAO(body, bodyVBO);
        bodyCount = (GLsizei)body.size();
        wingVAO = makeVAO(wing, wingVBO);
        wingCount = (GLsizei)wing.size();
    }

    glm::vec3 Seagulls::circlePoint(const Gull& g, float angle) {
        return g.center + glm::vec3(cos(angle) * g.radius, g.height, sin(angle) * g.radius);
    }

    void Seagulls::spawn() {
        if ((int)gulls.size() >= MAX_GULLS)
            return;

        Gull g;
        // cercul: in jurul farului si al portului, la 14-28 m inaltime
        g.center = glm::vec3(-5.0f + random01() * 20.0f, 0.0f, -30.0f + random01() * 20.0f);
        g.radius = 12.0f + random01() * 20.0f;
        g.height = 14.0f + random01() * 14.0f;
        float speed = 6.0f + random01() * 4.0f;                       // 6..10 m/s pe cerc
        g.angularSpeed = speed / g.radius * (random01() < 0.5f ? 1.0f : -1.0f);
        g.angle = random01() * 6.2831853f;
        g.flapPhase = random01() * 6.2831853f;
        g.circleDuration = 20.0f + random01() * 25.0f;

        // vine din larg: de la 130 m, putin mai sus decat cercul
        float fromAngle = random01() * 6.2831853f;
        g.arriveFrom = g.center + glm::vec3(cos(fromAngle) * 130.0f, g.height + 10.0f, sin(fromAngle) * 130.0f);

        g.state = ARRIVING;
        g.stateTime = 0.0f;
        g.position = g.arriveFrom;
        g.velocity = glm::vec3(0.0f, 0.0f, 1.0f);
        gulls.push_back(g);
    }

    void Seagulls::update(float dt) {
        flapTime += dt;

        // generare dinamica: un pescarus nou la intervale regulate
        spawnTimer += dt;
        if (spawnTimer >= SPAWN_INTERVAL) {
            spawnTimer = 0.0f;
            spawn();
        }

        for (size_t i = 0; i < gulls.size(); ) {
            Gull& g = gulls[i];
            g.stateTime += dt;
            glm::vec3 oldPos = g.position;

            if (g.state == ARRIVING) {
                float t = glm::min(g.stateTime / ARRIVE_TIME, 1.0f);
                float s = t * t * (3.0f - 2.0f * t);   // smoothstep: porneste si ajunge lin
                g.position = glm::mix(g.arriveFrom, circlePoint(g, g.angle), s);
                if (t >= 1.0f) {
                    g.state = CIRCLING;
                    g.stateTime = 0.0f;
                }
            }
            else if (g.state == CIRCLING) {
                g.angle += g.angularSpeed * dt;
                float bob = sin(g.stateTime * 0.7f) * 1.5f;   // urca si coboara usor pe cerc
                g.position = circlePoint(g, g.angle) + glm::vec3(0.0f, bob, 0.0f);
                if (g.stateTime >= g.circleDuration) {
                    g.state = LEAVING;
                    g.stateTime = 0.0f;
                }
            }
            else {   // LEAVING: zboara drept inainte, urcand, apoi e sters
                glm::vec3 dir = glm::normalize(glm::vec3(g.velocity.x, 0.0f, g.velocity.z));
                g.position += (dir * 12.0f + glm::vec3(0.0f, 3.0f, 0.0f)) * dt;
                if (g.stateTime >= LEAVE_TIME) {
                    gulls.erase(gulls.begin() + i);   // stergere dinamica
                    continue;
                }
            }

            // viteza = cat s-a mutat in acest cadru (folosita pentru orientarea corpului)
            if (dt > 0.0f) {
                glm::vec3 v = (g.position - oldPos) / dt;
                if (glm::length(v) > 0.01f)
                    g.velocity = v;
            }
            i++;
        }
    }

    void Seagulls::draw(GLuint shaderProgram) {
        GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
        glDisable(GL_CULL_FACE);   // aripile sunt un singur strat de triunghiuri: trebuie vazute din ambele parti

        for (const Gull& g : gulls) {
            // corpul: nasul (+Z) pe directia de zbor; in viraj se inclina spre interiorul cercului
            float yaw = atan2(g.velocity.x, g.velocity.z);
            float bank = (g.state == CIRCLING) ? (g.angularSpeed > 0.0f ? 0.35f : -0.35f) : 0.0f;
            glm::mat4 bodyM = glm::translate(glm::mat4(1.0f), g.position);
            bodyM = glm::rotate(bodyM, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
            bodyM = glm::rotate(bodyM, bank, glm::vec3(0.0f, 0.0f, 1.0f));

            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(bodyM));
            glBindVertexArray(bodyVAO);
            glDrawArrays(GL_TRIANGLES, 0, bodyCount);

            // aripile: rotatie in jurul axei corpului (Z), relativ la corp (transformare ierarhica)
            float flap = glm::radians(35.0f) * sin(flapTime * 7.0f + g.flapPhase);
            glm::mat4 rightWing = glm::rotate(bodyM, flap, glm::vec3(0.0f, 0.0f, 1.0f));
            glm::mat4 leftWing = glm::scale(bodyM, glm::vec3(-1.0f, 1.0f, 1.0f));   // aripa stanga = dreapta in oglinda
            leftWing = glm::rotate(leftWing, flap, glm::vec3(0.0f, 0.0f, 1.0f));

            glBindVertexArray(wingVAO);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(rightWing));
            glDrawArrays(GL_TRIANGLES, 0, wingCount);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(leftWing));
            glDrawArrays(GL_TRIANGLES, 0, wingCount);
        }

        glBindVertexArray(0);
        glEnable(GL_CULL_FACE);
    }

    void Seagulls::cleanup() {
        glDeleteBuffers(1, &bodyVBO);
        glDeleteBuffers(1, &wingVBO);
        glDeleteVertexArrays(1, &bodyVAO);
        glDeleteVertexArrays(1, &wingVAO);
    }
}