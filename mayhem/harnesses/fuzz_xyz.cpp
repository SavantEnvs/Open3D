// Text point-cloud readers: in-memory mem::xyz, then the file readers for
// .xyz/.xyzn/.xyzrgb/.pts (FileXYZ*.cpp, FilePTS.cpp); the first byte picks the extension.
#include "fuzz_common.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/io/PointCloudIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    static const char *kExt[] = {".xyz", ".xyzn", ".xyzrgb", ".pts"};
    const char *ext = kExt[data[0] % 4];
    data++; size--;
    try {
        geometry::PointCloud pc;
        io::ReadPointCloud(data, size, pc, {"mem::xyz"});
    } catch (const std::exception &) {}
    TempInput in(data, size, ext);
    if (!in.ok()) return 0;
    try {
        geometry::PointCloud pc;
        io::ReadPointCloud(in.path(), pc, {"auto", true, true, false});
    } catch (const std::exception &) {}
    return 0;
}
