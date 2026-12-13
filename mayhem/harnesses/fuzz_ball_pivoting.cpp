// TriangleMesh::CreateFromPointCloudBallPivoting (geometry/SurfaceReconstructionBallPivoting.cpp)
// on a fuzzed oriented cloud read by the .xyzn reader. Input: 1 byte radius count + radii bytes, then xyzn text.
#include <vector>

#include "fuzz_common.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/geometry/TriangleMesh.h"
#include "open3d/io/PointCloudIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    size_t nr = 1 + data[0] % 4;
    if (size < 1 + nr) return -1;
    std::vector<double> radii;
    for (size_t i = 0; i < nr; i++) radii.push_back((data[1 + i] + 1) / 64.0);
    data += 1 + nr; size -= 1 + nr;
    TempInput in(data, size, ".xyzn");
    if (!in.ok()) return 0;
    geometry::PointCloud pc;
    try {
        if (!io::ReadPointCloud(in.path(), pc, {"auto", true, true, false})) return 0;
        if (pc.points_.size() > 2000) return -1;  // pivoting cost bound for throughput
        geometry::TriangleMesh::CreateFromPointCloudBallPivoting(pc, radii);
    } catch (const std::exception &) {}
    return 0;
}
