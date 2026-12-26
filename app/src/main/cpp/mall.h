#pragma once

#include <GLES3/gl3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

struct MallBatch {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertices = 0;
};

struct MallScene {
    struct Bulb {
        V position;
        V color;
        float phase;
    };

    MallBatch slide;
    MallBatch mall;
    MallBatch bulbs;
    MallBatch figure;
    std::vector<float> slideData;
    std::vector<float> mallData;
    std::vector<float> bulbData;
    std::vector<float> figureData;
    std::vector<Bulb> lights;

    static constexpr float slideX = -94.f;
    static constexpr float slideY = 7.f;
    static constexpr float slideZ = -94.f;

    static void vertex(std::vector<float>& out, V p, V c) {
        out.insert(out.end(), {p.x, p.y, p.z, 0, 0, c.x, c.y, c.z});
    }

    static void box(std::vector<float>& out, V origin, V center, V size, V color, float angleX = 0) {
        const float hx = size.x * .5f, hy = size.y * .5f, hz = size.z * .5f;
        const V corners[8] = {
            {-hx,-hy,-hz}, {hx,-hy,-hz}, {hx,hy,-hz}, {-hx,hy,-hz},
            {-hx,-hy,hz}, {hx,-hy,hz}, {hx,hy,hz}, {-hx,hy,hz}
        };
        const int faces[6][6] = {
            {0,3,2,0,2,1}, {4,5,6,4,6,7}, {0,4,7,0,7,3},
            {1,2,6,1,6,5}, {0,1,5,0,5,4}, {3,7,6,3,6,2}
        };
        const float s = sinf(angleX), c = cosf(angleX);
        for (const auto& face : faces) {
            for (int index : face) {
                const V q = corners[index];
                vertex(out, {
                    origin.x + center.x + q.x,
                    origin.y + center.y + q.y * c - q.z * s,
                    origin.z + center.z + q.y * s + q.z * c
                }, color);
            }
        }
    }

    static void octahedron(std::vector<float>& out, V center, float radius, V color) {
        const V points[6] = {
            {radius,0,0}, {-radius,0,0}, {0,radius,0},
            {0,-radius,0}, {0,0,radius}, {0,0,-radius}
        };
        const int faces[8][3] = {
            {0,2,4}, {2,1,4}, {1,3,4}, {3,0,4},
            {2,0,5}, {1,2,5}, {3,1,5}, {0,3,5}
        };
        for (const auto& face : faces) {
            for (int index : face) {
                const V q = points[index];
                vertex(out, {center.x + q.x, center.y + q.y, center.z + q.z}, color);
            }
        }
    }

    static void upload(MallBatch& batch, const std::vector<float>& data, GLenum usage) {
        batch.vertices = static_cast<GLsizei>(data.size() / 8);
        glGenVertexArrays(1, &batch.vao);
        glBindVertexArray(batch.vao);
        glGenBuffers(1, &batch.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, batch.vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), usage);
        const int sizes[3] = {3, 2, 3}, offsets[3] = {0, 12, 20};
        for (int i = 0; i < 3; ++i) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, 32, reinterpret_cast<void*>(static_cast<intptr_t>(offsets[i])));
        }
        glBindVertexArray(0);
    }

    void initialize() {
        buildSlide();
        buildMall();
        buildFigure();
        upload(slide, slideData, GL_STATIC_DRAW);
        upload(mall, mallData, GL_STATIC_DRAW);
        upload(bulbs, bulbData, GL_DYNAMIC_DRAW);
        upload(figure, figureData, GL_STATIC_DRAW);
    }

    void updateLights(float time, float depth) {
        bulbData.clear();
        const float flare = 1.f + std::min(depth / 25.f, 3.5f);
        for (const Bulb& bulb : lights) {
            const float pulse = .55f + .45f * sinf((bulb.phase + time * (2.f + flare * .8f)) * 3.1f);
            const float intensity = flare * pulse;
            const V color = {bulb.color.x * intensity, bulb.color.y * intensity, bulb.color.z * intensity};
            const float radius = .075f + .025f * intensity;
            octahedron(bulbData, bulb.position, radius, color);
            box(bulbData, bulb.position, {0, 0, 0}, {radius * 4.f, .025f + intensity * .025f, .025f}, color);
            box(bulbData, bulb.position, {0, 0, 0}, {.025f, .025f + intensity * .025f, radius * 4.f}, color);
        }
        glBindBuffer(GL_ARRAY_BUFFER, bulbs.vbo);
        glBufferData(GL_ARRAY_BUFFER, bulbData.size() * sizeof(float), bulbData.data(), GL_DYNAMIC_DRAW);
        bulbs.vertices = static_cast<GLsizei>(bulbData.size() / 8);
    }

