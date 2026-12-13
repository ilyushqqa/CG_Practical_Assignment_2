#pragma once

void initScene();
void initControls();
void keyboard(unsigned char key, int x, int y);
void specialKeys(int key, int x, int y);
void mouseButton(int button, int state, int x, int y);
void mouseMotion(int x, int y);
void mouseWheel(int wheel, int direction, int x, int y);

