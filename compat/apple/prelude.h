// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// Build on the Mac paths (tools/build.py --apple-branches): the availability annotations of the open headers that nothing open defines are empty.
#pragma once
#define OS_OBJECT_USE_OBJC 0	// CFRunLoop.c declares os_release as a function
#define NS_RETURNS_RETAINED __attribute__((ns_returns_retained))
#include <Availability.h>
#undef __API_AVAILABLE
#define __API_AVAILABLE(...)
#undef __API_UNAVAILABLE
#define __API_UNAVAILABLE(...)
#undef __API_DEPRECATED
#define __API_DEPRECATED(...)
#undef __API_DEPRECATED_WITH_REPLACEMENT
#define __API_DEPRECATED_WITH_REPLACEMENT(...)
#undef __OSX_DEPRECATED
#define __OSX_DEPRECATED(...)
#undef __OSX_AVAILABLE
#define __OSX_AVAILABLE(...)
#define DYLD_DRIVERKIT_UNAVAILABLE
#define DYLD_EXCLAVEKIT_UNAVAILABLE
