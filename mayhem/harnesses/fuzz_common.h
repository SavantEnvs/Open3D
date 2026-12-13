// Shared helpers for the Open3D fuzz harnesses.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "open3d/utility/Logging.h"
#include "open3d/utility/Random.h"

// Most Open3D readers take a file name and dispatch on its extension, so the
// input is written to a fresh temp file (in $TMPDIR, default /tmp) with the
// suffix the reader expects. The file is removed after every input.
class TempInput {
public:
    TempInput(const uint8_t *data, size_t size, const std::string &suffix) {
        const char *dir = getenv("TMPDIR");
        path_ = std::string(dir && *dir ? dir : "/tmp") + "/o3dfuzz-XXXXXX" + suffix;
        int fd = mkstemps(&path_[0], (int)suffix.size());
        if (fd < 0) { path_.clear(); return; }
        size_t off = 0;
        while (off < size) {
            ssize_t n = write(fd, data + off, size - off);
            if (n <= 0) break;
            off += (size_t)n;
        }
        close(fd);
    }
    ~TempInput() { if (!path_.empty()) unlink(path_.c_str()); }
    bool ok() const { return !path_.empty(); }
    const std::string &path() const { return path_; }

private:
    std::string path_;
};

// Process-wide settings that inputs cannot change: logging is silenced to
// errors (utility::LogError throws std::runtime_error, which harnesses catch
// as the library's documented failure path).
static inline void FuzzInitOpen3D() {
    open3d::utility::SetVerbosityLevel(open3d::utility::VerbosityLevel::Error);
}
