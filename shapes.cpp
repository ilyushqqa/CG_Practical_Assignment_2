#include "shapes.h"

#include <cmath>
#include <GL/freeglut.h>
#include <GL/glu.h>

namespace {
constexpr float PI = 3.14159265358979323846f;
}

const char* shapeName(int index) {
    constexpr const char* names[]{"Cross", "Cylinder", "Star", "Cone"};
    return index >= 0 && index < 4 ? names[index] : "Unknown";
}

int shapeSurfaceCount(int index) {
    constexpr int surfaces[]{22, 8 + 2 * 8, 30, 8 + 8};
    return index >= 0 && index < 4 ? surfaces[index] : 0;
}

void drawCross(float outerSize, float armHalfWidth, float depth) {
    const float o = outerSize;
    const float a = armHalfWidth;
    const float z = depth * 0.5f;
    const float points[12][2]{
        {-a, o}, {-a, a}, {-o, a}, {-o, -a}, {-a, -a}, {-a, -o},
        { a, -o}, { a, -a}, { o, -a}, { o,  a}, { a,  a}, { a,  o}
    };

    const float rectangles[5][4]{
        {-a, a, -a, a}, {-a, a, a, o}, {-a, a, -o, -a},
        {-o, -a, -a, a}, {a, o, -a, a}
    };

    glBegin(GL_QUADS);
    for (const auto& rectangle : rectangles) {
        const float left = rectangle[0], right = rectangle[1];
        const float bottom = rectangle[2], top = rectangle[3];

        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(left, bottom, z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(right, bottom, z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(right, top, z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(left, top, z);

        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(left, bottom, -z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(left, top, -z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(right, top, -z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(right, bottom, -z);
    }

    for (int i = 0; i < 12; ++i) {
        const int next = (i + 1) % 12;
        const float edgeX = points[next][0] - points[i][0];
        const float edgeY = points[next][1] - points[i][1];
        const float length = std::sqrt(edgeX * edgeX + edgeY * edgeY);
        glNormal3f(edgeY / length, -edgeX / length, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(points[i][0], points[i][1], -z);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(points[next][0], points[next][1], -z);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(points[next][0], points[next][1], z);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(points[i][0], points[i][1], z);
    }
    glEnd();
}

void drawCylinder(float radius, float height, int slices, int stacks) {
    GLUquadric* quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -height * 0.5f);
    gluCylinder(quadric, radius, radius, height, slices, stacks);

    gluQuadricOrientation(quadric, GLU_INSIDE);
    gluDisk(quadric, 0.0, radius, slices, 1);

    glTranslatef(0.0f, 0.0f, height);
    gluQuadricOrientation(quadric, GLU_OUTSIDE);
    gluDisk(quadric, 0.0, radius, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(quadric);
}

void drawCone(float radius, float height, int slices) {
    GLUquadric* quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -height * 0.5f);
    gluCylinder(quadric, radius, 0.0, height, slices, 1);
    gluQuadricOrientation(quadric, GLU_INSIDE);
    gluDisk(quadric, 0.0, radius, slices, 1);
    glPopMatrix();

    gluDeleteQuadric(quadric);
}

void drawStar(float outerRadius, float innerRadius, float depth) 
{
    constexpr int vertices = 10;
    float x[vertices]{};
    float y[vertices]{};

    for (int i = 0; i < vertices; ++i) {
        const float angle = PI * 0.5f + i * PI / 5.0f;
        const float radius = i % 2 == 0 ? outerRadius : innerRadius;
        x[i] = radius * std::cos(angle);
        y[i] = radius * std::sin(angle);
    }

    glBegin(GL_TRIANGLES);
    for (int i = 0; i < vertices; ++i) {
        const int next = (i + 1) % vertices;
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.5f, 0.5f);
        glVertex3f(0.0f, 0.0f, depth * 0.5f);
        glTexCoord2f(x[i] / (2.0f * outerRadius) + 0.5f,
                     y[i] / (2.0f * outerRadius) + 0.5f);
        glVertex3f(x[i], y[i], depth * 0.5f);
        glTexCoord2f(x[next] / (2.0f * outerRadius) + 0.5f,
                     y[next] / (2.0f * outerRadius) + 0.5f);
        glVertex3f(x[next], y[next], depth * 0.5f);

        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.5f, 0.5f);
        glVertex3f(0.0f, 0.0f, -depth * 0.5f);
        glTexCoord2f(x[next] / (2.0f * outerRadius) + 0.5f,
                     y[next] / (2.0f * outerRadius) + 0.5f);
        glVertex3f(x[next], y[next], -depth * 0.5f);
        glTexCoord2f(x[i] / (2.0f * outerRadius) + 0.5f,
                     y[i] / (2.0f * outerRadius) + 0.5f);
        glVertex3f(x[i], y[i], -depth * 0.5f);
    }
    glEnd();

    glBegin(GL_QUADS);
    for (int i = 0; i < vertices; ++i) {
        const int next = (i + 1) % vertices;
        const float edgeX = x[next] - x[i];
        const float edgeY = y[next] - y[i];
        const float length = std::sqrt(edgeX * edgeX + edgeY * edgeY);
        glNormal3f(edgeY / length, -edgeX / length, 0.0f);
        glTexCoord2f(static_cast<float>(i) / vertices, 0.0f);
        glVertex3f(x[i], y[i], -depth * 0.5f);
        glTexCoord2f(static_cast<float>(next) / vertices, 0.0f);
        glVertex3f(x[next], y[next], -depth * 0.5f);
        glTexCoord2f(static_cast<float>(next) / vertices, 1.0f);
        glVertex3f(x[next], y[next], depth * 0.5f);
        glTexCoord2f(static_cast<float>(i) / vertices, 1.0f);
        glVertex3f(x[i], y[i], depth * 0.5f);
    }
    glEnd();
}

void drawPlane(float width, float depth) {
    const float halfWidth = width * 0.5f;
    const float halfDepth = depth * 0.5f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);
    glVertex3f(-halfWidth, 0.0f, -halfDepth);
    glTexCoord2f(0.0f, 1.0f);
    glVertex3f(-halfWidth, 0.0f, halfDepth);
    glTexCoord2f(1.0f, 1.0f);
    glVertex3f(halfWidth, 0.0f, halfDepth);
    glTexCoord2f(1.0f, 0.0f);
    glVertex3f(halfWidth, 0.0f, -halfDepth);
    glEnd();
}

