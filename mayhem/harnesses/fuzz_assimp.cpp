// Mesh readers routed to assimp (io/file_format/FileASSIMP.cpp) by io::ReadTriangleMesh: the first
// input byte picks the extension (.stl/.obj/.gltf/.glb/.fbx), the rest goes to a temp file.
#include "fuzz_common.h"
#include "open3d/geometry/TriangleMesh.h"
#include "open3d/io/TriangleMeshIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    static const char *const kExt[] = {".stl", ".obj", ".gltf", ".glb", ".fbx"};
    if (size < 1) return -1;
    TempInput in(data + 1, size - 1, kExt[data[0] % 5]);
    if (!in.ok()) return 0;
    try {
        geometry::TriangleMesh mesh;
        io::ReadTriangleMeshOptions opt;
        opt.enable_post_processing = false;
        opt.print_progress = false;
        io::ReadTriangleMesh(in.path(), mesh, opt);
    } catch (const std::exception &) {
    }
    return 0;
}
