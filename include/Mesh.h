#pragma once
#include <glad/glad.h>
#include <vector>

// Wierzcholek: pozycja, normalna (do oswietlenia), wspolrzedne tekstury UV.
struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
};

// Mesh przechowuje bufor wierzcholkow/indeksow na GPU (VAO/VBO/EBO)
// i wie jak narysowac sam siebie. Kazdy obiekt sceny (sciana, lopatka
// wentylatora, kula globusa...) jest jednym Mesh.
class Mesh {
public:
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    GLsizei indexCount = 0;

    Mesh() = default;

    void upload(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
        indexCount = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // layout: 0 = pozycja (vec3), 1 = normalna (vec3), 2 = UV (vec2)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, px));
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nx));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, u));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    void draw() const {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }
};
