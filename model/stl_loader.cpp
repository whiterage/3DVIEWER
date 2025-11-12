#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "model/stl_loader.h"

namespace s21 {

namespace {

struct Key {
  int64_t x, y, z;
  bool operator==(const Key& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
};
struct KeyHash {
  size_t operator()(const Key& k) const {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&](uint64_t v) {
      h ^= v;
      h *= 1099511628211ull;
    };
    mix(static_cast<uint64_t>(k.x));
    mix(static_cast<uint64_t>(k.y));
    mix(static_cast<uint64_t>(k.z));
    return static_cast<size_t>(h);
  }
};
inline Key Quantize(float x, float y, float z, double scale = 1e6) {
  return Key{llround(x * scale), llround(y * scale), llround(z * scale)};
}

inline bool IsLikelyBinarySTL(std::ifstream& f, size_t& file_size,
                              uint32_t& tri_count_from_header) {
  f.seekg(0, std::ios::end);
  file_size = static_cast<size_t>(f.tellg());
  f.seekg(0, std::ios::beg);
  if (file_size < 84) return false;
  char header[80];
  f.read(header, 80);
  uint32_t n = 0;
  f.read(reinterpret_cast<char*>(&n), 4);
  tri_count_from_header = n;

  const size_t expected = 84ull + 50ull * static_cast<size_t>(n);

  return expected == file_size;
}

}  // namespace

Mesh StlLoader::LoadFromFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) throw std::runtime_error("Cannot open STL: " + path);

  size_t fsize = 0;
  uint32_t ntri_hdr = 0;
  const bool binary = IsLikelyBinarySTL(f, fsize, ntri_hdr);

  Mesh out;
  out.vertices.clear();
  out.faces.clear();
  out.vertices.reserve(binary ? ntri_hdr * 3ull : 0ull);
  out.faces.reserve(binary ? ntri_hdr : 0ull);

  std::unordered_map<Key, int, KeyHash> map;
  map.reserve(binary ? ntri_hdr * 2ull : 1024ull);

  auto getIndex = [&](float x, float y, float z) -> int {
    Key k = Quantize(x, y, z);
    auto it = map.find(k);
    if (it != map.end()) return it->second;
    int idx = static_cast<int>(out.vertices.size());
    out.vertices.push_back(Vec3{x, y, z});
    map.emplace(k, idx);
    return idx;
  };

  if (binary) {
    f.clear();
    f.seekg(0, std::ios::beg);
    char header[80];
    f.read(header, 80);
    uint32_t ntri = 0;
    f.read(reinterpret_cast<char*>(&ntri), 4);

    for (uint32_t i = 0; i < ntri; ++i) {
      float nx, ny, nz;
      float v[9];
      uint16_t attr;
      f.read(reinterpret_cast<char*>(&nx), 4);
      f.read(reinterpret_cast<char*>(&ny), 4);
      f.read(reinterpret_cast<char*>(&nz), 4);
      f.read(reinterpret_cast<char*>(v), sizeof(v));
      f.read(reinterpret_cast<char*>(&attr), 2);
      if (!f)
        throw std::runtime_error("Corrupt binary STL at triangle " +
                                 std::to_string(i));

      int i0 = getIndex(v[0], v[1], v[2]);
      int i1 = getIndex(v[3], v[4], v[5]);
      int i2 = getIndex(v[6], v[7], v[8]);
      out.faces.push_back({i0, i1, i2});
    }
    return out;
  }

  f.clear();
  f.seekg(0, std::ios::beg);
  std::string line;
  int v_in_facet = 0;
  int idx[3] = {0, 0, 0};
  while (std::getline(f, line)) {
    if (line.size() < 2) continue;

    std::istringstream iss(line);
    std::string tok;
    iss >> tok;
    if (tok == "vertex" || tok == "Vertex" || tok == "VERTEX") {
      float x, y, z;
      if (!(iss >> x >> y >> z))
        throw std::runtime_error("ASCII STL parse error in line: " + line);
      idx[v_in_facet] = getIndex(x, y, z);
      ++v_in_facet;
      if (v_in_facet == 3) {
        out.faces.push_back({idx[0], idx[1], idx[2]});
        v_in_facet = 0;
      }
    }
  }

  return out;
}

}  // namespace s21