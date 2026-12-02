#include "detector.h"

#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
  Detector detector;
  CFMachPortRef tap;
  // Flags of the last modifier event, to tell a press from a release.
  CGEventFlags flags;
  bool dry_run;
} App;

// Sends the same JIS key that Karabiner sends today instead of selecting the
// input source through an API, so switching behaves as it does now.
static void post_key(CGKeyCode virtual_key) {
  for (int step = 0; step < 2; ++step) {
    bool key_down = step == 0;
    CGEventRef event =
        CGEventCreateKeyboardEvent(nullptr, virtual_key, key_down);
    if (event == nullptr) {
      fputs("Error: Could not create a key event.\n", stderr);
      return;
    }
    // Without this the key would carry a command key that is still held, and
    // macOS ignores the JIS keys when command is set.
    CGEventSetFlags(event, 0);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
  }
}

static bool read_input(App *app, CGEventType type, CGEventRef event,
                       Input *input) {
  // CGEventGetTimestamp is not used: it is documented as nanoseconds but
  // counts in units of about 41.7 ns on Apple silicon.
  *input = (Input){
      .kind = INPUT_OTHER,
      .time_ns = clock_gettime_nsec_np(CLOCK_UPTIME_RAW),
  };

  if (type == kCGEventKeyDown || type == kCGEventLeftMouseDown ||
      type == kCGEventRightMouseDown || type == kCGEventOtherMouseDown) {
    return true;
  }
  if (type == kCGEventScrollWheel) {
    // Momentum scrolling continues after the fingers have left the trackpad.
    return CGEventGetIntegerValueField(event,
                                       kCGScrollWheelEventMomentumPhase) == 0;
  }
  if (type != kCGEventFlagsChanged) {
    return false;
  }

  // A modifier going down sets a bit that was clear before. The flags carry
  // separate bits for the left and right key of each modifier.
  CGEventFlags flags = CGEventGetFlags(event);
  bool pressed = (flags & ~app->flags) != 0;
  app->flags = flags;

  int64_t keycode = CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
  if (keycode == kVK_Command || keycode == kVK_RightCommand) {
    input->kind = pressed ? INPUT_COMMAND_DOWN : INPUT_COMMAND_UP;
    input->side = keycode == kVK_Command ? SIDE_LEFT : SIDE_RIGHT;
    return true;
  }
  return pressed;
}

static CGEventRef on_event([[maybe_unused]] CGEventTapProxy proxy,
                           CGEventType type, CGEventRef event, void *context) {
  App *app = context;
  if (type == kCGEventTapDisabledByTimeout ||
      type == kCGEventTapDisabledByUserInput) {
    // Events were missed while the tap was off; event is not a real event.
    CGEventTapEnable(app->tap, true);
    app->detector = (Detector){0};
    app->flags = 0;
    return event;
  }

  Input input;
  if (!read_input(app, type, event, &input)) {
    return event;
  }
  Side side = detector_feed(&app->detector, input);
  if (side == SIDE_NONE) {
    return event;
  }
  if (app->dry_run) {
    puts(side == SIDE_LEFT ? "left" : "right");
  } else {
    post_key(side == SIDE_LEFT ? kVK_JIS_Eisu : kVK_JIS_Kana);
  }
  return event;
}

int main(int argc, char **argv) {
  // --dry-run prints each tap instead of sending a key, to check the
  // detection from a terminal.
  App app = {0};
  if (argc > 1 && strcmp(argv[1], "--dry-run") == 0) {
    app.dry_run = true;
  }
  setvbuf(stdout, nullptr, _IOLBF, 0);

  // Each call shows the system dialog the first time it is denied.
  bool can_listen = CGRequestListenEventAccess();
  bool can_post = true;
  if (!app.dry_run) {
    can_post = CGRequestPostEventAccess();
  }
  CGEventMask mask = CGEventMaskBit(kCGEventFlagsChanged) |
                     CGEventMaskBit(kCGEventKeyDown) |
                     CGEventMaskBit(kCGEventLeftMouseDown) |
                     CGEventMaskBit(kCGEventRightMouseDown) |
                     CGEventMaskBit(kCGEventOtherMouseDown) |
                     CGEventMaskBit(kCGEventScrollWheel);
  if (can_listen && can_post) {
    // Listen-only: this process can never delay or change the user's input.
    app.tap =
        CGEventTapCreate(kCGHIDEventTap, kCGHeadInsertEventTap,
                         kCGEventTapOptionListenOnly, mask, on_event, &app);
  }
  if (app.tap == nullptr) {
    fprintf(stderr,
            "Error: Not permitted (input monitoring: %s, accessibility: %s).\n",
            can_listen ? "granted" : "missing",
            can_post ? "granted" : "missing");
    // A grant made after launch may not reach a running process, so exit and
    // let launchd start a fresh one. The pause leaves time for the dialogs.
    sleep(30);
    return EXIT_FAILURE;
  }

  CFRunLoopSourceRef source =
      CFMachPortCreateRunLoopSource(nullptr, app.tap, 0);
  if (source == nullptr) {
    fputs("Error: Could not create a run loop source.\n", stderr);
    CFRelease(app.tap);
    return EXIT_FAILURE;
  }
  CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
  CFRelease(source);
  CFRunLoopRun();

  CFRelease(app.tap);
  return EXIT_FAILURE;
}
