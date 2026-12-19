#ifndef MESH_H
#define MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "shader_s.h"

#include <string>
#include <vector>
#include <cstddef> // per offsetof [Slide 9.2 - pagina 17]

// Struttura di un singolo vertice della mesh [Slide 9.2 - pagina 12]
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

// Struttura di una texture associata alla mesh [Slide 9.2 - pagina 12]
struct Texture {
    unsigned int id;
    std::string type;
    std::string path;
};

// Classe Mesh: rappresenta una singola entita' disegnabile [Slide 9.2 - pagine 13-19]
class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    glm::vec3 diffuseColor; // Colore diffuso (Kd) letto dal file .mtl esportato da Blender
    unsigned int VAO;

    Mesh(std::vector<Vertex> vertices,
        std::vector<unsigned int> indices,
        std::vector<Texture> textures,
        glm::vec3 diffuseColor = glm::vec3(1.0f))
    {
        this->vertices = vertices;
        this->indices = indices;
        this->textures = textures;
        this->diffuseColor = diffuseColor;

        setupMesh();
    }

    // Attiva eventuali texture (texture_diffuseN / texture_specularN), invia il colore materiale e disegna [Slide 9.2 - pagine 18-19]
    void Draw(Shader& shader)
    {
        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;

        for (unsigned int i = 0; i < textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i);
            std::string number;
            std::string name = textures[i].type;

            if (name == "texture_diffuse")
                number = std::to_string(diffuseNr++);
            else if (name == "texture_specular")
                number = std::to_string(specularNr++);

            shader.setInt(("material." + name + number).c_str(), static_cast<int>(i));
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }

        // Indica allo shader se usare una texture o il colore solido Kd del materiale
        shader.setBool("hasDiffuseTexture", diffuseNr > 1);
        shader.setVec3("materialColor", diffuseColor);

        // Disegno indicizzato della mesh [Slide 9.2 - pagina 19]
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        // Ripristina la texture unit di default
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO, EBO;

    // Configura VAO, VBO, EBO e attributi (0: Pos, 1: Normal, 2: TexCoords) [Slide 9.2 - pagine 15-17]
    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        // Attributo 0: Posizione
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

        // Attributo 1: Normale
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        // Attributo 2: Coordinate Texture
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};

#endif