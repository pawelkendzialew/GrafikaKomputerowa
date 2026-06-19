// =============================================================================
//  Projekt: "Pokoj z oknem" - grafika komputerowa, OpenGL
// -----------------------------------------------------------------------------
//  Zalozenia zrealizowane w tym programie:
//   1) Animowany model 3D z minimum trzema niezaleznymi obiektami:
//        - wentylator sufitowy (rotacja lopatek),
//        - zaslony (animacja "powiewu" - przesuniecie wierzcholkow w czasie),
//        - obracajacy sie globus / lampka na biurku.
//   2) Bryly z nalozona tekstura oraz dwa zamodelowane zrodla swiatla:
//        - swiatlo sloneczne wpadajace przez okno (directional light),
//        - lampa wewnatrz pokoju (point light).
//   3) Interakcja z uzytkownikiem z klawiatury:
//        - poruszanie kamera (WASD + mysz),
//        - zmiana kierunku/koloru/intensywnosci swiatla slonecznego,
//        - zmiana pozycji/koloru/intensywnosci lampy,
//        - start/stop animacji.
// =============================================================================

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <algorithm>

#include "Shader.h"
#include "Camera.h"
#include "Mesh.h"
#include "Geometry.h"
#include "Texture.h"
#include "Light.h"

// ----------------------------------------------------------------------------
//  Konfiguracja okna i stan globalny potrzebny w callbackach GLFW
// ----------------------------------------------------------------------------
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 1.6f, 3.5f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
bool mouseCaptured = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

DirectionalLight sun;
PointLight lamp;

bool animationsPaused = false;
bool curtainsOpen = false;     // stan zaslon - rozsuwane/zasuwane
float curtainOpenAmount = 0.0f; // 0 = zasuniete, 1 = rozsuniete (animowane plynnie)

// ----------------------------------------------------------------------------
//  Deklaracje funkcji callback
// ----------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void processInput(GLFWwindow* window);
void printControls();

