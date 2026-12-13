#pragma once

#include <array>
#include <GL/freeglut.h>

std::array<GLuint, 4> loadTextures();
void destroyTextures(const std::array<GLuint, 4>& textures);

