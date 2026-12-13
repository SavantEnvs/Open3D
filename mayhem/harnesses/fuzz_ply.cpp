// PLY readers (io/file_format/FilePLY.cpp + rply): point cloud, mesh, line set, voxel grid.
#include "fuzz_common.h"
#include "open3d/geometry/LineSet.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/geometry/TriangleMesh.h"
#include "open3d/geometry/VoxelGrid.h"
#include "open3d/io/LineSetIO.h"
#include "open3d/io/PointCloudIO.h"
#include "open3d/io/TriangleMeshIO.h"
#include "open3d/io/VoxelGridIO.h"

using namespace open3d;

extern "C" int LLVMFuzzerInitialize(int *, char ***) { FuzzInitOpen3D(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    TempInput in(data, size, ".ply");
    if (!in.ok()) return 0;
    try {
        geometry::PointCloud pc;
        io::ReadPointCloudFromPLY(in.path(), pc, {});
    } catch (const std::exception &) {}
    try {
        geometry::TriangleMesh mesh;
        io::ReadTriangleMeshFromPLY(in.path(), mesh, {});
    } catch (const std::exception &) {}
    try {
        geometry::LineSet ls;
        io::ReadLineSetFromPLY(in.path(), ls, false);
    } catch (const std::exception &) {}
    try {
        geometry::VoxelGrid vg;
        io::ReadVoxelGridFromPLY(in.path(), vg, false);
    } catch (const std::exception &) {}
    return 0;
}
