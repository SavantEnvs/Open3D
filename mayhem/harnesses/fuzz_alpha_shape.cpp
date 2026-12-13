// Alpha-shape surface reconstruction (geometry/SurfaceReconstructionAlphaShape.cpp, upstream fix
// c75c6b1f6f): the input is alpha (one float) then xyz float triples; Qhull's Delaunay
// tetrahedralization runs on the points, then the alpha filter, tensor conversion and VTK normals.
#include <cmath>
#include <cstring>

#include "fuzz_common.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/geometry/TriangleMesh.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 4) return -1;
    float alpha;
    memcpy(&alpha, data, 4);
    data += 4; size -= 4;
    geometry::PointCloud pc;
    for (size_t i = 0; i + 12 <= size && pc.points_.size() < 512; i += 12) {
        float p[3];
        memcpy(p, data + i, 12);
        pc.points_.emplace_back(p[0], p[1], p[2]);
    }
    try {
        auto mesh = geometry::TriangleMesh::CreateFromPointCloudAlphaShape(pc, alpha);
    } catch (const std::exception &) {
    }
    return 0;
}
