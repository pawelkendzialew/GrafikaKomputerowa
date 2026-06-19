#pragma once
#include "Mesh.h"
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <vector>
#include <cmath>

// Zestaw funkcji generujacych podstawowe bryly geometryczne (prymitywy).
// Kazda funkcja wypelnia podany Mesh danymi wierzcholkow gotowymi do wyslania na GPU.
// Wspolrzedne UV sa skalowane parametrem tiling, aby tekstury (np. podloga, tapeta)
// mogly sie ladnie powtarzac na duzych powierzchniach.
namespace Geometry {

    // Plaszczyzna (prostokat) lezaca w plaszczyznie XZ, normalna w gore (+Y).
    // Uzywana do podlogi i sufitu. width/depth - wymiary, tiling - powtorzenia tekstury.
    inline void makePlaneXZ(Mesh& mesh, float width, float depth, float tiling = 1.0f, bool flipNormal = false) {
        float hw = width * 0.5f, hd = depth * 0.5f;
        float ny = flipNormal ? -1.0f : 1.0f;
        std::vector<Vertex> v = {
            { -hw, 0.0f, -hd,  0.0f, ny, 0.0f,  0.0f,     0.0f },
            {  hw, 0.0f, -hd,  0.0f, ny, 0.0f,  tiling,   0.0f },
            {  hw, 0.0f,  hd,  0.0f, ny, 0.0f,  tiling,   tiling },
            { -hw, 0.0f,  hd,  0.0f, ny, 0.0f,  0.0f,     tiling },
        };
        std::vector<unsigned int> idx = flipNormal
            ? std::vector<unsigned int>{0, 2, 1, 0, 3, 2}
            : std::vector<unsigned int>{0, 1, 2, 0, 2, 3};
        mesh.upload(v, idx);
    }

    // Plaszczyzna prostopadla, stojaca (uzyteczna do scian) - lezy w plaszczyznie XY,
    // normalna skierowana wzdluz +Z (przed obrotem/translacja przez model matrix).
    inline void makePlaneXY(Mesh& mesh, float width, float height, float tiling = 1.0f) {
        float hw = width * 0.5f, hh = height * 0.5f;
        std::vector<Vertex> v = {
            { -hw, -hh, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,    0.0f },
            {  hw, -hh, 0.0f,  0.0f, 0.0f, 1.0f,  tiling,  0.0f },
            {  hw,  hh, 0.0f,  0.0f, 0.0f, 1.0f,  tiling,  tiling },
            { -hw,  hh, 0.0f,  0.0f, 0.0f, 1.0f,  0.0f,    tiling },
        };
        std::vector<unsigned int> idx = {0, 1, 2, 0, 2, 3};
        mesh.upload(v, idx);
    }

    // Sciana z prostokatnym otworem na okno - generowana jako "rama" zlozona
    // z czterech prostokatow (gora, dol, lewo, prawo otworu). Lezy w plaszczyznie XY.
    inline void makeWallWithWindowHole(Mesh& mesh,
                                        float wallWidth, float wallHeight,
                                        float holeWidth, float holeHeight,
                                        float holeOffsetX, float holeOffsetY,
                                        float tiling = 2.0f)
    {
        float hw = wallWidth * 0.5f, hh = wallHeight * 0.5f;
        float hx0 = holeOffsetX - holeWidth * 0.5f;
        float hx1 = holeOffsetX + holeWidth * 0.5f;
        float hy0 = holeOffsetY - holeHeight * 0.5f;
        float hy1 = holeOffsetY + holeHeight * 0.5f;

        std::vector<Vertex> verts;
        std::vector<unsigned int> idxs;

        auto addQuad = [&](float x0, float y0, float x1, float y1) {
            unsigned int base = (unsigned int)verts.size();
            float u0 = (x0 + hw) / wallWidth * tiling;
            float u1 = (x1 + hw) / wallWidth * tiling;
            float v0 = (y0 + hh) / wallHeight * tiling;
            float v1 = (y1 + hh) / wallHeight * tiling;
            verts.push_back({ x0, y0, 0.0f, 0,0,1, u0, v0 });
            verts.push_back({ x1, y0, 0.0f, 0,0,1, u1, v0 });
            verts.push_back({ x1, y1, 0.0f, 0,0,1, u1, v1 });
            verts.push_back({ x0, y1, 0.0f, 0,0,1, u0, v1 });
            idxs.push_back(base + 0); idxs.push_back(base + 1); idxs.push_back(base + 2);
            idxs.push_back(base + 0); idxs.push_back(base + 2); idxs.push_back(base + 3);
        };

        // Pas dolny (pod otworem)
        addQuad(-hw, -hh, hw, hy0);
        // Pas gorny (nad otworem)
        addQuad(-hw, hy1, hw, hh);
        // Pas lewy (na wysokosci otworu)
        addQuad(-hw, hy0, hx0, hy1);
        // Pas prawy (na wysokosci otworu)
        addQuad(hx1, hy0, hw, hy1);

        mesh.upload(verts, idxs);
    }

