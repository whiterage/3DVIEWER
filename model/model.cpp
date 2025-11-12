#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "model/mesh.h"
#include "model/model.h"
#include "model/obj_loader.h"
#include "model/projection.h"
#include "model/stl_loader.h"

namespace s21 {

const std::vector<std::pair<int, int>>& Model::edges() const {
  if (!cached_edges_valid_) {
    cached_edges_ = BuildEdges(mesh_);
    cached_edges_valid_ = true;

    preview_edges_.clear();
    preview_cap_ = 0;
  }
  return cached_edges_;
}

const std::vector<std::pair<int, int>>& Model::PreviewEdges(size_t cap) const {
  const auto& full = edges();
  if (cap == 0 || full.size() <= cap) return full;

  if (preview_cap_ == cap && preview_edges_.size() == cap)
    return preview_edges_;

  preview_edges_.clear();
  preview_edges_.reserve(cap);
  size_t stride = full.size() / cap;
  if (stride == 0) stride = 1;
  for (size_t i = 0; i < full.size() && preview_edges_.size() < cap;
       i += stride) {
    preview_edges_.push_back(full[i]);
  }
  preview_cap_ = cap;
  return preview_edges_;
}

void Model::LoadOBJ(const std::string& path) {
  mesh_ = ObjLoader::LoadFromFile(path);
  cached_edges_valid_ = false;
  transform_.SetTranslation(0, 0, 0);
  transform_.SetRotation(0, 0, 0);
  transform_.SetScale(1.0f);
}

void Model::LoadSTL(const std::string& path) {
  mesh_ = StlLoader::LoadFromFile(path);
  cached_edges_valid_ = false;
  transform_.SetTranslation(0, 0, 0);
  transform_.SetRotation(0, 0, 0);
  transform_.SetScale(1.0f);
}

static std::string LowerExt(const std::string& path) {
  auto p = path.find_last_of('.');
  if (p == std::string::npos) return {};
  std::string e = path.substr(p + 1);
  for (auto& c : e)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return e;
}

void Model::LoadAny(const std::string& path) {
  const std::string ext = LowerExt(path);
  if (ext == "obj")
    LoadOBJ(path);
  else if (ext == "stl")
    LoadSTL(path);
  else
    throw std::runtime_error("Unsupported format: ." + ext);
}

void Model::FitToView(float target) {
  if (mesh_.vertices.empty()) return;

  Vec3 mn = mesh_.vertices.front();
  Vec3 mx = mn;
  for (const auto& v : mesh_.vertices) {
    mn.x = std::min(mn.x, v.x);
    mn.y = std::min(mn.y, v.y);
    mn.z = std::min(mn.z, v.z);
    mx.x = std::max(mx.x, v.x);
    mx.y = std::max(mx.y, v.y);
    mx.z = std::max(mx.z, v.z);
  }
  Vec3 c{(mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f, (mn.z + mx.z) * 0.5f};
  float dx = mx.x - mn.x, dy = mx.y - mn.y, dz = mx.z - mn.z;
  float radius = 0.5f * std::max({dx, dy, dz, 1e-6f});

  transform_.SetTranslation(-c.x, -c.y, -c.z);
  transform_.SetRotation(0, 0, 0);
  transform_.SetScale((radius > 0.f) ? (target / radius) : 1.0f);
}

MVP BuildMVP(const Model& m, float aspect) {
  MVP r;
  r.model = m.transform().ModelMatrix();

  r.view.setToIdentity();
  r.view.translate(0.0f, 0.0f, -5.0f);

  r.proj.setToIdentity();
  SelectProjection(m.settings().projection).Setup(r.proj, aspect);
  return r;
}

}  // namespace s21