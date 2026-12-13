#include "controls.h"
#include "scene_state.h"
#include "shapes.h"
#include "textures.h"

#include <array>
#include <cmath>
#include <string>
#include <GL/freeglut.h>
#include <GL/glu.h>

SceneState scene;

namespace {
std::array<GLuint, 4> textures{};
constexpr float PI = 3.14159265358979323846f;
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;
constexpr float FLOOR_Y = -1.55f;

void applyTransform(const Transform& transform) {
    glTranslatef(transform.position[0], transform.position[1], transform.position[2]);
    glRotatef(transform.rotation[0], 1.0f, 0.0f, 0.0f);
    glRotatef(transform.rotation[1], 0.0f, 1.0f, 0.0f);
    glRotatef(transform.rotation[2], 0.0f, 0.0f, 1.0f);
    glScalef(transform.scale[0] * (transform.mirrorX ? -1.0f : 1.0f),
             transform.scale[1] * (transform.mirrorY ? -1.0f : 1.0f),
             transform.scale[2]);
}

void applyTextureTransform() {
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glTranslatef(scene.texture.offset[0] + 0.5f, scene.texture.offset[1] + 0.5f, 0.0f);
    glRotatef(scene.texture.rotation, 0.0f, 0.0f, 1.0f);
    glScalef(scene.texture.scale, scene.texture.scale, 1.0f);
    glTranslatef(-0.5f, -0.5f, 0.0f);
    glMatrixMode(GL_MODELVIEW);
}

void setMaterial(float r, float g, float b) {
    const GLfloat diffuse[]{r, g, b, 1.0f};
    const GLfloat specular[]{0.75f, 0.75f, 0.75f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 48.0f);
}

void drawGeometry(int index) {
    if (index == 0) {
        drawCross(1.45f, 0.48f, 0.72f);
    } else if (index == 1) {
        drawCylinder(1.5f, 0.6f, 8);
    } else if (index == 2) {
        drawStar(1.45f, 0.65f, 0.65f);
    } else {
        drawCone(1.2f, 2.7f);
    }
}

void drawObject(int index) {
    const Transform& transform = scene.objects[index];
    glPushAttrib(GL_POLYGON_BIT);
    glFrontFace(transform.mirrorX != transform.mirrorY ? GL_CW : GL_CCW);
    glPushMatrix();
    applyTransform(transform);
    glBindTexture(GL_TEXTURE_2D, textures[index]);
    setMaterial(1.0f, 1.0f, 1.0f);
    drawGeometry(index);

    if (index == scene.selectedObject) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_POLYGON_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);
        drawGeometry(index);
        glPopAttrib();
    }

    glPopMatrix();
    glPopAttrib();
}

void drawFloorPlane() {
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);

    glColor3f(0.70f, 0.70f, 0.70f);  //plane color
    glPushMatrix();
    glTranslatef(0.0f, FLOOR_Y, 0.0f);
    drawPlane(40.0f, 30.0f);
    glPopMatrix();

    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void drawText(float x, float y, const std::string& text,
              void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (unsigned char character : text)
        glutBitmapCharacter(font, character);
}

const char* modeName() {
    switch (scene.mode) {
        case ControlMode::Object: return "Object";
        case ControlMode::Camera: return "Camera";
        case ControlMode::Light: return "Light";
        case ControlMode::Texture: return "Texture";
    }
    return "Unknown";
}

