#pragma once
#include <string>

#include "mesh.h"

namespace s21 {

class ObjLoader {
 public:
  static Mesh LoadFromFile(const std::string& path);
};

}  // namespace s21