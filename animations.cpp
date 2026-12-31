#include "animations.hpp"
#include "clock_display.hpp"
#include "flipdot_interface.hpp"

#include <Arduino.h>
#include <algorithm>
#include <math.h>
#include <string.h>

static const int INVADER_W = 11;
static const int INVADER_H = 8;
static const int INVADER_X = 8; // where it stops
// The dots shake for a moment after turning, so every step gives them time to rest
static const uint32_t STEP_MS = 400;
static const uint32_t FAST_STEP_MS = 280; // blinking and jumping
static const uint32_t EXPLODE_MS = 200;
static const uint32_t COLUMN_MS = 30;     // the line and the laser

static const char *const INVADER[2][INVADER_H] = {
  {
    "..#.....#..",
    "...#...#...",
    "..#######..",
    ".##.###.##.",
    "###########",
    "#.#######.#",
    "#.#.....#.#",
    "...##.##...",
  },
  {
    "..#.....#..",
    "#..#...#..#",
    "#.#######.#",
    "###.###.###",
    "###########",
    ".#########.",
    "..#.....#..",
    ".#.......#.",
  },
};

static void set_dot(int x, int y) {
  if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
  screen_cursor.scr[y * SCREEN_W + x] = 1;
}

static void set_column(int x) {
  for (int y = 0; y < SCREEN_H; y += 1) set_dot(x, y);
}

static bool (*may_continue)() = nullptr;
static bool broken_off = false;

static void pause(uint32_t wait_ms) {
  const unsigned long start_ms = millis();
  do {
    if (may_continue != nullptr && !may_continue()) broken_off = true;
    if (broken_off) return;
    unsigned long elapsed = millis() - start_ms;
    if (elapsed < wait_ms) delay(std::min((unsigned long)10, wait_ms - elapsed));
  } while (millis() - start_ms < wait_ms);
}

// Draws the picture and waits. After breaking off it does nothing, so the rest
// of the animation passes at once.
// Not logged to serial, because that would slow the animation down.
static void show(uint32_t wait_ms) {
  if (broken_off) return;
  flipdot_write_screen(&screen_cursor, false);
  pause(wait_ms);
}

// The same, but the time of turning the dots counts too, so the speed is even
static void show_step(uint32_t step_ms) {
  const unsigned long start_ms = millis();
  if (broken_off) return;
  flipdot_write_screen(&screen_cursor, false);
  unsigned long elapsed = millis() - start_ms;
  pause(elapsed < step_ms ? step_ms - elapsed : 0);
}

static void show_invader(int pose, int x, int y, uint32_t wait_ms, bool eyes_closed = false) {
  clear_screen(&screen_cursor);
  for (int row = 0; row < INVADER_H; row += 1) {
    for (int col = 0; col < INVADER_W; col += 1) {
      bool is_eye = row == 3 && (col == 3 || col == 7);
      if (INVADER[pose][row][col] == '#' || (is_eye && eyes_closed)) set_dot(x + col, y + row);
    }
  }
  show(wait_ms);
}

static void test_all_dots() {
  for (int x = 0; x <= SCREEN_W; x += 1) {
    clear_screen(&screen_cursor);
    set_column(x); // the last one is outside and leaves the display empty
    show(COLUMN_MS);
  }
  pause(300);
}

static void walk_in() {
  int pose = 0;
  for (int x = 1 - INVADER_W; x <= INVADER_X; x += 2) {
    show_invader(pose, x, 0, STEP_MS);
    pose ^= 1;
  }
}

static void blink_wave_and_jump() {
  show_invader(0, INVADER_X, 0, 500);
  show_invader(0, INVADER_X, 0, FAST_STEP_MS, true);
  show_invader(0, INVADER_X, 0, FAST_STEP_MS);
  show_invader(0, INVADER_X, 0, FAST_STEP_MS, true);
  show_invader(0, INVADER_X, 0, 500);

  for (int i = 0; i < 3; i += 1) {
    show_invader(1, INVADER_X, 0, STEP_MS);
    show_invader(0, INVADER_X, 0, STEP_MS);
  }
  for (int i = 0; i < 2; i += 1) {
    show_invader(0, INVADER_X, 1, FAST_STEP_MS);
    show_invader(0, INVADER_X, 0, FAST_STEP_MS);
  }
}

static void explode() {
  const int center_x = INVADER_X + INVADER_W / 2;
  const int center_y = INVADER_H / 2;

  for (int step = 1; step <= 8; step += 1) {
    float scale = 1 + step * 0.4f;
    clear_screen(&screen_cursor);
    for (int row = 0; row < INVADER_H; row += 1) {
      for (int col = 0; col < INVADER_W; col += 1) {
        if (INVADER[0][row][col] != '#') continue;
        set_dot(center_x + lroundf((INVADER_X + col - center_x) * scale),
                center_y + lroundf((row - center_y) * scale));
      }
    }
    show(EXPLODE_MS);
  }
  clear_screen(&screen_cursor);
  show(400);
}

