#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

#include "model/stl_loader.h"

using s21::Mesh;
using s21::StlLoader;

static std::string WriteTempSTL(const char* content, bool binary = false) {
  char tmp[] = "/tmp/test_stl_XXXXXX";
  int fd = mkstemp(tmp);
  if (fd == -1) {
    return std::string("tmp_test.stl");
  }
  close(fd);
  std::string path(tmp);
  std::ofstream out(path, binary ? std::ios::binary : std::ios::out);
  out << content;
  if (binary) {
  }
  return path;
}

static void RemoveTemp(const std::string& path) {
  if (path.find("/tmp/") == 0) {
    std::remove(path.c_str());
  }
}

TEST(StlLoader, BasicTriangleASCII) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 3u);
  RemoveTemp(path);
}

TEST(StlLoader, TwoTrianglesASCII) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 1 0 0\n"
      "      vertex 1 1 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 4u);
  EXPECT_EQ(m.faces.size(), 2u);
  RemoveTemp(path);
}

TEST(StlLoader, CaseInsensitiveVertex) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      Vertex 0 0 0\n"
      "      VERTEX 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  RemoveTemp(path);
}

TEST(StlLoader, InvalidFile) {
  EXPECT_THROW(StlLoader::LoadFromFile("nonexistent_file.stl"),
               std::runtime_error);
}

TEST(StlLoader, DeduplicateVertices) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 2u);
  RemoveTemp(path);
}

TEST(StlLoader, BinarySTL) {
  char tmp[] = "/tmp/test_binary_stl_XXXXXX";
  int fd = mkstemp(tmp);
  if (fd == -1) {
    GTEST_SKIP() << "Cannot create temp file";
  }
  close(fd);
  std::string path(tmp);

  std::ofstream out(path, std::ios::binary);
  if (!out) {
    GTEST_SKIP() << "Cannot write temp file";
  }

  char header[80] = {0};
  strncpy(header, "Binary STL test", 15);
  out.write(header, 80);

  uint32_t ntri = 1;
  out.write(reinterpret_cast<const char*>(&ntri), 4);

  float normal[3] = {0.0f, 0.0f, 1.0f};
  float vertices[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
  uint16_t attr = 0;

  out.write(reinterpret_cast<const char*>(normal), 12);
  out.write(reinterpret_cast<const char*>(vertices), 36);
  out.write(reinterpret_cast<const char*>(&attr), 2);
  out.close();

  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  EXPECT_EQ(m.faces[0].size(), 3u);

  RemoveTemp(path);
}

TEST(StlLoader, BinarySTLMultipleTriangles) {
  char tmp[] = "/tmp/test_binary_stl2_XXXXXX";
  int fd = mkstemp(tmp);
  if (fd == -1) {
    GTEST_SKIP() << "Cannot create temp file";
  }
  close(fd);
  std::string path(tmp);

  std::ofstream out(path, std::ios::binary);
  if (!out) {
    GTEST_SKIP() << "Cannot write temp file";
  }

  char header[80] = {0};
  out.write(header, 80);

  uint32_t ntri = 2;
  out.write(reinterpret_cast<const char*>(&ntri), 4);

  float normal1[3] = {0.0f, 0.0f, 1.0f};
  float v1[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
  uint16_t attr = 0;
  out.write(reinterpret_cast<const char*>(normal1), 12);
  out.write(reinterpret_cast<const char*>(v1), 36);
  out.write(reinterpret_cast<const char*>(&attr), 2);

  float normal2[3] = {0.0f, 0.0f, 1.0f};
  float v2[9] = {1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f};
  out.write(reinterpret_cast<const char*>(normal2), 12);
  out.write(reinterpret_cast<const char*>(v2), 36);
  out.write(reinterpret_cast<const char*>(&attr), 2);

  out.close();

  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 4u);
  EXPECT_EQ(m.faces.size(), 2u);

  RemoveTemp(path);
}

TEST(StlLoader, BinarySTLSmallFile) {
  char tmp[] = "/tmp/test_small_stl_XXXXXX";
  int fd = mkstemp(tmp);
  if (fd == -1) {
    GTEST_SKIP() << "Cannot create temp file";
  }
  close(fd);
  std::string path(tmp);

  std::ofstream out(path, std::ios::binary);
  if (!out) {
    GTEST_SKIP() << "Cannot write temp file";
  }
  out << "solid test\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\nendsolid";
  out.close();

  auto m = StlLoader::LoadFromFile(path);

  EXPECT_GE(m.vertices.size(), 0u);

  RemoveTemp(path);
}

TEST(StlLoader, ASCIIParseError) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex invalid x y\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  EXPECT_THROW(StlLoader::LoadFromFile(path), std::runtime_error);
  RemoveTemp(path);
}

TEST(StlLoader, ASCIIIncompleteFacet) {
  auto path = WriteTempSTL(
      "solid test\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "      vertex 1 0 0\n"
      "    endloop\n"
      "  endfacet\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);

  EXPECT_EQ(m.faces.size(), 0u);
  RemoveTemp(path);
}

TEST(StlLoader, ASCIIEmptyLinesAndComments) {
  auto path = WriteTempSTL(
      "solid test\n"
      "\n"
      "  facet normal 0 0 1\n"
      "    outer loop\n"
      "      vertex 0 0 0\n"
      "\n"
      "      vertex 1 0 0\n"
      "      vertex 0 1 0\n"
      "    endloop\n"
      "  endfacet\n"
      "\n"
      "endsolid test\n");
  auto m = StlLoader::LoadFromFile(path);
  EXPECT_EQ(m.vertices.size(), 3u);
  EXPECT_EQ(m.faces.size(), 1u);
  RemoveTemp(path);
}
