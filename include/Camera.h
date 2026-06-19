#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Prosta kamera w stylu FPS: pozycja + kierunek patrzenia liczony z yaw/pitch.
// Pozwala "chodzic" po pokoju za pomoca WASD i rozgladac sie myszka.
class Camera {
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw;
    float Pitch;

    float MovementSpeed;
    float MouseSensitivity;
    float Fov;

    Camera(glm::vec3 position = glm::vec3(0.0f, 1.6f, 4.0f),
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float yaw = -90.0f, float pitch = 0.0f)
        : Position(position), WorldUp(up), Yaw(yaw), Pitch(pitch),
          Front(glm::vec3(0.0f, 0.0f, -1.0f)),
          MovementSpeed(2.5f), MouseSensitivity(0.1f), Fov(60.0f)
    {
        updateVectors();
    }

    glm::mat4 GetViewMatrix() const {
        return glm::lookAt(Position, Position + Front, Up);
    }

    enum Movement { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };

    void ProcessKeyboard(Movement direction, float deltaTime) {
        float velocity = MovementSpeed * deltaTime;
        if (direction == FORWARD)  Position += Front * velocity;
        if (direction == BACKWARD) Position -= Front * velocity;
        if (direction == LEFT)     Position -= Right * velocity;
        if (direction == RIGHT)    Position += Right * velocity;
        if (direction == UP)       Position += WorldUp * velocity;
        if (direction == DOWN)     Position -= WorldUp * velocity;

        // Proste ograniczenie, zeby nie wyjsc z pokoju (pokoj to kostka 10x6x10
        // wycentrowana w (0, ., 0) - patrz Room.h). Margines 0.4 od scian.
        const float limit = 4.6f;
        if (Position.x >  limit) Position.x =  limit;
        if (Position.x < -limit) Position.x = -limit;
        if (Position.z >  limit) Position.z =  limit;
        if (Position.z < -limit) Position.z = -limit;
        if (Position.y < 0.3f)   Position.y = 0.3f;
        if (Position.y > 5.4f)   Position.y = 5.4f;
    }

    void ProcessMouseMovement(float xoffset, float yoffset) {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw   += xoffset;
        Pitch += yoffset;

        if (Pitch > 89.0f)  Pitch = 89.0f;
        if (Pitch < -89.0f) Pitch = -89.0f;

        updateVectors();
    }

private:
    void updateVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up    = glm::normalize(glm::cross(Right, Front));
    }
};
