// zanop.hpp - Zanop SDK public umbrella header.
//
// Zanop.cpp is a SDK library for Zanop OS, this library can be used to
// build apps for Zanop Desktop OS or any future variants of Zanop OS.
// Licensed under the GNU GPLv3-or-later (see COPYING).
#pragma once

#define ZANOP_SDK_VERSION_MAJOR 0
#define ZANOP_SDK_VERSION_MINOR 1
#define ZANOP_SDK_VERSION_PATCH 0
#define ZANOP_SDK_VERSION       "0.1.0"

#include "zanop/types.hpp"
#include "zanop/errno.hpp"
#include "zanop/syscall.hpp"
#include "zanop/fs.hpp"
#include "zanop/process.hpp"
#include "zanop/app.hpp"
#include "zanop/office.hpp"
#include "zanop/gui.hpp"
