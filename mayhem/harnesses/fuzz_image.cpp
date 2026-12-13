// Image decoders (io/file_format/FilePNG.cpp via libpng, FileJPG.cpp via libjpeg) through
// io::ReadImageFromMemory, straight on the input buffer.
#include "fuzz_common.h"
#include "open3d/geometry/Image.h"
#include "open3d/io/ImageIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    try {
        geometry::Image img;
        io::ReadImageFromMemory("png", data, size, img);
    } catch (const std::exception &) {}
    try {
        geometry::Image img;
        io::ReadImageFromMemory("jpg", data, size, img);
    } catch (const std::exception &) {}
    return 0;
}