// A ship drives along the bottom and its laser uncovers the text
static void laser_text(const char *text) {
  clear_screen(&screen_cursor);
  check_error(put_string(&screen_cursor, text), "laser_text()");
  uint8_t target[SCREEN_SZ];
  memcpy(target, screen_cursor.scr, SCREEN_SZ);

  for (int x = 0; x <= SCREEN_W; x += 1) {
    clear_screen(&screen_cursor);
    for (int i = 0; i < SCREEN_SZ; i += 1) {
      if (i % SCREEN_W < x) screen_cursor.scr[i] = target[i];
    }
    if (x < SCREEN_W) {
      set_column(x);
      set_dot(x - 1, SCREEN_H - 1);
      set_dot(x + 1, SCREEN_H - 1);
    }
    show(COLUMN_MS);
  }
}

static void play_invader() {
  test_all_dots();
  walk_in();
  blink_wave_and_jump();
  explode();
  laser_text(" AGH");
  pause(1000);
}

// A falling block. The shapes are 4 x 4 dots, 4 bits per row from the top, the
// lowest bit is on the left.
struct Block {
  int8_t x, y;         // where the top left corner of the shape stops
  uint16_t shape;
  uint16_t first_shape; // some blocks turn after the first steps
};

// In the order of falling. Together they fill the three bottom rows exactly.
static const Block BLOCKS[] = {
  {5, 7, 0x72, 0x72},
  {18, 7, 0x72, 0x131},
  {3, 7, 0x36, 0x36},
  {16, 7, 0x36, 0x36},
  {0, 7, 0x71, 0x113},
  {12, 8, 0xf, 0xf},
  {5, 6, 0x47, 0x47},
  {13, 7, 0xf, 0x1111},
  {25, 7, 0x72, 0x72},
  {8, 8, 0xf, 0xf},
  {23, 7, 0x36, 0x231},
  {2, 6, 0x36, 0x36},
  {21, 7, 0x36, 0x36},
  {8, 6, 0x71, 0x113},
  {19, 6, 0x63, 0x63},
  {9, 6, 0x47, 0x47},
  {15, 6, 0xf, 0x1111},
  {21, 6, 0xf, 0xf},
  {0, 6, 0x27, 0x27},
  {12, 6, 0x17, 0x223},
  {25, 6, 0x47, 0x47},
};
static const int N_BLOCKS = sizeof(BLOCKS) / sizeof(BLOCKS[0]);
static const int BLOCK_INTERVAL = 4; // steps between two blocks
static const int TURN_AFTER = 3;     // steps
static const uint32_t FALL_STEP_MS = 160;
static const uint32_t FLASH_MS = 250;
static const uint32_t CLEAR_STEP_MS = 100;

static int shape_height(uint16_t shape) {
  int height = 0;
  for (; shape != 0; shape >>= 4) height += 1;
  return height;
}

// Returns false if the block is still falling
static bool draw_block(const Block &block, int step) {
  if (step < 0) return false;
  // every block begins just above the display
  const int bottom_y = block.y + shape_height(block.shape) - 1;
  const int y = std::min(bottom_y, step - 1);
  const uint16_t shape = step < TURN_AFTER ? block.first_shape : block.shape;
  const int top_y = y - shape_height(shape) + 1;
  for (int i = 0; i < 16; i += 1) {
    if (shape & (1 << i)) set_dot(block.x + i % 4, top_y + i / 4);
  }
  return y == bottom_y;
}

// The rows without the given number of dots on each side of the middle
static void draw_full_rows(int removed) {
  clear_screen(&screen_cursor);
  for (int y = SCREEN_H - 3; y < SCREEN_H; y += 1) {
    for (int x = 0; x < SCREEN_W / 2 - removed; x += 1) {
      set_dot(x, y);
      set_dot(SCREEN_W - 1 - x, y);
    }
  }
}

static void play_tetris() {
  clear_screen(&screen_cursor);
  show(400);

  bool all_down = false;
  for (int step = 0; !all_down; step += 1) {
    clear_screen(&screen_cursor);
    all_down = true;
    for (int i = 0; i < N_BLOCKS; i += 1) all_down &= draw_block(BLOCKS[i], step - i * BLOCK_INTERVAL);
    show_step(FALL_STEP_MS);
  }
  pause(300);

  for (int i = 0; i < 2; i += 1) {
    clear_screen(&screen_cursor);
    show(FLASH_MS);
    draw_full_rows(0);
    show(FLASH_MS);
  }
  for (int removed = 1; removed <= SCREEN_W / 2; removed += 1) {
    draw_full_rows(removed);
    show_step(CLEAR_STEP_MS);
  }
  pause(500);
}

void play_animation(Animation animation, bool (*continue_function)()) {
  may_continue = continue_function;
  broken_off = false;
  set_mask(&screen_cursor, 1);
  if (animation == Animation::INVADER) play_invader();
  if (animation == Animation::TETRIS) play_tetris();
}
