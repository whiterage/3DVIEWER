#include <gtest/gtest.h>

#include "model/mesh.h"

using s21::BuildEdges;
using s21::Mesh;
using s21::Vec3;

TEST(MeshEdges, TriAndQuad) {
  Mesh m;
  m.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}};
  m.faces = {{0, 1, 2}, {1, 3, 2}};
  auto e = BuildEdges(m);

  EXPECT_EQ(e.size(), 5u);
}

TEST(MeshEdges, SingleTriangle) {
  Mesh m;
  m.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
  m.faces = {{0, 1, 2}};
  auto e = BuildEdges(m);
  EXPECT_EQ(e.size(), 3u);
}

TEST(MeshEdges, Quad) {
  Mesh m;
  m.vertices = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}};
  m.faces = {{0, 1, 2, 3}};
  auto e = BuildEdges(m);
  EXPECT_EQ(e.size(), 4u);
}

TEST(MeshEdges, DuplicateEdges) {
  Mesh m;
  m.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
  m.faces = {{0, 1, 2}, {0, 1, 2}};
  auto e = BuildEdges(m);
  EXPECT_EQ(e.size(), 3u);
}

TEST(MeshEdges, EmptyMesh) {
  Mesh m;
  auto e = BuildEdges(m);
  EXPECT_EQ(e.size(), 0u);
}

TEST(MeshEdges, SingleEdge) {
  Mesh m;
  m.vertices = {{0, 0, 0}, {1, 0, 0}};
  m.faces = {{0, 1}};
  auto e = BuildEdges(m);
  EXPECT_EQ(e.size(), 1u);
}