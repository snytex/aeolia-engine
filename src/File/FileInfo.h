/**
 * @file FileInfo.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <sstream>

namespace aeo::file {
    struct FileInfo {
        std::string path;
        std::string name;
        std::string ext;
        std::string dir;
    };
} // namespace aeo::file
