#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

static void usage() {
  std::cerr << "usage: meshgen grid <nx> <ny> <out.obj> [tri]\n"
               "       nx*ny = vertices count. If 'tri' present -> triangulate "
               "quads.\n";
}

int main(int argc, char** argv) {
  if (argc < 5) {
    usage();
    return 1;
  }
  std::string mode = argv[1];
  if (mode != "grid") {
    usage();
    return 1;
  }

  const long nx = std::strtol(argv[2], nullptr, 10);
  const long ny = std::strtol(argv[3], nullptr, 10);
  const std::string outPath = argv[4];
  const bool triangulate = (argc >= 6);

  if (nx <= 1 || ny <= 1) {
    std::cerr << "nx, ny must be > 1\n";
    return 2;
  }

  std::ofstream out(outPath, std::ios::binary);
  if (!out) {
    std::cerr << "cannot open: " << outPath << "\n";
    return 3;
  }

  for (long y = 0; y < ny; ++y) {
    for (long x = 0; x < nx; ++x) {
      float fx = nx > 1 ? float(x) / float(nx - 1) : 0.0f;
      float fy = ny > 1 ? float(y) / float(ny - 1) : 0.0f;
      out << "v " << fx << " " << fy << " 0\n";
    }
  }

  auto vidx = [nx](long x, long y) -> long { return y * nx + x + 1; };

  for (long y = 0; y < ny - 1; ++y) {
    for (long x = 0; x < nx - 1; ++x) {
      long i0 = vidx(x, y);
      long i1 = vidx(x + 1, y);
      long i2 = vidx(x + 1, y + 1);
      long i3 = vidx(x, y + 1);
      if (triangulate) {
        out << "f " << i0 << " " << i1 << " " << i2 << "\n";
        out << "f " << i0 << " " << i2 << " " << i3 << "\n";
      } else {
        out << "f " << i0 << " " << i1 << " " << i2 << " " << i3 << "\n";
      }
    }
  }

  out.flush();
  std::cerr << "OK: wrote " << (nx * ny) << " vertices to " << outPath << " ("
            << (nx - 1) * (ny - 1) << " faces"
            << (triangulate ? " x2 (tris)" : " (quads)") << ")\n";
  return 0;
}