private:
    void buildSlide() {
        const V base = {slideX, slideY, slideZ};
        const V black = {.008f, .006f, .012f}, pink = {3.2f, .12f, 1.35f}, dimPink = {.9f, .03f, .36f};
        box(slideData, base, {0, 0, 0}, {6, .4f, 6}, black);
        box(slideData, base, {-2.9f, .7f, 0}, {.2f, 1.2f, 6}, pink);
        box(slideData, base, {2.9f, .7f, 0}, {.2f, 1.2f, 6}, pink);
        const float rampAngle = -.663225f;
        const V rampOrigin = {0, -.2f, -3};
        box(slideData, base, {rampOrigin.x, rampOrigin.y, rampOrigin.z - 14}, {3.2f, .18f, 28}, black, rampAngle);
        box(slideData, base, {rampOrigin.x - 1.7f, rampOrigin.y + .25f, rampOrigin.z - 14}, {.18f, .55f, 28}, pink, rampAngle);
        box(slideData, base, {rampOrigin.x + 1.7f, rampOrigin.y + .25f, rampOrigin.z - 14}, {.18f, .55f, 28}, pink, rampAngle);
        for (int i = 0; i < 10; ++i) {
            box(slideData, base, {0, .12f, -6.f - i * 2.6f}, {.35f, .05f, 1.4f}, dimPink, rampAngle);
        }
        box(slideData, base, {0, -16.5f, -24}, {4.5f, 3.5f, 1.2f}, black);
        box(slideData, base, {0, 2.2f, 2.8f}, {2.4f, .9f, .12f}, pink);
        box(slideData, base, {0, 3.4f, 0}, {.22f, 4.8f, .22f}, pink);
        box(slideData, base, {0, 5.8f, 0}, {1.1f, .18f, .18f}, pink);
    }

    void buildMall() {
        const V black = {.006f, .006f, .008f}, concrete = {.018f, .018f, .022f};
        const V dirty = {.035f, .028f, .022f}, filth = {.055f, .044f, .032f};
        box(mallData, {}, {0, -.25f, 0}, {80, .4f, 120}, concrete);
        box(mallData, {}, {0, 9.5f, 0}, {80, .4f, 120}, black);
        box(mallData, {}, {0, 5, -60}, {80, 10, .5f}, dirty);
        box(mallData, {}, {0, 5, 60}, {80, 10, .5f}, dirty);
        box(mallData, {}, {-40, 5, 0}, {.5f, 10, 120}, dirty);
        box(mallData, {}, {40, 5, 0}, {.5f, 10, 120}, dirty);

        for (int i = 0; i < 12; ++i) {
            const float z = -50.f + i * 9.f;
            box(mallData, {}, {-8, 4.5f, z}, {1.2f, 9, 1.2f}, filth);
            box(mallData, {}, {8, 4.5f, z}, {1.2f, 9, 1.2f}, filth);
            box(mallData, {}, {-20, 3.5f, z}, {12, 7, .3f}, dirty);
            box(mallData, {}, {20, 3.5f, z}, {12, 7, .3f}, dirty);
            if (i % 2 == 0) {
                const float x = i % 4 == 0 ? -5.5f : 5.5f;
                box(mallData, {}, {x, .25f, z + 2}, {2.5f, .4f, 1.8f}, filth);
            }
        }

        const V cable = {.12f, .09f, .07f};
        const V colors[6] = {
            {2.4f,.08f,.08f}, {.08f,2.4f,.22f}, {.12f,.28f,2.8f},
            {2.8f,1.8f,.08f}, {2.5f,.12f,1.8f}, {2.2f,2.2f,2.2f}
        };
        for (int row = 0; row < 6; ++row) {
            const float z = -45.f + row * 16.f;
            box(mallData, {}, {0, 8.55f, z}, {38, .035f, .035f}, cable);
            for (int i = 0; i < 24; ++i) {
                const float x = -18.f + i * 1.55f;
                lights.push_back({{x, 8.2f + sinf(i * .7f + row) * .35f, z}, colors[i % 6], i * .4f + row * 1.3f});
            }
        }

        const V white = {4.f, 4.f, 4.5f}, rim = {1.8f, 2.6f, 3.5f};
        box(mallData, {}, {0, 4.5f, 55}, {10, 8, .4f}, white);
        box(mallData, {}, {-5.2f, 4.5f, 55}, {.4f, 8.5f, .6f}, rim);
        box(mallData, {}, {5.2f, 4.5f, 55}, {.4f, 8.5f, .6f}, rim);
        box(mallData, {}, {0, 8.7f, 55}, {11, .4f, .6f}, rim);
    }

    void buildFigure() {
        const V shadow = {.012f, .01f, .014f}, eye = {3.5f, .04f, .03f};
        box(figureData, {}, {0, 1.35f, 0}, {.7f, 2.3f, .4f}, shadow);
        box(figureData, {}, {0, 2.8f, 0}, {.55f, .55f, .55f}, shadow);
        box(figureData, {}, {-.48f, 1.7f, 0}, {.22f, 1.7f, .25f}, shadow);
        box(figureData, {}, {.48f, 1.7f, 0}, {.22f, 1.7f, .25f}, shadow);
        box(figureData, {}, {-.13f, 2.86f, .285f}, {.12f, .08f, .04f}, eye);
        box(figureData, {}, {.13f, 2.86f, .285f}, {.12f, .08f, .04f}, eye);
    }
};
