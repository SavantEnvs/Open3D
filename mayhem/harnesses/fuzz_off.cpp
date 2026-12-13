// OFF mesh reader (io/file_format/FileOFF.cpp): counts, COFF/NOFF, polygon fan triangulation.
#include "fuzz_common.h"
#include "open3d/geometry/TriangleMesh.h"
#include "open3d/io/TriangleMeshIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    TempInput in(data, size, ".off");
    if (!in.ok()) return 0;
    try {
        geometry::TriangleMesh mesh;
        io::ReadTriangleMeshFromOFF(in.path(), mesh, {});
    } catch (const std::exception &) {}
    return 0;
}
