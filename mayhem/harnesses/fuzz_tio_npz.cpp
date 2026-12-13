// NumPy readers (t/io/NumpyIO.cpp): the first input byte picks .npy (ReadNpy: header + raw array)
// or .npz (ReadNpz: zip directory walk + embedded .npy entries); the rest goes to a temp file.
#include "fuzz_common.h"
#include "open3d/core/Tensor.h"
#include "open3d/t/io/NumpyIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    const bool npz = data[0] & 1;
    TempInput in(data + 1, size - 1, npz ? ".npz" : ".npy");
    if (!in.ok()) return 0;
    try {
        if (npz) {
            auto m = t::io::ReadNpz(in.path());
        } else {
            core::Tensor t = t::io::ReadNpy(in.path());
        }
    } catch (const std::exception &) {
    }
    return 0;
}
