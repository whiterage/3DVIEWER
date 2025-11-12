#pragma once
#include <QMatrix4x4>
#include <string>
#include <utility>
#include <vector>

#include "mesh.h"
#include "obj_loader.h"
#include "transform.h"

namespace s21 {

enum class ProjectionType { kParallel, kPerspective };
enum class LineType { kSolid, kDashed };
enum class VertexType { kNone, kCircle, kSquare };

struct RendererSettings {
  ProjectionType projection{ProjectionType::kParallel};
  LineType line_type{LineType::kSolid};
  VertexType vertex_type{VertexType::kCircle};
  float line_width{1.0f};
  float vertex_size{3.0f};
  unsigned bg_rgb{0x101010};
  unsigned edge_rgb{0x00ff00};
  unsigned vert_rgb{0xffffff};
};

class Model {
 public:
  void Load(const std::string& path) {
    mesh_ = ObjLoader::LoadFromFile(path);
    cached_edges_valid_ = false;
  }
  void FitToView(float target = 2.0f);
  const std::vector<std::pair<int, int>>& PreviewEdges(size_t cap) const;
  void LoadAny(const std::string& path);
  void LoadOBJ(const std::string& path);
  void LoadSTL(const std::string& path);

  const Mesh& mesh() const { return mesh_; }
  Transform& transform() { return transform_; }
  const Transform& transform() const { return transform_; }

  const std::vector<std::pair<int, int>>& edges() const;

  RendererSettings& settings() { return settings_; }
  const RendererSettings& settings() const { return settings_; }

 private:
  Mesh mesh_;
  mutable std::vector<std::pair<int, int>> cached_edges_;
  mutable bool cached_edges_valid_{false};
  Transform transform_;
  RendererSettings settings_;
  mutable std::vector<std::pair<int, int>> preview_edges_;
  mutable size_t preview_cap_{0};
};

struct MVP {
  QMatrix4x4 model;
  QMatrix4x4 view;
  QMatrix4x4 proj;
};

MVP BuildMVP(const Model& m, float aspect);

}  // namespace s21