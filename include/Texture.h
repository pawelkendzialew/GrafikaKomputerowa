#pragma once
#include <glad/glad.h>
#include <string>
#include <iostream>
#include <stb_image.h>

// Wczytuje plik obrazu z dysku i tworzy z niego tekstu OpenGL (GL_TEXTURE_2D).
// Zwraca ID tekstury, ktore mozna podbindowac przed rysowaniem (glBindTexture).
// Jesli plik sie nie wczyta (np. brakuje go w folderze textures/), wypisuje blad
// i zwraca teksture 1x1 w jednolitym szarym kolorze, zeby program sie nie wywalil.
inline unsigned int loadTexture(const std::string& path, bool srgb = false) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrComponents, 0);

    if (data) {
        GLenum internalFormat, dataFormat;
        if (nrComponents == 1) { internalFormat = dataFormat = GL_RED; }
        else if (nrComponents == 3) { internalFormat = srgb ? GL_SRGB : GL_RGB; dataFormat = GL_RGB; }
        else { internalFormat = srgb ? GL_SRGB_ALPHA : GL_RGBA; dataFormat = GL_RGBA; }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, dataFormat, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cerr << "OSTRZEZENIE: nie mozna wczytac tekstury: " << path
                  << " -- uzywam zastepczego szarego koloru.\n";
        unsigned char gray[3] = { 180, 180, 180 };
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, gray);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    return textureID;
}
