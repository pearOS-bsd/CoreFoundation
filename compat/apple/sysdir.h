// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// The public interface of sysdir(3) (libsystem_coreservices) that CFSystemDirectories.c uses; the header is not among the open sources.
#pragma once
typedef unsigned int sysdir_search_path_directory_t;
typedef unsigned int sysdir_search_path_domain_mask_t;
typedef unsigned int sysdir_search_path_enumeration_state;
sysdir_search_path_enumeration_state sysdir_start_search_path_enumeration(sysdir_search_path_directory_t dir, sysdir_search_path_domain_mask_t mask);
sysdir_search_path_enumeration_state sysdir_get_next_search_path_enumeration(sysdir_search_path_enumeration_state state, char *path);
