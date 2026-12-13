#include "controls.h"

#include "scene_state.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <GL/freeglut.h>

namespace {
int lastMouseX = 0;
int lastMouseY = 0;
bool orbiting = false;
bool panning = false;

void requestRedraw() {
    glutPostRedisplay();
}

void menuAction(int value) {
    if (value >= 0 && value <= 3)
        scene.mode = static_cast<ControlMode>(value);
    requestRedraw();
}
}

void initScene() {
    scene = SceneState{};

    scene.objects[0].position[0] = -4.7f;  // Cross
    scene.objects[0].position[1] = -0.1f;  

    scene.objects[1].position[0] = -1.55f; // Cylinder
    scene.objects[1].position[1] = -1.25f; 
    scene.objects[1].rotation[0] = -90.0f;  

    scene.objects[2].position[0] = 1.55f;   // Star
    scene.objects[2].position[1] = -0.1f;   

    scene.objects[3].position[0] = 4.7f;    // Cone
    scene.objects[3].position[1] = -0.2f;   
    scene.objects[3].rotation[0] = -90.0f;  
}

void initControls() {
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutMouseWheelFunc(mouseWheel);

    const int menu = glutCreateMenu(menuAction);
    glutAddMenuEntry("Control object", static_cast<int>(ControlMode::Object));
    glutAddMenuEntry("Control camera", static_cast<int>(ControlMode::Camera));
    glutAddMenuEntry("Control light", static_cast<int>(ControlMode::Light));
    glutAddMenuEntry("Transform texture", static_cast<int>(ControlMode::Texture));
    glutAttachMenu(GLUT_MIDDLE_BUTTON);
}

void keyboard(unsigned char key, int, int) {
    if (key >= '1' && key <= '4') {
        scene.selectedObject = key - '1';
        scene.mode = ControlMode::Object;
        requestRedraw();
        return;
    }

    if (key == 27)
        std::exit(0);

    if (scene.mode == ControlMode::Object && (key == 'm' || key == 'M')) {
        Transform& object = scene.objects[scene.selectedObject];
        object.mirrorX = !object.mirrorX;
        requestRedraw();
        return;
    }
    if (scene.mode == ControlMode::Object && (key == 'n' || key == 'N')) {
        Transform& object = scene.objects[scene.selectedObject];
        object.mirrorY = !object.mirrorY;
        requestRedraw();
        return;
    }

    if (key == 'c' || key == 'C')
        scene.mode = ControlMode::Camera;
    if (key == 'l' || key == 'L')
        scene.mode = ControlMode::Light;
    if (key == 't' || key == 'T')
        scene.mode = ControlMode::Texture;

    const float direction = (key == 'a' || key == 'A' || key == 's' || key == 'S' ||
                             key == 'q' || key == 'Q') ? -1.0f : 1.0f;
    int axis = -1;
    if (key == 'a' || key == 'A' || key == 'd' || key == 'D') axis = 0;
    if (key == 'q' || key == 'Q' || key == 'e' || key == 'E') axis = 1;
    if (key == 'w' || key == 'W' || key == 's' || key == 'S') axis = 2;

    if (axis >= 0 && scene.mode == ControlMode::Object)
        scene.objects[scene.selectedObject].position[axis] += 0.2f * direction;
    else if (axis >= 0 && scene.mode == ControlMode::Light)
        scene.pointLight[axis] += 0.25f * direction;
    else if (scene.mode == ControlMode::Camera) {
        const float yaw = scene.camera.yaw * 3.14159265358979323846f / 180.0f;
        constexpr float step = 0.2f;

        if (key == 'w' || key == 'W') {
            scene.camera.target[0] -= std::sin(yaw) * step;
            scene.camera.target[2] -= std::cos(yaw) * step;
        }
        if (key == 's' || key == 'S') {
            scene.camera.target[0] += std::sin(yaw) * step;
            scene.camera.target[2] += std::cos(yaw) * step;
        }
        if (key == 'a' || key == 'A') {
            scene.camera.target[0] -= std::cos(yaw) * step;
            scene.camera.target[2] += std::sin(yaw) * step;
        }
        if (key == 'd' || key == 'D') {
            scene.camera.target[0] += std::cos(yaw) * step;
            scene.camera.target[2] -= std::sin(yaw) * step;
        }
        if (key == 'q' || key == 'Q') scene.camera.target[1] -= step;
        if (key == 'e' || key == 'E') scene.camera.target[1] += step;
    }
    else if (scene.mode == ControlMode::Texture) {
        if (axis == 0) scene.texture.offset[0] += 0.05f * direction;
        if (axis == 2) scene.texture.offset[1] += 0.05f * direction;
        if (axis == 1) scene.texture.rotation += 5.0f * direction;
    }

    if (key == '+' || key == '=') {
        if (scene.mode == ControlMode::Texture)
            scene.texture.scale += 0.1f;
        else if (scene.mode == ControlMode::Object)
            for (float& value : scene.objects[scene.selectedObject].scale) value += 0.1f;
    }
    if (key == '-' || key == '_') {
        if (scene.mode == ControlMode::Texture)
            scene.texture.scale = std::max(0.1f, scene.texture.scale - 0.1f);
        else if (scene.mode == ControlMode::Object)
            for (float& value : scene.objects[scene.selectedObject].scale)
                value = std::max(0.1f, value - 0.1f);
    }
    if ((key == 'z' || key == 'Z') && scene.mode == ControlMode::Object)
        scene.objects[scene.selectedObject].rotation[2] -= 5.0f;
    if ((key == 'x' || key == 'X') && scene.mode == ControlMode::Object)
        scene.objects[scene.selectedObject].rotation[2] += 5.0f;

    requestRedraw();
}

void specialKeys(int key, int, int) {
    if (scene.mode != ControlMode::Object)
        return;

    Transform& object = scene.objects[scene.selectedObject];
    if (key == GLUT_KEY_LEFT) object.rotation[1] -= 5.0f;
    if (key == GLUT_KEY_RIGHT) object.rotation[1] += 5.0f;
    if (key == GLUT_KEY_UP) object.rotation[0] -= 5.0f;
    if (key == GLUT_KEY_DOWN) object.rotation[0] += 5.0f;
    requestRedraw();
}

void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON)
        orbiting = state == GLUT_DOWN;
    if (button == GLUT_RIGHT_BUTTON)
        panning = state == GLUT_DOWN;
    lastMouseX = x;
    lastMouseY = y;
}

void mouseMotion(int x, int y) {
    const int dx = x - lastMouseX;
    const int dy = y - lastMouseY;

    if (orbiting) {
        scene.camera.yaw += dx * 0.4f;
        scene.camera.pitch = std::clamp(scene.camera.pitch - dy * 0.4f, -85.0f, 85.0f);
    }
    if (panning) {
        const float yaw = scene.camera.yaw * 3.14159265358979323846f / 180.0f;
        scene.camera.target[0] -= (std::cos(yaw) * dx + std::sin(yaw) * dy) * 0.01f;
        scene.camera.target[1] += dy * 0.01f;
        scene.camera.target[2] -= (-std::sin(yaw) * dx + std::cos(yaw) * dy) * 0.01f;
    }

    lastMouseX = x;
    lastMouseY = y;
    requestRedraw();
}

void mouseWheel(int, int direction, int, int) {
    scene.camera.distance = std::clamp(scene.camera.distance - direction, 1.0f, 100.0f);
    requestRedraw();
}

