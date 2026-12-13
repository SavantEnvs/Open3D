// PointCloud::SegmentPlane (geometry/PointCloudSegmentation.cpp, RANSAC) on a fuzzed cloud.
// Input: 1 byte ransac_n, 1 byte iterations, 1 byte threshold, then mem::xyz text.
#include "fuzz_common.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/io/PointCloudIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 3) return -1;
    // Seeded per input so each result depends on the input alone.
    utility::random::Seed(0);
    int ransac_n = data[0] % 9;
    int iterations = 1 + data[1] % 50;
    double threshold = (data[2] + 1) / 256.0;
    data += 3; size -= 3;
    geometry::PointCloud pc;
    try {
        if (!io::ReadPointCloud(data, size, pc, {"mem::xyz"})) return 0;
        if (pc.points_.size() > 5000) return -1;  // RANSAC cost bound for throughput
        pc.SegmentPlane(threshold, ransac_n, iterations);
    } catch (const std::exception &) {}
    return 0;
}
