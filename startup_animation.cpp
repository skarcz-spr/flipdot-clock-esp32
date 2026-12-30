#include "startup_animation.hpp"
#include "clock_display.hpp"
#include "flipdot_interface.hpp"

#include <Arduino.h>
#include <math.h>
#include <string.h>

static const int INVADER_W = 11;
static const int INVADER_H = 8;
static const int INVADER_X = 8; // where it stops
static const uint32_t STEP_MS = 260;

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

// Not logged to serial, because that would slow the animation down
static void show(uint32_t wait_ms) {
  flipdot_write_screen(&screen_cursor, false);
  if (wait_ms > 0) delay(wait_ms);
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
    show(0);
  }
  delay(300);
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
  show_invader(0, INVADER_X, 0, 140, true);
  show_invader(0, INVADER_X, 0, 180);
  show_invader(0, INVADER_X, 0, 140, true);
  show_invader(0, INVADER_X, 0, 500);

  for (int i = 0; i < 3; i += 1) {
    show_invader(1, INVADER_X, 0, STEP_MS);
    show_invader(0, INVADER_X, 0, STEP_MS);
  }
  for (int i = 0; i < 2; i += 1) {
    show_invader(0, INVADER_X, 1, 160);
    show_invader(0, INVADER_X, 0, 160);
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
    show(100);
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
    show(0);
  }
}

void play_startup_animation() {
  set_mask(&screen_cursor, 1);
  test_all_dots();
  walk_in();
  blink_wave_and_jump();
  explode();
  laser_text(" AGH");
  delay(1000);
}
