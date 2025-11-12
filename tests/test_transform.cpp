#include <gtest/gtest.h>

#include <QMatrix4x4>

#include "model/transform.h"

using s21::Transform;

TEST(Transform, ScaleTranslateOrder) {
  Transform t;
  t.SetScale(2.0f);
  t.SetRotation(0, 0, 0);
  t.SetTranslation(1.0f, 0.0f, 0.0f);
  QMatrix4x4 m = t.ModelMatrix();
  QVector4D p(1, 0, 0, 1);
  auto r = m * p;

  EXPECT_NEAR(r.x(), 3.0f, 1e-5);
  EXPECT_NEAR(r.y(), 0.0f, 1e-5);
  EXPECT_NEAR(r.z(), 0.0f, 1e-5);
}

TEST(Transform, BasicTranslation) {
  Transform t;
  t.SetTranslation(5.0f, 10.0f, 15.0f);
  EXPECT_FLOAT_EQ(t.tx(), 5.0f);
  EXPECT_FLOAT_EQ(t.ty(), 10.0f);
  EXPECT_FLOAT_EQ(t.tz(), 15.0f);

  QMatrix4x4 m = t.ModelMatrix();
  QVector4D p(0, 0, 0, 1);
  auto r = m * p;
  EXPECT_NEAR(r.x(), 5.0f, 1e-5);
  EXPECT_NEAR(r.y(), 10.0f, 1e-5);
  EXPECT_NEAR(r.z(), 15.0f, 1e-5);
}

TEST(Transform, BasicRotation) {
  Transform t;
  t.SetRotation(90.0f, 0.0f, 0.0f);
  EXPECT_FLOAT_EQ(t.rx(), 90.0f);
  EXPECT_FLOAT_EQ(t.ry(), 0.0f);
  EXPECT_FLOAT_EQ(t.rz(), 0.0f);

  QMatrix4x4 m = t.ModelMatrix();
  QVector4D p(0, 1, 0, 1);
  auto r = m * p;

  EXPECT_NEAR(r.x(), 0.0f, 1e-4);
  EXPECT_NEAR(r.y(), 0.0f, 1e-4);
  EXPECT_NEAR(r.z(), 1.0f, 1e-4);
}

TEST(Transform, BasicScale) {
  Transform t;
  t.SetScale(3.0f);
  EXPECT_FLOAT_EQ(t.sx(), 3.0f);
  EXPECT_FLOAT_EQ(t.sy(), 3.0f);
  EXPECT_FLOAT_EQ(t.sz(), 3.0f);

  QMatrix4x4 m = t.ModelMatrix();
  QVector4D p(2, 2, 2, 1);
  auto r = m * p;
  EXPECT_NEAR(r.x(), 6.0f, 1e-5);
  EXPECT_NEAR(r.y(), 6.0f, 1e-5);
  EXPECT_NEAR(r.z(), 6.0f, 1e-5);
}

TEST(Transform, NonUniformScale) {
  Transform t;
  t.SetScale(2.0f, 3.0f, 4.0f);
  EXPECT_FLOAT_EQ(t.sx(), 2.0f);
  EXPECT_FLOAT_EQ(t.sy(), 3.0f);
  EXPECT_FLOAT_EQ(t.sz(), 4.0f);

  QMatrix4x4 m = t.ModelMatrix();
  QVector4D p(1, 1, 1, 1);
  auto r = m * p;
  EXPECT_NEAR(r.x(), 2.0f, 1e-5);
  EXPECT_NEAR(r.y(), 3.0f, 1e-5);
  EXPECT_NEAR(r.z(), 4.0f, 1e-5);
}