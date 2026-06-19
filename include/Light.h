#pragma once
#include <glm/glm.hpp>

// Swiatlo sloneczne wpadajace przez okno - swiatlo kierunkowe (directional light).
// Nie ma pozycji, tylko kierunek padania promieni (jak slonce, ktore jest "w nieskonczonosci").
// Kierunek mozna zmieniac z klawiatury, co symuluje przesuwanie sie slonca po niebie.
struct DirectionalLight {
    glm::vec3 direction = glm::normalize(glm::vec3(-0.4f, -0.7f, -0.3f));
    glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.85f); // cieple, sloneczne swiatlo
    float intensity = 1.0f;
};

// Lampa wewnatrz pokoju - swiatlo punktowe (point light) z zanikiem (attenuation).
// Pozycje i kolor mozna zmieniac w czasie dzialania programu z klawiatury.
struct PointLight {
    glm::vec3 position = glm::vec3(1.5f, 2.2f, 1.0f);
    glm::vec3 color = glm::vec3(1.0f, 0.8f, 0.5f); // ciepla lampa
    float intensity = 1.0f;

    // Wspolczynniki tlumienia swiatla z odlegloscia (typowe wartosci dla pomieszczenia).
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
};
