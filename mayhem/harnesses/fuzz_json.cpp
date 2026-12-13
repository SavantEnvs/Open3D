// JSON deserializers (io/file_format/FileJSON.cpp + ConvertFromJsonValue of each
// IJsonConvertible type): pose graph, camera trajectory/parameters/intrinsic, octree.
#include <memory>

#include "fuzz_common.h"
#include "open3d/camera/PinholeCameraIntrinsic.h"
#include "open3d/camera/PinholeCameraParameters.h"
#include "open3d/camera/PinholeCameraTrajectory.h"
#include "open3d/geometry/Octree.h"
#include "open3d/io/IJsonConvertibleIO.h"
#include "open3d/pipelines/registration/PoseGraph.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

template <class T>
static void Try(const std::string &s) {
    try {
        T obj;
        io::ReadIJsonConvertibleFromJSONString(s, obj);
    } catch (const std::exception &) {}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    std::string s(reinterpret_cast<const char *>(data), size);
    Try<pipelines::registration::PoseGraph>(s);
    Try<camera::PinholeCameraTrajectory>(s);
    Try<camera::PinholeCameraParameters>(s);
    Try<camera::PinholeCameraIntrinsic>(s);
    Try<geometry::Octree>(s);
    return 0;
}
