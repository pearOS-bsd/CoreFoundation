// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// For Apple's CFMachPort.c and CFMessagePort.c only (tools/build.py adds compat/applecf for the CF: sources: if the 6.0 sources saw a <dispatch/private.h>
// they would take paths that need the whole private interface): the interval timer source of libdispatch.
#pragma once
#include <dispatch/dispatch.h>
extern const struct dispatch_source_type_s _dispatch_source_type_interval;
#define DISPATCH_SOURCE_TYPE_INTERVAL (&_dispatch_source_type_interval)
// the 6.0 CFInternal.h takes <dispatch/private.h> being there to mean its names are too (libdispatch private/queue_private.h)
#define DISPATCH_QUEUE_OVERCOMMIT 0x2ull