int main() {
    // ---------------- Inicjalizacja GLFW + okno + kontekst OpenGL 3.3 core ----------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Pokoj z oknem - projekt OpenGL", nullptr, nullptr);
    if (!window) {
        std::cerr << "Nie udalo sie utworzyc okna GLFW\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Nie udalo sie zaladowac GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ---------------- Shadery ----------------
    Shader phongShader("shaders/phong.vert", "shaders/phong.frag");
    Shader glassShader("shaders/glass.vert", "shaders/glass.frag");

    // ---------------- Tekstury ----------------
    // UWAGA: pliki ponizej trzeba wgrac do folderu textures/ (patrz README.md).
    unsigned int texFloor   = loadTexture("textures/floor.jpg");
    unsigned int texWall    = loadTexture("textures/wall.jpg");
    unsigned int texCeiling = loadTexture("textures/ceiling.jpg");
    unsigned int texWood    = loadTexture("textures/wood.jpg");      // rama okna, mebel, trzon wentylatora
    unsigned int texFabric  = loadTexture("textures/fabric.jpg");    // zaslony
    unsigned int texMetal   = loadTexture("textures/metal.jpg");     // lopatki wentylatora, lampa
    unsigned int texGlobe   = loadTexture("textures/globe.jpg");     // mapa swiata na globusie
    unsigned int texOutside = loadTexture("textures/outside_view.jpg"); // widok za oknem (niebo/krajobraz)

    // ---------------- Geometria sceny ----------------
    const float ROOM_W = 10.0f, ROOM_H = 6.0f, ROOM_D = 10.0f;
    const float WIN_W = 3.0f, WIN_H = 2.2f;

    Mesh floorMesh, ceilingMesh;
    Geometry::makePlaneXZ(floorMesh, ROOM_W, ROOM_D, 4.0f, false);
    Geometry::makePlaneXZ(ceilingMesh, ROOM_W, ROOM_D, 4.0f, true);

    Mesh wallBack, wallFront, wallLeft, wallRight;
    Geometry::makeWallWithWindowHole(wallBack, ROOM_W, ROOM_H, WIN_W, WIN_H, 0.0f, 0.3f, 3.0f);
    Geometry::makePlaneXY(wallFront, ROOM_W, ROOM_H, 3.0f);
    Geometry::makePlaneXY(wallLeft, ROOM_D, ROOM_H, 3.0f);
    Geometry::makePlaneXY(wallRight, ROOM_D, ROOM_H, 3.0f);

    Mesh windowGlass;
    Geometry::makePlaneXY(windowGlass, WIN_W, WIN_H, 1.0f);

    // "Widok za oknem" - plaszczyzna z WLASNA TEKSTURA (zdjeciem widoku, np. nieba/krajobrazu),
    // umieszczona kawalek za tylna sciana. Widoczna tylko przez otwor okienny (reszte zaslania
    // sciana). Rozmiar dopasowany do proporcji otworu okiennego, zeby zdjecie sie nie zniekszta lcalo.
    Mesh skyView;
    Geometry::makePlaneXY(skyView, WIN_W, WIN_H, 1.0f);

    // Rama okna - CZTERY WASKIE BELKI tworzace obwodke wokol otworu (gora/dol/lewo/prawo),
    // a nie jeden pelny blok - dzieki temu srodek otworu zostaje odkryty i widac przez szybe.
    const float frameThickness = 0.12f; // szerokosc samej belki ramy
    const float frameDepth = 0.08f;     // glebokosc (jak daleko rama wystaje od sciany)
    Mesh windowFrameTop, windowFrameBottom, windowFrameLeft, windowFrameRight;
    Geometry::makeBox(windowFrameTop,    WIN_W + frameThickness * 2.0f, frameThickness, frameDepth, 1.0f);
    Geometry::makeBox(windowFrameBottom, WIN_W + frameThickness * 2.0f, frameThickness, frameDepth, 1.0f);
    Geometry::makeBox(windowFrameLeft,   frameThickness, WIN_H + frameThickness * 2.0f, frameDepth, 1.0f);
    Geometry::makeBox(windowFrameRight,  frameThickness, WIN_H + frameThickness * 2.0f, frameDepth, 1.0f);

    // Wentylator: trzon (cylinder) + 3 lopatki (plaskie boxy)
    Mesh fanHub, fanBlade;
    Geometry::makeCylinder(fanHub, 0.08f, 0.3f, 16, 1.0f);
    Geometry::makeBox(fanBlade, 0.9f, 0.04f, 0.18f, 1.0f);

    // Zaslony - dwa plaskie panele po bokach okna
    Mesh curtainMesh;
    Geometry::makePlaneXY(curtainMesh, 1.0f, WIN_H + 0.4f, 1.0f);

    // Globus na biurku: podstawa (cylinder) + kula
    Mesh globeBase, globeSphere, deskTop, deskLeg;
    Geometry::makeCylinder(globeBase, 0.18f, 0.08f, 20, 1.0f);
    Geometry::makeSphere(globeSphere, 0.25f, 24, 24);
    Geometry::makeBox(deskTop, 1.4f, 0.06f, 0.7f, 1.0f);
    Geometry::makeBox(deskLeg, 0.06f, 0.7f, 0.06f, 1.0f);

    // Lampa stojaca (point light source jako obiekt): podstawa + trzon + abazur (kula)
    Mesh lampBase, lampPole, lampShade;
    Geometry::makeCylinder(lampBase, 0.22f, 0.05f, 20, 1.0f);
    Geometry::makeCylinder(lampPole, 0.03f, 1.6f, 12, 1.0f);
    Geometry::makeSphere(lampShade, 0.2f, 16, 16);

    printControls();

    // ----------------------------------------------------------------------------
    //  Glowna petla renderowania
    // ----------------------------------------------------------------------------
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // --- Aktualizacja animacji (jesli nie zapauzowane) ---
        static float fanAngle = 0.0f;
        static float globeAngle = 0.0f;
        if (!animationsPaused) {
            fanAngle += deltaTime * 180.0f;       // stopnie/sek - obrot lopatek
            globeAngle += deltaTime * 30.0f;      // wolniejszy obrot globusa
        }
        // Plynne rozsuwanie/zasuwanie zaslon niezaleznie od pauzy animacji (to reakcja na input, nie "animacja ciagla")
        float target = curtainsOpen ? 1.0f : 0.0f;
        curtainOpenAmount += (target - curtainOpenAmount) * std::min(1.0f, deltaTime * 3.0f);

        // --- Czyszczenie ekranu ---
        glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Fov),
                                                 (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();

        // ---------------- Rysowanie obiektow oswietlonych (phongShader) ----------------
        phongShader.use();
        phongShader.setMat4("projection", projection);
        phongShader.setMat4("view", view);
        phongShader.setVec3("viewPos", camera.Position);

        phongShader.setVec3("sunDirection", sun.direction);
        phongShader.setVec3("sunColor", sun.color);
        phongShader.setFloat("sunIntensity", sun.intensity);

        phongShader.setVec3("lampPosition", lamp.position);
        phongShader.setVec3("lampColor", lamp.color);
        phongShader.setFloat("lampIntensity", lamp.intensity);
        phongShader.setFloat("lampConstant", lamp.constant);
        phongShader.setFloat("lampLinear", lamp.linear);
        phongShader.setFloat("lampQuadratic", lamp.quadratic);

        phongShader.setVec3("ambientColor", glm::vec3(0.06f, 0.06f, 0.08f));
        phongShader.setFloat("shininess", 32.0f);

        glActiveTexture(GL_TEXTURE0);
        phongShader.setInt("diffuseTexture", 0);

        // Funkcja pomocnicza do rysowania jednego mesha z dana macierza modelu i tekstura
        auto drawMesh = [&](Mesh& mesh, const glm::mat4& model, unsigned int texture) {
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));
            phongShader.setMat4("model", model);
            glUniformMatrix3fv(glGetUniformLocation(phongShader.ID, "normalMatrix"), 1, GL_FALSE, &normalMat[0][0]);
            glBindTexture(GL_TEXTURE_2D, texture);
            mesh.draw();
        };

        // --- Podloga i sufit ---
        drawMesh(floorMesh, glm::mat4(1.0f), texFloor);
        drawMesh(ceilingMesh, glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ROOM_H, 0.0f)), texCeiling);

        // --- Sciany ---
        drawMesh(wallBack, glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ROOM_H * 0.5f, -ROOM_D * 0.5f)), texWall);
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ROOM_H * 0.5f, ROOM_D * 0.5f));
            m = glm::rotate(m, glm::radians(180.0f), glm::vec3(0, 1, 0));
            drawMesh(wallFront, m, texWall);
        }
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(-ROOM_W * 0.5f, ROOM_H * 0.5f, 0.0f));
            m = glm::rotate(m, glm::radians(90.0f), glm::vec3(0, 1, 0));
            drawMesh(wallLeft, m, texWall);
        }
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_W * 0.5f, ROOM_H * 0.5f, 0.0f));
            m = glm::rotate(m, glm::radians(-90.0f), glm::vec3(0, 1, 0));
            drawMesh(wallRight, m, texWall);
        }

        // --- Rama okna: cztery waskie belki wokol otworu, srodek pozostaje odkryty ---
        // (otwor w scianie ma srodek w (0, ROOM_H*0.5 + 0.3, -ROOM_D*0.5), wymiary WIN_W x WIN_H)
        {
            float winCenterY = ROOM_H * 0.5f + 0.3f;
            float winCenterZ = -ROOM_D * 0.5f;

            // gorna belka
            glm::mat4 top = glm::translate(glm::mat4(1.0f),
                glm::vec3(0.0f, winCenterY + WIN_H * 0.5f + frameThickness * 0.5f, winCenterZ));
            drawMesh(windowFrameTop, top, texWood);

            // dolna belka
            glm::mat4 bottom = glm::translate(glm::mat4(1.0f),
                glm::vec3(0.0f, winCenterY - WIN_H * 0.5f - frameThickness * 0.5f, winCenterZ));
            drawMesh(windowFrameBottom, bottom, texWood);

            // lewa belka
            glm::mat4 left = glm::translate(glm::mat4(1.0f),
                glm::vec3(-WIN_W * 0.5f - frameThickness * 0.5f, winCenterY, winCenterZ));
            drawMesh(windowFrameLeft, left, texWood);

            // prawa belka
            glm::mat4 right = glm::translate(glm::mat4(1.0f),
                glm::vec3(WIN_W * 0.5f + frameThickness * 0.5f, winCenterY, winCenterZ));
            drawMesh(windowFrameRight, right, texWood);
        }

        // --- Wentylator sufitowy (trzon + 3 lopatki obracajace sie wokol osi Y) ---
        glm::vec3 fanPos = glm::vec3(0.0f, ROOM_H - 0.25f, 0.0f);
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), fanPos);
            drawMesh(fanHub, m, texMetal);

            for (int i = 0; i < 3; ++i) {
                float bladeAngle = fanAngle + i * 120.0f;
                glm::mat4 bm = glm::translate(glm::mat4(1.0f), fanPos);
                bm = glm::rotate(bm, glm::radians(bladeAngle), glm::vec3(0, 1, 0));
                bm = glm::translate(bm, glm::vec3(0.5f, 0.0f, 0.0f));
                drawMesh(fanBlade, bm, texMetal);
            }
        }

        // --- Biurko z globusem (niezalezna animacja obrotu globusa) ---
        glm::vec3 deskPos = glm::vec3(3.2f, 0.0f, -3.0f);
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), deskPos + glm::vec3(0.0f, 0.7f, 0.0f));
            drawMesh(deskTop, m, texWood);

            glm::vec3 legOffsets[4] = {
                {0.6f, 0.35f, 0.3f}, {-0.6f, 0.35f, 0.3f}, {0.6f, 0.35f, -0.3f}, {-0.6f, 0.35f, -0.3f}
            };
            for (auto& off : legOffsets) {
                glm::mat4 lm = glm::translate(glm::mat4(1.0f), deskPos + off);
                drawMesh(deskLeg, lm, texWood);
            }

            glm::mat4 gb = glm::translate(glm::mat4(1.0f), deskPos + glm::vec3(0.0f, 0.77f, 0.0f));
            drawMesh(globeBase, gb, texWood);

            glm::mat4 gs = glm::translate(glm::mat4(1.0f), deskPos + glm::vec3(0.0f, 1.05f, 0.0f));
            gs = glm::rotate(gs, glm::radians(23.5f), glm::vec3(0, 0, 1)); // nachylenie osi ziemskiej :)
            gs = glm::rotate(gs, glm::radians(globeAngle), glm::vec3(0, 1, 0));
            drawMesh(globeSphere, gs, texGlobe);
        }

        // --- Lampa stojaca (zrodlo point light, widoczna jako obiekt) ---
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(lamp.position.x, 0.0f, lamp.position.z));
            drawMesh(lampBase, m, texMetal);

            glm::mat4 pm = glm::translate(glm::mat4(1.0f),
                glm::vec3(lamp.position.x, lamp.position.y * 0.5f, lamp.position.z));
            pm = glm::scale(pm, glm::vec3(1.0f, lamp.position.y / 1.6f, 1.0f));
            drawMesh(lampPole, pm, texMetal);

            glm::mat4 sm = glm::translate(glm::mat4(1.0f), lamp.position);
            drawMesh(lampShade, sm, texMetal);
        }

        // --- Zaslony (dwa panele rozsuwane od krawedzi okna na boki) ---
        {
            float closedX = WIN_W * 0.5f + 0.1f;   // pozycja gdy zaslony zaslaniaja okno
            float openX   = WIN_W * 0.5f + 0.85f;  // pozycja gdy zaslony sa rozsuniete (odsuniete od okna)
            float x = closedX + (openX - closedX) * curtainOpenAmount;

            float wave = sin((float)glfwGetTime() * 1.5f) * 0.03f * (1.0f - curtainOpenAmount * 0.5f);

            glm::mat4 left = glm::translate(glm::mat4(1.0f),
                glm::vec3(-x + wave, ROOM_H * 0.5f + 0.3f, -ROOM_D * 0.5f + 0.05f));
            drawMesh(curtainMesh, left, texFabric);

            glm::mat4 right = glm::translate(glm::mat4(1.0f),
                glm::vec3(x - wave, ROOM_H * 0.5f + 0.3f, -ROOM_D * 0.5f + 0.05f));
            drawMesh(curtainMesh, right, texFabric);
        }

        // ---------------- "Widok za oknem" - wlasne zdjecie (niebo/krajobraz), za szyba ----------------
        // Plaszczyzna z tekstura, widoczna tylko przez otwor okienny (reszte zaslania sciana).
        // Rysowana tym samym phongShader co inne obiekty, zeby tekstura byla widoczna normalnie
        // (lekko oswietlona, ale to nie szkodzi - wyglada jak naturalne swiatlo z zewnatrz).
        phongShader.use();
        glm::mat4 skyModel = glm::translate(glm::mat4(1.0f),
            glm::vec3(0.0f, ROOM_H * 0.5f + 0.3f, -ROOM_D * 0.5f - 0.03f));
        drawMesh(skyView, skyModel, texOutside);

        // ---------------- Szyba okienna (przezroczysta, rysowana na koniec) ----------------
        glassShader.use();
        glassShader.setMat4("projection", projection);
        glassShader.setMat4("view", view);
        glm::mat4 glassModel = glm::translate(glm::mat4(1.0f),
            glm::vec3(0.0f, ROOM_H * 0.5f + 0.3f, -ROOM_D * 0.5f + 0.02f));
        glassShader.setMat4("model", glassModel);
        glassShader.setVec3("glassColor", glm::vec3(0.6f, 0.8f, 0.95f));
        glassShader.setFloat("glassAlpha", 0.25f);
        windowGlass.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

