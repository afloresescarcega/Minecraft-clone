#include "terrain_noise.h"
#include <GL/glew.h>
#include <debuggl.h>
#include <array>
#include <iostream>

unsigned createTerrainNoiseTexture()
{
    // Keep the original shader permutation, but store it once in GPU texture
    // memory instead of a dynamically indexed private array in every fragment.
    constexpr std::array<unsigned char, 256> permutation = {{
        5, 83, 17, 241, 29, 117, 6, 11, 184, 80, 107, 94, 149, 253, 141, 162,
        68, 167, 220, 26, 102, 79, 225, 177, 67, 20, 134, 230, 9, 43, 236, 30,
        41, 208, 214, 144, 198, 62, 251, 154, 221, 174, 21, 4, 113, 13, 212, 52,
        226, 88, 179, 227, 175, 24, 82, 213, 56, 132, 97, 234, 201, 166, 112, 19,
        188, 53, 176, 238, 0, 122, 232, 109, 160, 116, 23, 216, 189, 247, 18, 39,
        36, 27, 118, 239, 92, 165, 185, 14, 133, 209, 86, 173, 78, 101, 35, 57,
        219, 158, 64, 164, 197, 76, 38, 194, 231, 211, 229, 170, 51, 163, 131, 135,
        73, 61, 105, 250, 233, 199, 44, 128, 22, 130, 161, 153, 8, 228, 183, 47,
        178, 71, 204, 37, 110, 171, 66, 114, 50, 46, 203, 95, 74, 143, 195, 152,
        55, 215, 72, 69, 249, 181, 12, 31, 202, 186, 1, 121, 248, 138, 60, 65,
        147, 49, 16, 124, 40, 156, 125, 140, 59, 224, 25, 77, 120, 245, 89, 252,
        223, 98, 28, 169, 190, 126, 146, 200, 217, 242, 254, 237, 129, 87, 7, 84,
        32, 235, 187, 222, 255, 111, 148, 123, 103, 142, 137, 210, 93, 168, 85, 180,
        104, 54, 206, 207, 192, 119, 157, 151, 63, 246, 2, 218, 99, 136, 10, 182,
        150, 91, 115, 139, 205, 70, 75, 58, 127, 172, 240, 81, 3, 196, 48, 191,
        15, 34, 108, 90, 244, 159, 155, 106, 145, 193, 100, 45, 33, 42, 243, 96,
    }};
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
