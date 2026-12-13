// Known-answer tests for the Open3D readers and algorithms the fuzz targets exercise.
// Each case prints PASS/FAIL; the summary line "SELFTEST passed=N failed=M" is parsed by test.sh.
#include <cmath>
#include <cstdio>
#include <string>

#include "open3d/camera/PinholeCameraIntrinsic.h"
#include "open3d/geometry/PointCloud.h"
#include "open3d/geometry/TriangleMesh.h"
#include "open3d/camera/PinholeCameraTrajectory.h"
#include "open3d/geometry/Image.h"
#include "open3d/io/IJsonConvertibleIO.h"
#include "open3d/io/ImageIO.h"
#include "open3d/io/PinholeCameraTrajectoryIO.h"
#include "open3d/io/PointCloudIO.h"
#include "open3d/io/TriangleMeshIO.h"
#include "open3d/utility/Logging.h"
#include "open3d/utility/Random.h"

using namespace open3d;
static int passed = 0, failed = 0;
static void Check(const char *name, bool ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    (ok ? passed : failed)++;
}
static bool Near(double a, double b) { return std::fabs(a - b) < 1e-6; }

int main(int argc, char **argv) {
    utility::SetVerbosityLevel(utility::VerbosityLevel::Error);
    std::string d = argc > 1 ? argv[1] : "mayhem/test/data";
    {
        geometry::PointCloud pc;
        bool ok = io::ReadPointCloud(d + "/cube.pcd", pc);
        Check("pcd_read", ok && pc.points_.size() == 4);
        Check("pcd_values", pc.points_.size() == 4 && Near(pc.points_[3](0), 1.5) &&
                                    Near(pc.points_[3](1), 2.5) && Near(pc.points_[3](2), -3));
    }
    {
        geometry::TriangleMesh m;
        bool ok = io::ReadTriangleMeshFromPLY(d + "/tri.ply", m, {});
        Check("ply_mesh", ok && m.vertices_.size() == 4 && m.triangles_.size() == 2 &&
                                  m.triangles_[1](2) == 3);
        Check("ply_area", Near(m.GetSurfaceArea(), 1.0));
        geometry::PointCloud pc;
        Check("ply_points", io::ReadPointCloudFromPLY(d + "/tri.ply", pc, {}) && pc.points_.size() == 4);
    }
    {
        geometry::TriangleMesh m;
        bool ok = io::ReadTriangleMeshFromOFF(d + "/quad.off", m, {});
        Check("off_fan", ok && m.vertices_.size() == 4 && m.triangles_.size() == 2);
        Check("off_area", Near(m.GetSurfaceArea(), 4.0));
    }
    {
        geometry::PointCloud pc;
        bool ok = io::ReadPointCloud(d + "/plane.xyz", pc);
        Check("xyz_read", ok && pc.points_.size() == 105);
        const char buf[] = "1 2 3\n4 5 6\n";
        geometry::PointCloud mp;
        ok = io::ReadPointCloud((const unsigned char *)buf, sizeof(buf) - 1, mp, {"mem::xyz"});
        Check("memxyz_read", ok && mp.points_.size() == 2 && Near(mp.points_[1](2), 6));
        utility::random::Seed(0);
        auto res = pc.SegmentPlane(0.01, 3, 200);
        Eigen::Vector4d plane = std::get<0>(res);
        auto inliers = std::get<1>(res);
        Check("segment_plane_inliers", inliers.size() == 100);
        Check("segment_plane_model", Near(std::fabs(plane(2)), 1.0) &&
                                             Near(std::fabs(plane(3)), 0.5));
    }
    {
        camera::PinholeCameraIntrinsic intr;
        std::FILE *f = std::fopen((d + "/intrinsic.json").c_str(), "rb");
        std::string s;
        char b[4096];
        size_t n;
        while (f && (n = std::fread(b, 1, sizeof(b), f)) > 0) s.append(b, n);
        if (f) std::fclose(f);
        bool ok = io::ReadIJsonConvertibleFromJSONString(s, intr);
        Check("json_intrinsic", ok && intr.width_ == 640 && intr.height_ == 480 &&
                                        Near(intr.GetFocalLength().first, 525.0));
    }
    {
        geometry::Image img;
        bool ok = io::ReadImage(d + "/rgb4x4.png", img);
        Check("png_decode", ok && img.width_ == 4 && img.height_ == 4 && img.num_of_channels_ == 3 &&
                                    *img.PointerAt<uint8_t>(3, 2, 0) == 180 &&
                                    *img.PointerAt<uint8_t>(3, 2, 1) == 120);
    }
    {
        camera::PinholeCameraTrajectory traj;
        bool ok = io::ReadPinholeCameraTrajectory(d + "/traj.log", traj);
        Check("log_trajectory", ok && traj.parameters_.size() == 2 &&
                                        Near(traj.parameters_[1].extrinsic_.inverse()(2, 3), 3.0) &&
                                        Near(traj.parameters_[0].extrinsic_.inverse()(0, 3), 0.5));
    }
    printf("SELFTEST passed=%d failed=%d\n", passed, failed);
    return failed ? 1 : 0;
}
