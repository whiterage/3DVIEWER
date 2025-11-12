#pragma once
#include <QMatrix4x4>

namespace s21 {

class Transform {
 public:
  void SetTranslation(float x, float y, float z) {
    tx_ = x;
    ty_ = y;
    tz_ = z;
  }
  void SetRotation(float x_deg, float y_deg, float z_deg) {
    rx_ = x_deg;
    ry_ = y_deg;
    rz_ = z_deg;
  }
  void SetScale(float s) { sx_ = sy_ = sz_ = s; }
  void SetScale(float sx, float sy, float sz) {
    sx_ = sx;
    sy_ = sy;
    sz_ = sz;
  }

  float tx() const { return tx_; }
  float ty() const { return ty_; }
  float tz() const { return tz_; }
  float rx() const { return rx_; }
  float ry() const { return ry_; }
  float rz() const { return rz_; }
  float sx() const { return sx_; }
  float sy() const { return sy_; }
  float sz() const { return sz_; }

  QMatrix4x4 ModelMatrix() const;

 private:
  float tx_{0}, ty_{0}, tz_{0};
  float rx_{0}, ry_{0}, rz_{0};
  float sx_{1}, sy_{1}, sz_{1};
};

}  // namespace s21