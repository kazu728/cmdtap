#include "detector.h"

static const uint64_t max_hold_ns = 1'000'000'000;

Side detector_feed(Detector *detector, Input input) {
  switch (input.kind) {
  case INPUT_COMMAND_DOWN:
    detector->pending = input.side;
    detector->down_ns = input.time_ns;
    return SIDE_NONE;
  case INPUT_COMMAND_UP:
    if (detector->pending != input.side) {
      return SIDE_NONE;
    }
    detector->pending = SIDE_NONE;
    return input.time_ns - detector->down_ns < max_hold_ns ? input.side
                                                           : SIDE_NONE;
  case INPUT_OTHER:
    detector->pending = SIDE_NONE;
    return SIDE_NONE;
  }
  return SIDE_NONE;
}
