// SPDX-License-Identifier: BSD-2-Clause
// Does a Cocoa program reach applicationDidFinishLaunching on this CoreFoundation?  Writes the steps to the file argv[1] or stdout.
#import <Cocoa/Cocoa.h>

@interface Delegate : NSObject <NSApplicationDelegate> @end
static FILE *out;
static void say(const char *s) { fprintf(out, "%s\n", s); fflush(out); }
@implementation Delegate
- (void)applicationWillFinishLaunching:(NSNotification *)n { say("willFinishLaunching"); }
- (void)applicationDidFinishLaunching:(NSNotification *)n { say("didFinishLaunching"); exit(0); }
- (BOOL)applicationShouldOpenUntitledFile:(NSApplication *)a { say("shouldOpenUntitled"); return NO; }
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        out = argc > 1 && argv[1][0] == '/' ? fopen(argv[1], "a") : stdout;
        NSApplication *app = [NSApplication sharedApplication];
        static Delegate *delegate;
        delegate = [Delegate new];
        app.delegate = delegate;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 20 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ say("timeout"); exit(2); });
        [app run];
    }
}