// ----------------------------------------------------------------------------
//  Obsluga klawiatury - sterowanie kamera oraz parametrami swiatel/animacji
// ----------------------------------------------------------------------------
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // --- Ruch kamery ---
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(Camera::FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(Camera::BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(Camera::LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(Camera::RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camera.ProcessKeyboard(Camera::DOWN, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.ProcessKeyboard(Camera::UP, deltaTime);

    // --- Swiatlo sloneczne: kierunek (strzalki), intensywnosc ([ ]) ---
    float rotSpeed = 0.6f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        glm::mat4 r = glm::rotate(glm::mat4(1.0f), rotSpeed, glm::vec3(0, 1, 0));
        sun.direction = glm::mat3(r) * sun.direction;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        glm::mat4 r = glm::rotate(glm::mat4(1.0f), -rotSpeed, glm::vec3(0, 1, 0));
        sun.direction = glm::mat3(r) * sun.direction;
    }
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        glm::mat4 r = glm::rotate(glm::mat4(1.0f), rotSpeed, glm::vec3(1, 0, 0));
        sun.direction = glm::normalize(glm::mat3(r) * sun.direction);
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        glm::mat4 r = glm::rotate(glm::mat4(1.0f), -rotSpeed, glm::vec3(1, 0, 0));
        sun.direction = glm::normalize(glm::mat3(r) * sun.direction);
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)
        sun.intensity = std::max(0.0f, sun.intensity - deltaTime * 1.0f);
    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS)
        sun.intensity = std::min(3.0f, sun.intensity + deltaTime * 1.0f);

    // --- Lampa: intensywnosc (1/2), pozycja XZ (I/K/J/L), wysokosc (U/H), kolor (3/4/5) ---
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
        lamp.intensity = std::max(0.0f, lamp.intensity - deltaTime * 1.0f);
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
        lamp.intensity = std::min(5.0f, lamp.intensity + deltaTime * 1.0f);

    float moveSpeed = 1.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) lamp.position.z -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) lamp.position.z += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) lamp.position.x -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) lamp.position.x += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) lamp.position.y = std::min(5.0f, lamp.position.y + moveSpeed);
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) lamp.position.y = std::max(0.5f, lamp.position.y - moveSpeed);

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) lamp.color = glm::vec3(1.0f, 0.8f, 0.5f);  // ciepla
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) lamp.color = glm::vec3(0.6f, 0.8f, 1.0f);  // chlodna
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) lamp.color = glm::vec3(1.0f, 1.0f, 1.0f);  // neutralna

    // --- Zaslony: otworz/zamknij (C), animacje: pauza (SPACJA) ---
    static bool cPressedLast = false;
    bool cPressed = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
    if (cPressed && !cPressedLast) curtainsOpen = !curtainsOpen;
    cPressedLast = cPressed;

    static bool spacePressedLast = false;
    bool spacePressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spacePressed && !spacePressedLast) animationsPaused = !animationsPaused;
    spacePressedLast = spacePressed;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // odwrocone, bo wspolrzedne Y rosna w dol ekranu
    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void printControls() {
    std::cout <<
        "=================== STEROWANIE ===================\n"
        " W A S D       - poruszanie kamera (chodzenie)\n"
        " Q / E         - kamera w dol / w gore\n"
        " mysz          - rozglad (kamera FPS)\n"
        " strzalki      - kierunek swiatla slonecznego (lewo/prawo/gora/dol)\n"
        " [ / ]         - intensywnosc slonca: zmniejsz / zwieksz\n"
        " I J K L       - przesuwanie lampy w plaszczyznie pokoju\n"
        " U / H         - wysokosc lampy: w gore / w dol\n"
        " 1 / 2         - intensywnosc lampy: zmniejsz / zwieksz\n"
        " 3 / 4 / 5     - kolor lampy: cieply / chlodny / neutralny\n"
        " C             - rozsun / zasun zaslony\n"
        " SPACJA        - pauza / wznowienie animacji (wentylator, globus)\n"
        " ESC           - wyjscie z programu\n"
        "====================================================\n";
}
