/*
 * @file FileInfo.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <string>
#include <sstream>

namespace vaeron::file {
    struct FileInfo {
        std::string path;
        std::string name;
        std::string ext;
        std::string dir;
    };
} // namespace vaeron::file
