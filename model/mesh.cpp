#include <algorithm>
#include <cstdint>
#include <vector>

#include "model/mesh.h"

namespace s21 {

std::vector<std::pair<int, int>> BuildEdges(const Mesh& m) {
  size_t est = 0;
  for (const auto& f : m.faces) est += f.size();

  std::vector<uint64_t> keys;
  keys.reserve(est);

  auto make_key = [](uint32_t a, uint32_t b) -> uint64_t {
    if (a > b) std::swap(a, b);
    return (static_cast<uint64_t>(a) << 32) | static_cast<uint64_t>(b);
  };

  for (const auto& f : m.faces) {
    if (f.size() < 2) continue;
    for (size_t i = 0; i < f.size(); ++i) {
      int a = f[i];
      int b = f[(i + 1) % f.size()];
      if (a == b || a < 0 || b < 0) continue;
      keys.push_back(
          make_key(static_cast<uint32_t>(a), static_cast<uint32_t>(b)));
    }
  }

  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());

  std::vector<std::pair<int, int>> edges;
  edges.reserve(keys.size());
  for (uint64_t k : keys) {
    int a = static_cast<int>(k >> 32);
    int b = static_cast<int>(k & 0xFFFFFFFFULL);
    edges.emplace_back(a, b);
  }
  return edges;
}

}  // namespace s21