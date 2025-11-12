#pragma once
#include <QMatrix4x4>

#include "model/model.h"

namespace s21 {

struct IProjection {
  virtual ~IProjection() = default;
  virtual void Setup(QMatrix4x4& proj, float aspect) const = 0;
};

struct OrthoProj final : IProjection {
  float box = 2.5f;
  void Setup(QMatrix4x4& p, float a) const override {
    p.setToIdentity();
    p.ortho(-box * a, box * a, -box, box, 0.1f, 100.0f);
  }
};

struct PerspProj final : IProjection {
  float fov = 60.0f;
  void Setup(QMatrix4x4& p, float a) const override {
    p.setToIdentity();
    p.perspective(fov, a > 0.f ? a : 1.f, 0.1f, 100.0f);
  }
};

inline const IProjection& SelectProjection(ProjectionType t) {
  static OrthoProj ortho;
  static PerspProj persp;
  return (t == ProjectionType::kParallel) ? static_cast<IProjection&>(ortho)
                                          : static_cast<IProjection&>(persp);
}

}  // namespace s21