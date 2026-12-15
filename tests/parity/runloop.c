/* SPDX-License-Identifier: BSD-2-Clause */
/* run loop (timers, sources, observers, blocks), Mach port and message port, notification centre, streams, file descriptor */
#include "t.h"
#include <pthread.h>
#include <mach/mach.h>
static int fired;
static void obs(CFRunLoopObserverRef o, CFRunLoopActivity a, void *i) { out("observer", "%lu", (unsigned long)a); }
static void timer(CFRunLoopTimerRef t, void *i) { out("timer", "%s %d", (char *)i, ++fired); }
static void perform(void *i) { out("source0", "%s", (char *)i); }
static void note(CFNotificationCenterRef c, void *o, CFStringRef name, const void *obj, CFDictionaryRef info) { out("notification", "%s %s %ld", cs(name), cs(obj), info ? (long)CFDictionaryGetCount(info) : -1); }
static CFDataRef msg(CFMessagePortRef p, SInt32 id, CFDataRef data, void *info)
{
	out("message.got", "id %d len %ld", (int)id, (long)CFDataGetLength(data));
	return CFDataCreate(NULL, (const UInt8 *)"reply", 5);
}
static void machcb(CFMachPortRef p, void *m, CFIndex size, void *info) { out("machport.got", "id %d size %ld", ((mach_msg_header_t *)m)->msgh_id, (long)size); CFRunLoopStop(CFRunLoopGetCurrent()); }
static void fdcb(CFFileDescriptorRef f, CFOptionFlags t, void *i) { out("fd.callback", "%lu", (unsigned long)t); CFRunLoopStop(CFRunLoopGetCurrent()); }
static CFMessagePortRef server;
static void *serve(void *arg)
{
	CFRunLoopAddSource(CFRunLoopGetCurrent(), CFMessagePortCreateRunLoopSource(NULL, server, 0), kCFRunLoopDefaultMode);
	CFRunLoopRunInMode(kCFRunLoopDefaultMode, 3, false);
	return NULL;
}
int main(void)
{
	start();
	CFRunLoopRef rl = CFRunLoopGetCurrent();
	out("main", "%d", rl == CFRunLoopGetMain());
	out("run.empty", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false));
	CFRunLoopObserverRef o = CFRunLoopObserverCreate(NULL, kCFRunLoopAllActivities, true, 0, obs, NULL);
	CFRunLoopAddObserver(rl, o, kCFRunLoopDefaultMode);
	CFRunLoopTimerContext a = { 0, "once" };
	CFRunLoopTimerRef t = CFRunLoopTimerCreate(NULL, CFAbsoluteTimeGetCurrent() + 0.02, 0, 0, 0, timer, &a);
	CFRunLoopAddTimer(rl, t, kCFRunLoopDefaultMode);
	out("run.timer", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.2, false));
	out("timer.valid", "%d", CFRunLoopTimerIsValid(t));
	CFRunLoopRemoveObserver(rl, o, kCFRunLoopDefaultMode);
	CFRunLoopSourceContext sc = { 0, "signalled", NULL, NULL, NULL, NULL, NULL, NULL, NULL, perform };
	CFRunLoopSourceRef src = CFRunLoopSourceCreate(NULL, 0, &sc);
	CFRunLoopAddSource(rl, src, kCFRunLoopCommonModes);
	CFRunLoopSourceSignal(src);
	out("run.source", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.5, true));
	CFRunLoopPerformBlock(rl, kCFRunLoopDefaultMode, ^{ out("block", "ran"); });
	out("run.block", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false));
	out("contains", "%d %d", CFRunLoopContainsSource(rl, src, kCFRunLoopDefaultMode), CFRunLoopContainsSource(rl, src, S("other")));
	out("mode", "%s", cs(CFRunLoopCopyCurrentMode(rl)));
	CFRunLoopRemoveSource(rl, src, kCFRunLoopCommonModes);

	CFNotificationCenterRef nc = CFNotificationCenterGetLocalCenter();
	CFNotificationCenterAddObserver(nc, "me", note, S("pear.test"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
	CFNotificationCenterPostNotification(nc, S("pear.test"), S("obj"), NULL, true);
	CFNotificationCenterRemoveObserver(nc, "me", S("pear.test"), NULL);
	CFNotificationCenterPostNotification(nc, S("pear.test"), S("after-remove"), NULL, true);

	CFMachPortContext mc = { 0 };
	Boolean should = 0;
	CFMachPortRef mp = CFMachPortCreate(NULL, machcb, &mc, &should);
	out("machport", "%d valid %d", mp != NULL, mp && CFMachPortIsValid(mp));
	if (mp) {
		CFRunLoopAddSource(rl, CFMachPortCreateRunLoopSource(NULL, mp, 0), kCFRunLoopDefaultMode);
		mach_msg_header_t h = { MACH_MSGH_BITS(MACH_MSG_TYPE_MAKE_SEND, 0), sizeof h, CFMachPortGetPort(mp), MACH_PORT_NULL, 0, 77 };
		out("machport.send", "%d", mach_msg(&h, MACH_SEND_MSG, sizeof h, 0, 0, 0, 0));
		out("run.machport", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1, false));
		CFMachPortInvalidate(mp);
		out("machport.invalid", "%d", CFMachPortIsValid(mp));
	}
	char name[128];
	snprintf(name, sizeof name, "org.pearos.parity.%d", (int)getpid());
	CFStringRef n = CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8);
	server = CFMessagePortCreateLocal(NULL, n, msg, NULL, NULL);
	out("message.local", "%d", server != NULL);
	if (server) {
		pthread_t th;
		pthread_create(&th, NULL, serve, NULL);
		CFMessagePortRef remote = CFMessagePortCreateRemote(NULL, n);
		out("message.remote", "%d", remote != NULL);
		if (remote) {
			CFDataRef reply = NULL;
			SInt32 rc = CFMessagePortSendRequest(remote, 9, CFDataCreate(NULL, (const UInt8 *)"ping", 4), 2, 2, kCFRunLoopDefaultMode, &reply);
			out("message.send", "%d reply %ld", (int)rc, reply ? (long)CFDataGetLength(reply) : -1);
		}
	}

	int fds[2];
	pipe(fds);
	CFFileDescriptorRef fd = CFFileDescriptorCreate(NULL, fds[0], false, fdcb, NULL);
	CFFileDescriptorEnableCallBacks(fd, kCFFileDescriptorReadCallBack);
	CFRunLoopAddSource(rl, CFFileDescriptorCreateRunLoopSource(NULL, fd, 0), kCFRunLoopDefaultMode);
	write(fds[1], "x", 1);
	out("run.fd", "%d", (int)CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1, false));

	UInt8 buf[64] = "";
	CFReadStreamRef rs = CFReadStreamCreateWithBytesNoCopy(NULL, (const UInt8 *)"stream bytes", 12, kCFAllocatorNull);
	out("stream.open", "%d", CFReadStreamOpen(rs));
	long got = CFReadStreamRead(rs, buf, sizeof buf);
	out("stream.read", "%ld %.12s status %ld", got, buf, (long)CFReadStreamGetStatus(rs));
	out("stream.eof", "%ld status %ld", (long)CFReadStreamRead(rs, buf, sizeof buf), (long)CFReadStreamGetStatus(rs));
	CFWriteStreamRef ws = CFWriteStreamCreateWithAllocatedBuffers(NULL, NULL);
	CFWriteStreamOpen(ws);
	out("stream.write", "%ld", (long)CFWriteStreamWrite(ws, buf, 6));
	CFDataRef w = CFWriteStreamCopyProperty(ws, kCFStreamPropertyDataWritten);
	out("stream.written", "%ld", w ? (long)CFDataGetLength(w) : -1);
	return 0;
}
