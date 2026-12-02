#pragma once

#include <stdint.h>

typedef enum {
  SIDE_NONE,
  SIDE_LEFT,
  SIDE_RIGHT,
} Side;

typedef enum {
  INPUT_COMMAND_DOWN,
  INPUT_COMMAND_UP,
  // A key, another modifier or a mouse button went down, or the wheel moved.
  INPUT_OTHER,
} InputKind;

typedef struct {
  InputKind kind;
  // Used only by INPUT_COMMAND_DOWN and INPUT_COMMAND_UP.
  Side side;
  uint64_t time_ns;
} Input;

typedef struct {
  Side pending;
  uint64_t down_ns;
} Detector;

// Follows to_if_alone of Karabiner-Elements 16.0.0: a command key counts as
// tapped when nothing else goes down before its release and it was held for
// less than a second. Modifiers already held when it goes down do not matter,
// and a second command key takes over from the first.
//
// Returns the side whose tap has just completed, or SIDE_NONE.
Side detector_feed(Detector *detector, Input input);
