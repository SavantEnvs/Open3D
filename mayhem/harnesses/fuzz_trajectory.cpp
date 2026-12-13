// Camera trajectory readers (io/file_format/FileLOG.cpp, FileTUM.cpp) via
// io::ReadPinholeCameraTrajectory; the first byte picks .log or .tum.
#include "fuzz_common.h"
#include "open3d/camera/PinholeCameraTrajectory.h"
#include "open3d/io/PinholeCameraTrajectoryIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    const char *ext = (data[0] & 1) ? ".tum" : ".log";
    TempInput in(data + 1, size - 1, ext);
    if (!in.ok()) return 0;
    try {
        camera::PinholeCameraTrajectory traj;
        io::ReadPinholeCameraTrajectory(in.path(), traj);
    } catch (const std::exception &) {}
    return 0;
}