void beginOverlay() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, WINDOW_WIDTH, 0.0, WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void endOverlay() {
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

void drawStatus() {
    beginOverlay();

    const float left = 14.0f;
    const float top = static_cast<float>(WINDOW_HEIGHT) - 14.0f;
    glColor4f(0.0f, 0.0f, 0.35f, 0.85f);
    glBegin(GL_QUADS);
    glVertex2f(left, top);
    glVertex2f(left + 270.0f, top);
    glVertex2f(left + 270.0f, top - 42.0f);
    glVertex2f(left, top - 42.0f);
    glEnd();

    glColor3f(0.92f, 0.94f, 1.0f);
    drawText(left + 12.0f, top - 26.0f,
             std::string("Mode: ") + modeName() + "   Selected: " +
             shapeName(scene.selectedObject));
    endOverlay();
}

void drawSelectedObjectLabel() {
    const Transform& selected = scene.objects[scene.selectedObject];
    GLdouble modelView[16]{};
    GLdouble projection[16]{};
    GLint viewport[4]{};
    GLdouble screenX = 0.0, screenY = 0.0, screenZ = 0.0;
    glGetDoublev(GL_MODELVIEW_MATRIX, modelView);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    if (gluProject(selected.position[0], selected.position[1] + 1.6f, selected.position[2],
                   modelView, projection, viewport, &screenX, &screenY, &screenZ) != GL_TRUE ||
        screenZ < 0.0 || screenZ > 1.0)
        return;

    beginOverlay();
    const std::string title = shapeName(scene.selectedObject);
    const std::string surfaces = "Surfaces: " +
                                 std::to_string(shapeSurfaceCount(scene.selectedObject));
    const float x = static_cast<float>(screenX) + 14.0f;
    const float y = static_cast<float>(screenY);

    glColor4f(0.02f, 0.025f, 0.04f, 0.82f);
    glBegin(GL_QUADS);
    glVertex2f(x - 7.0f, y + 23.0f);
    glVertex2f(x + 125.0f, y + 23.0f);
    glVertex2f(x + 125.0f, y - 25.0f);
    glVertex2f(x - 7.0f, y - 25.0f);
    glEnd();

    glColor3f(1.0f, 0.9f, 0.2f);
    drawText(x, y + 5.0f, title);
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(x, y - 16.0f, surfaces, GLUT_BITMAP_HELVETICA_12);
    endOverlay();
}

void configureCamera() {
    const float yaw = scene.camera.yaw * PI / 180.0f;
    const float pitch = scene.camera.pitch * PI / 180.0f;
    const float horizontal = scene.camera.distance * std::cos(pitch);
    const float eyeX = scene.camera.target[0] + horizontal * std::sin(yaw);
    const float eyeY = scene.camera.target[1] + scene.camera.distance * std::sin(pitch);
    const float eyeZ = scene.camera.target[2] + horizontal * std::cos(yaw);

    gluLookAt(eyeX, eyeY, eyeZ,
              scene.camera.target[0], scene.camera.target[1], scene.camera.target[2],
              0.0f, 1.0f, 0.0f);
}

void configureLights() {
    const GLfloat direction[]{-0.4f, 1.0f, 0.3f, 0.0f};
    const GLfloat warm[]{1.0f, 0.82f, 0.65f, 1.0f};  //point light color
    const GLfloat cool[]{0.35f, 0.55f, 1.0f, 1.0f};  //directional light color
    glLightfv(GL_LIGHT0, GL_POSITION, direction);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, cool);
    glLightfv(GL_LIGHT0, GL_SPECULAR, cool);
    glLightfv(GL_LIGHT1, GL_POSITION, scene.pointLight);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, warm);
    glLightfv(GL_LIGHT1, GL_SPECULAR, warm);
}

void drawLightMarker() {
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f, 0.75f, 0.35f);  //point light sphere color
    glPushMatrix();
    glTranslatef(scene.pointLight[0], scene.pointLight[1], scene.pointLight[2]);
    glutSolidSphere(0.15, 15, 8);
    glPopMatrix();
    glColor3f(1.0f, 1.0f, 1.0f);  
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    configureCamera();
    configureLights();
    applyTextureTransform();
    drawFloorPlane();

    for (int i = 0; i < 4; ++i)
        drawObject(i);
    drawLightMarker();
    drawSelectedObjectLabel();
    drawStatus();

    glFlush();
}

void initOpenGL() {
    glClearColor(0.08f, 0.08f, 0.08f, 1.0f);  // window background
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    const GLfloat ambient[]{0.25f, 0.2f, 0.1f, 1.0f}; 
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    textures = loadTextures();

    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(50.0, static_cast<double>(WINDOW_WIDTH) / WINDOW_HEIGHT, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void cleanup() 
{
    destroyTextures(textures);
}
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Computer Graphics - Practical Assignment 2");

    initScene();
    initOpenGL();
    initControls();
    glutDisplayFunc(display);
    glutCloseFunc(cleanup);
    glutMainLoop();
    return 0;
}