    // Prostopadloscian (box) wycentrowany w (0,0,0). Uzywany do mebli, lopatek, ramy okna itp.
    inline void makeBox(Mesh& mesh, float width, float height, float depth, float tiling = 1.0f) {
        float hw = width * 0.5f, hh = height * 0.5f, hd = depth * 0.5f;
        std::vector<Vertex> v;
        std::vector<unsigned int> idx;

        auto face = [&](glm::vec3 n, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
            unsigned int base = (unsigned int)v.size();
            v.push_back({a.x,a.y,a.z, n.x,n.y,n.z, 0.0f, 0.0f});
            v.push_back({b.x,b.y,b.z, n.x,n.y,n.z, tiling, 0.0f});
            v.push_back({c.x,c.y,c.z, n.x,n.y,n.z, tiling, tiling});
            v.push_back({d.x,d.y,d.z, n.x,n.y,n.z, 0.0f, tiling});
            idx.push_back(base+0); idx.push_back(base+1); idx.push_back(base+2);
            idx.push_back(base+0); idx.push_back(base+2); idx.push_back(base+3);
        };

        // +Z
        face({0,0,1},  {-hw,-hh,hd}, {hw,-hh,hd}, {hw,hh,hd}, {-hw,hh,hd});
        // -Z
        face({0,0,-1}, {hw,-hh,-hd}, {-hw,-hh,-hd}, {-hw,hh,-hd}, {hw,hh,-hd});
        // +X
        face({1,0,0},  {hw,-hh,hd}, {hw,-hh,-hd}, {hw,hh,-hd}, {hw,hh,hd});
        // -X
        face({-1,0,0}, {-hw,-hh,-hd}, {-hw,-hh,hd}, {-hw,hh,hd}, {-hw,hh,-hd});
        // +Y
        face({0,1,0},  {-hw,hh,hd}, {hw,hh,hd}, {hw,hh,-hd}, {-hw,hh,-hd});
        // -Y
        face({0,-1,0}, {-hw,-hh,-hd}, {hw,-hh,-hd}, {hw,-hh,hd}, {-hw,-hh,hd});

        mesh.upload(v, idx);
    }

    // Walec wzdluz osi Y, wycentrowany w (0,0,0). Uzywany np. na trzon lampy/wentylatora.
    inline void makeCylinder(Mesh& mesh, float radius, float height, int segments = 24, float tiling = 1.0f) {
        std::vector<Vertex> v;
        std::vector<unsigned int> idx;
        float hh = height * 0.5f;

        // boczna powierzchnia
        for (int i = 0; i <= segments; ++i) {
            float t = (float)i / segments;
            float angle = t * glm::two_pi<float>();
            float x = cos(angle) * radius;
            float z = sin(angle) * radius;
            glm::vec3 n = glm::normalize(glm::vec3(x, 0.0f, z));
            v.push_back({ x, -hh, z, n.x, n.y, n.z, t * tiling, 0.0f });
            v.push_back({ x,  hh, z, n.x, n.y, n.z, t * tiling, tiling });
        }
        for (int i = 0; i < segments; ++i) {
            unsigned int a = i * 2, b = i * 2 + 1, c = (i + 1) * 2, d = (i + 1) * 2 + 1;
            idx.push_back(a); idx.push_back(c); idx.push_back(b);
            idx.push_back(b); idx.push_back(c); idx.push_back(d);
        }

        // gorna i dolna podstawa (proste wachlarze trojkatow)
        unsigned int topCenter = (unsigned int)v.size();
        v.push_back({0, hh, 0, 0,1,0, 0.5f, 0.5f});
        unsigned int topStart = (unsigned int)v.size();
        for (int i = 0; i <= segments; ++i) {
            float t = (float)i / segments;
            float angle = t * glm::two_pi<float>();
            v.push_back({ cos(angle)*radius, hh, sin(angle)*radius, 0,1,0,
                           0.5f + cos(angle)*0.5f, 0.5f + sin(angle)*0.5f });
        }
        for (int i = 0; i < segments; ++i) {
            idx.push_back(topCenter); idx.push_back(topStart + i); idx.push_back(topStart + i + 1);
        }

        unsigned int botCenter = (unsigned int)v.size();
        v.push_back({0, -hh, 0, 0,-1,0, 0.5f, 0.5f});
        unsigned int botStart = (unsigned int)v.size();
        for (int i = 0; i <= segments; ++i) {
            float t = (float)i / segments;
            float angle = t * glm::two_pi<float>();
            v.push_back({ cos(angle)*radius, -hh, sin(angle)*radius, 0,-1,0,
                           0.5f + cos(angle)*0.5f, 0.5f + sin(angle)*0.5f });
        }
        for (int i = 0; i < segments; ++i) {
            idx.push_back(botCenter); idx.push_back(botStart + i + 1); idx.push_back(botStart + i);
        }

        mesh.upload(v, idx);
    }

    // Kula UV wycentrowana w (0,0,0). Uzywana do globusa na biurku.
    inline void makeSphere(Mesh& mesh, float radius, int stacks = 24, int slices = 24) {
        std::vector<Vertex> v;
        std::vector<unsigned int> idx;

        for (int i = 0; i <= stacks; ++i) {
            float phi = glm::pi<float>() * (float)i / stacks; // 0..pi
            float y = cos(phi) * radius;
            float r = sin(phi) * radius;
            for (int j = 0; j <= slices; ++j) {
                float theta = glm::two_pi<float>() * (float)j / slices; // 0..2pi
                float x = cos(theta) * r;
                float z = sin(theta) * r;
                glm::vec3 n = glm::normalize(glm::vec3(x, y, z));
                float u = (float)j / slices;
                float vTex = (float)i / stacks;
                v.push_back({ x, y, z, n.x, n.y, n.z, u, vTex });
            }
        }
        for (int i = 0; i < stacks; ++i) {
            for (int j = 0; j < slices; ++j) {
                unsigned int a = i * (slices + 1) + j;
                unsigned int b = a + slices + 1;
                idx.push_back(a); idx.push_back(b); idx.push_back(a + 1);
                idx.push_back(a + 1); idx.push_back(b); idx.push_back(b + 1);
            }
        }
        mesh.upload(v, idx);
    }
}
