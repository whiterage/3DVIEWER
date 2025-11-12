#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "model/obj_loader.h"

using s21::ObjLoader;

static std::string WriteTemp(const char* content) {
  char tmp[] = "/tmp/test_obj_XXXXXX";
  int fd = mkstemp(tmp);
  if (fd == -1) {
    return std::string("tmp_test.obj");
  }
  close(fd);
  std::string path(tmp);
  std::ofstream out(path);
  out << content;
  return path;
}

static void RemoveTemp(const std::string& path) {
  if (path.find("/tmp/") == 0) {
    std::remove(path.c_str());
  }
}

TEST(ObjLoader, BasicTri) {
  auto path = WriteTemp(
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 0 1 0\n"
      "f 1 2 3\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 3u);
  RemoveTemp(path);
}

TEST(ObjLoader, NegativeIndices) {
  auto path = WriteTemp(
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 0 1 0\n"
      "f -3 -2 -1\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.faces[0][0], 0);
  EXPECT_EQ(m.faces[0][1], 1);
  EXPECT_EQ(m.faces[0][2], 2);
  RemoveTemp(path);
}

TEST(ObjLoader, QuadFace) {
  auto path = WriteTemp(
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 1 1 0\n"
      "v 0 1 0\n"
      "f 1 2 3 4\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 4u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 4u);
  RemoveTemp(path);
}

TEST(ObjLoader, FaceWithTextureCoords) {
  auto path = WriteTemp(
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 0 1 0\n"
      "vt 0 0\n"
      "vt 1 0\n"
      "vt 0 1\n"
      "f 1/1 2/2 3/3\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 3u);
  RemoveTemp(path);
}

TEST(ObjLoader, FaceWithNormals) {
  auto path = WriteTemp(
      "v 0 0 0\n"
      "v 1 0 0\n"
      "v 0 1 0\n"
      "vn 0 0 1\n"
      "f 1/1/1 2/2/2 3/3/3\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 3u);
  RemoveTemp(path);
}

TEST(ObjLoader, CommentsAndEmptyLines) {
  auto path = WriteTemp(
      "# This is a comment\n"
      "\n"
      "v 0 0 0\n"
      "# Another comment\n"
      "v 1 0 0\n"
      "v 0 1 0\n"
      "f 1 2 3\n");
  auto m = ObjLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  RemoveTemp(path);
}

TEST(ObjLoader, InvalidFile) {
  EXPECT_THROW(ObjLoader::LoadFromFile("nonexistent_file.obj"),
               std::runtime_error);
}

TEST(ObjLoader, EmptyFile) {
  auto path = WriteTemp("");
  EXPECT_THROW(ObjLoader::LoadFromFile(path), std::runtime_error);
  RemoveTemp(path);
}

[[maybe_unused]] static bool StartsWith(const std::string& s, const char* pfx) {
  return s.rfind(pfx, 0) == 0;
}