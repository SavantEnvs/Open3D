// Tensor point-cloud reader for .splat (t/io/file_format/FileSPLAT.cpp) through t::io::ReadPointCloud,
// which dispatches on the file extension, so the input goes to a temp .splat file.
#include "fuzz_common.h"
#include "open3d/t/geometry/PointCloud.h"
#include "open3d/t/io/PointCloudIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    TempInput in(data, size, ".splat");
    if (!in.ok()) return 0;
    try {
        t::geometry::PointCloud pc;
        t::io::ReadPointCloud(in.path(), pc, {"auto", true, true, false});
    } catch (const std::exception &) {
    }
    return 0;
}
