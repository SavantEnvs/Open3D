// RPC message decoder (io/rpc/MessageUtils.cpp): DataBufferToMetaGeometry unpacks a msgpack Request
// header followed by a SetMeshData message and builds a t::geometry object from it. This is what the
// ZMQ receiver does with every network message.
#include <string>

#include "fuzz_common.h"
#include "open3d/io/rpc/MessageUtils.h"
#include "open3d/t/geometry/Geometry.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    std::string buf(reinterpret_cast<const char *>(data), size);
    try {
        auto r = io::rpc::DataBufferToMetaGeometry(buf);
    } catch (const std::exception &) {
    }
    return 0;
}
