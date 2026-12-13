#pragma once

void drawCross(float outerSize, float armHalfWidth, float depth);
void drawCylinder(float radius, float height, int slices = 10, int stacks = 1);
void drawStar(float outerRadius, float innerRadius, float depth);
void drawCone(float radius, float height, int slices = 8);
void drawPlane(float width, float depth);

const char* shapeName(int index);
int shapeSurfaceCount(int index);

