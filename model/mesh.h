#pragma once
#include <utility>
#include <vector>

namespace s21 {

struct Vec3 {
  float x{}, y{}, z{};
};

struct Mesh {
  std::vector<Vec3> vertices;
  std::vector<std::vector<int>> faces;
};

std::vector<std::pair<int, int>> BuildEdges(const Mesh& m);

}  // namespace s21