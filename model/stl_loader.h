#pragma once
#include <string>

#include "model/mesh.h"

namespace s21 {

struct StlLoader {
  static Mesh LoadFromFile(const std::string& path);
};

}  // namespace s21