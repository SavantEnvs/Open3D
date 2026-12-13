// PCD reader (io/file_format/FilePCD.cpp): header, ascii/binary/binary_compressed (lzf) bodies.
#include "fuzz_common.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/io/PointCloudIO.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    TempInput in(data, size, ".pcd");
    if (!in.ok()) return 0;
    open3d::geometry::PointCloud pc;
    try {
        open3d::io::ReadPointCloud(in.path(), pc, {"auto", true, true, false});
    } catch (const std::exception &) {
    }
    return 0;
}
