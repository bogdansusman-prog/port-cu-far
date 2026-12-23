#include "Water.hpp"
#include <vector>

namespace gps {

    void Water::init(float size, int resolution) {
        std::vector<float> vertices;   // doar pozitii: x, y, z
        std::vector<GLuint> indices;

        float step = size / resolution;
        float half = size / 2.0f;

        // (resolution + 1) x (resolution + 1) varfuri, toate la y = 0 (nivelul marii)
        for (int j = 0; j <= resolution; j++) {
            for (int i = 0; i <= resolution; i++) {
                vertices.push_back(-half + i * step);
                vertices.push_back(0.0f);
                vertices.push_back(-half + j * step);
            }
        }

        // fiecare patratel = 2 triunghiuri, in ordine CCW vazute de sus (normala in sus)
        int row = resolution + 1;
        for (int j = 0; j < resolution; j++) {
            for (int i = 0; i < resolution; i++) {
                GLuint v0 = j * row + i;
                GLuint v1 = v0 + 1;
                GLuint v2 = v0 + row;
                GLuint v3 = v2 + 1;
                indices.insert(indices.end(), { v0, v2, v1,  v1, v2, v3 });
            }
        }
        indexCount = (GLsizei)indices.size();

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

        // atributul 0 = pozitia (vec3)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glBindVertexArray(0);
    }

    void Water::draw() {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void Water::cleanup() {
        glDeleteBuffers(1, &EBO);
        glDeleteBuffers(1, &VBO);
        glDeleteVertexArrays(1, &VAO);
    }
}