#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "obj_loader.h"

namespace s21 {

[[maybe_unused]] static bool StartsWith(const std::string& s, const char* pfx) {
  return s.rfind(pfx, 0) == 0;
}

static bool ParseIndexToken(const std::string& tok, int vcount,
                            int* out_idx0based) {
  if (tok.empty()) return false;

  size_t slash = tok.find('/');
  std::string s = (slash == std::string::npos) ? tok : tok.substr(0, slash);
  try {
    int i = std::stoi(s);
    if (i < 0)
      i = vcount + i;
    else
      i = i - 1;
    if (i < 0 || i >= vcount) return false;
    *out_idx0based = i;
    return true;
  } catch (...) {
    return false;
  }
}

static int ParseFirstIndex(const std::string& tok) {
  size_t slash = tok.find('/');
  std::string head = (slash == std::string::npos) ? tok : tok.substr(0, slash);
  if (head.empty()) throw std::runtime_error("bad face index token");

  int v = 0;
  std::istringstream ss(head);
  ss >> v;
  if (!ss || !ss.eof()) throw std::runtime_error("bad face index token");
  return v;
}

Mesh ObjLoader::LoadFromFile(const std::string& path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open: " + path);

  Mesh mesh;
  std::string line;
  int line_no = 0;

  while (std::getline(in, line)) {
    ++line_no;

    size_t pos = line.find_first_not_of(" \t\r");
    if (pos == std::string::npos) continue;
    if (line[pos] == '#') continue;

    std::string_view sv(line.c_str() + pos, line.size() - pos);
    if (sv.rfind("v ", 0) == 0) {
      std::istringstream ss(std::string(sv.substr(1)));
      Vec3 v{};
      if (!(ss >> v.x >> v.y >> v.z))
        throw std::runtime_error("invalid vertex at line " +
                                 std::to_string(line_no));
      mesh.vertices.push_back(v);

    } else if (StartsWith(line, "f ")) {
      std::istringstream iss(line.substr(2));
      std::string tok;
      std::vector<int> face;
      face.reserve(4);
      while (iss >> tok) {
        int idx = -1;
        if (ParseIndexToken(tok, static_cast<int>(mesh.vertices.size()),
                            &idx)) {
          face.push_back(idx);
        }
      }
      if (face.size() >= 2) mesh.faces.push_back(std::move(face));
      continue;
    } else {
    }
  }

  if (mesh.vertices.empty()) throw std::runtime_error("no vertices loaded");

  return mesh;
}

}  // namespace s21