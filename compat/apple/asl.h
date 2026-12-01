// SPDX-FileCopyrightText: 2026 Alexandru Balan
// SPDX-License-Identifier: BSD-2-Clause
//
// The calls of libsystem_asl that CFLog makes (the public interface of asl(3); the header is not among the fetched open sources).
#pragma once
typedef struct __asl_object_s *aslclient;
typedef struct __asl_object_s *aslmsg;
#define ASL_TYPE_MSG 0
#define ASL_OPT_NO_DELAY 0x00000002
#define ASL_KEY_LEVEL "Level"
#define ASL_KEY_MSG "Message"
#define ASL_LEVEL_EMERG 0
#define ASL_LEVEL_ALERT 1
#define ASL_LEVEL_CRIT 2
#define ASL_LEVEL_ERR 3
#define ASL_LEVEL_WARNING 4
#define ASL_LEVEL_NOTICE 5
#define ASL_LEVEL_INFO 6
#define ASL_LEVEL_DEBUG 7
#ifdef __cplusplus
extern "C" {
#endif
aslclient asl_open(const char *ident, const char *facility, unsigned int opts);
void asl_close(aslclient asl);
aslmsg asl_new(unsigned int type);
void asl_free(aslmsg msg);
int asl_set(aslmsg msg, const char *key, const char *value);
int asl_send(aslclient asl, aslmsg msg);
#ifdef __cplusplus
}
#endif
