#include "transform.h"

namespace s21 {

QMatrix4x4 Transform::ModelMatrix() const {
  QMatrix4x4 m;
  m.setToIdentity();
  m.translate(tx_, ty_, tz_);
  m.rotate(rx_, 1.0f, 0.0f, 0.0f);
  m.rotate(ry_, 0.0f, 1.0f, 0.0f);
  m.rotate(rz_, 0.0f, 0.0f, 1.0f);
  m.scale(sx_, sy_, sz_);
  return m;
}

}  // namespace s21