#include "Rain.hpp"
#include <cstdlib>

namespace gps {

    float Rain::random01() {
        return (float)rand() / (float)RAND_MAX;
    }

    // picatura noua: undeva in cutia din jurul camerei; sus (cand reapare) sau oriunde (la pornire)
    void Rain::respawn(Drop& drop, const glm::vec3& cameraPos, bool anywhereInHeight) {
        drop.position.x = cameraPos.x + (random01() - 0.5f) * areaSize;
        drop.position.z = cameraPos.z + (random01() - 0.5f) * areaSize;
        if (anywhereInHeight)
            drop.position.y = cameraPos.y + (random01() - 0.5f) * height;
        else
            drop.position.y = cameraPos.y + height * 0.5f + random01() * 2.0f;
        drop.speed = 9.0f + random01() * 3.0f;   // 9..12 m/s - viteza reala de cadere a unei picaturi
    }

    void Rain::init(int count, float areaSize, float height) {
        this->areaSize = areaSize;
        this->height = height;

        drops.resize(count);
        lineVertices.assign(count * 6, 0.0f);
        glm::vec3 start = glm::vec3(0.0f, 10.0f, 0.0f);
        for (Drop& d : drops)
            respawn(d, start, true);

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        // GL_DYNAMIC_DRAW: continutul se schimba la fiecare cadru
        glBufferData(GL_ARRAY_BUFFER, lineVertices.size() * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void Rain::update(float dt, const glm::vec3& cameraPos, const glm::vec3& wind) {
        float half = areaSize * 0.5f;

        for (size_t i = 0; i < drops.size(); i++) {
            Drop& d = drops[i];
            glm::vec3 velocity = glm::vec3(wind.x, -d.speed, wind.z);
            d.position += velocity * dt;

            // a iesit pe jos din cutie sau a ajuns in mare -> reapare sus
            if (d.position.y < cameraPos.y - height * 0.5f || d.position.y < 0.0f)
                respawn(d, cameraPos, false);

            // camera s-a mutat: picaturile ramase in urma trec in partea opusa a cutiei (ploaie "infinita")
            if (d.position.x < cameraPos.x - half) d.position.x += areaSize;
            if (d.position.x > cameraPos.x + half) d.position.x -= areaSize;
            if (d.position.z < cameraPos.z - half) d.position.z += areaSize;
            if (d.position.z > cameraPos.z + half) d.position.z -= areaSize;

            // linia: de la picatura inapoi pe drumul parcurs in 0.04 s (urma de miscare, inclinata de vant)
            glm::vec3 tail = d.position - velocity * 0.04f;
            lineVertices[i * 6 + 0] = d.position.x;
            lineVertices[i * 6 + 1] = d.position.y;
            lineVertices[i * 6 + 2] = d.position.z;
            lineVertices[i * 6 + 3] = tail.x;
            lineVertices[i * 6 + 4] = tail.y;
            lineVertices[i * 6 + 5] = tail.z;
        }

        // trimitem pozitiile noi pe GPU
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, lineVertices.size() * sizeof(float), lineVertices.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void Rain::draw() {
        glBindVertexArray(VAO);
        glDrawArrays(GL_LINES, 0, (GLsizei)(drops.size() * 2));
        glBindVertexArray(0);
    }

    void Rain::cleanup() {
        glDeleteBuffers(1, &VBO);
        glDeleteVertexArrays(1, &VAO);
    }
}