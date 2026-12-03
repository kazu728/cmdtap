#include "../src/detector.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

static Input down(uint64_t ms, Side side) {
  return (Input){INPUT_COMMAND_DOWN, side, ms * 1'000'000};
}

static Input up(uint64_t ms, Side side) {
  return (Input){INPUT_COMMAND_UP, side, ms * 1'000'000};
}

static Input other(uint64_t ms) {
  return (Input){INPUT_OTHER, SIDE_NONE, ms * 1'000'000};
}

static int failures = 0;

// Feeds the inputs in order and compares the result of the last one.
static void expect(const char *name, Side expected, size_t count,
                   const Input inputs[]) {
  Detector detector = {0};
  Side actual = SIDE_NONE;
  for (size_t index = 0; index < count; ++index) {
    actual = detector_feed(&detector, inputs[index]);
  }
  if (actual != expected) {
    printf("%s: expected %d, got %d\n", name, expected, actual);
    ++failures;
  }
}

#define EXPECT(name, expected, ...)                                            \
  expect(name, expected, sizeof((Input[]){__VA_ARGS__}) / sizeof(Input),       \
         (Input[]){__VA_ARGS__})

int main(void) {
  const Side L = SIDE_LEFT;
  const Side R = SIDE_RIGHT;

  EXPECT("left tap", L, down(0, L), up(100, L));
  EXPECT("right tap", R, down(0, R), up(100, R));
  EXPECT("command with a key, click or scroll", SIDE_NONE, down(0, L),
         other(50), up(100, L));
  EXPECT("held just under a second", L, down(0, L), up(999, L));
  EXPECT("held for a second", SIDE_NONE, down(0, L), up(1000, L));
  EXPECT("modifier held before the tap", L, other(0), down(10, L), up(100, L));
  EXPECT("tap after a cancelled one", L, down(0, L), other(50), up(100, L),
         down(200, L), up(300, L));

  // Overlapping command keys: only the one pressed later is a tap.
  EXPECT("left, right, left up", SIDE_NONE, down(0, L), down(10, R), up(20, L));
  EXPECT("left, right, left up, right up", R, down(0, L), down(10, R),
         up(20, L), up(30, R));
  EXPECT("left, right, right up", R, down(0, L), down(10, R), up(20, R));
  EXPECT("left, right, right up, left up", SIDE_NONE, down(0, L), down(10, R),
         up(20, R), up(30, L));
  EXPECT("rolling left, right, left", L, down(0, L), down(10, R), up(20, L),
         down(30, L), up(40, R), up(50, L));

  if (failures != 0) {
    return EXIT_FAILURE;
  }
  puts("ok");
  return EXIT_SUCCESS;
}
