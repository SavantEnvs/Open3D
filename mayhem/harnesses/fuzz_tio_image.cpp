// Tensor image decoders (t/io/file_format/FilePNG.cpp, FileJPG.cpp) through t::io::ReadImageFromMemory,
// which picks PNG or JPEG by magic bytes (the path for textures embedded in GLB files).
#include "fuzz_common.h"
#include "open3d/t/geometry/Image.h"
#include "open3d/t/io/ImageIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    try {
        t::geometry::Image img;
        t::io::ReadImageFromMemory(data, size, img);
    } catch (const std::exception &) {
    }
    return 0;
}
