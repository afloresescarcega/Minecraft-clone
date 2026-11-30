#include "terrain_noise.h"
#include "PerlinNoise.hpp"
#include <GL/glew.h>
#include <debuggl.h>
#include <iostream>

unsigned createTerrainNoiseTexture()
{
    // Share the permutation table with PerlinNoise and store it once in GPU
    // texture memory instead of a dynamically indexed private array in every fragment.
    const auto& permutation = PerlinNoise::permutation();
    GLuint texture = 0;
    CHECK_GL_ERROR(glGenTextures(1, &texture));
    CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, texture));
    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST));
    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST));
    CHECK_GL_ERROR(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0));
    CHECK_GL_ERROR(glTexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, 256, 1, 0,
                              GL_RED_INTEGER, GL_UNSIGNED_BYTE, permutation.data()));
    return texture;
}
