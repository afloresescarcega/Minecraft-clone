#ifndef JPEGIO_H
#define JPEGIO_H

#include <string>

bool SaveJPEG(const std::string& filename,
              int image_width,
              int image_height,
              const unsigned char* pixels);

#endif
