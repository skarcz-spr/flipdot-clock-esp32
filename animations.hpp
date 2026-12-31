#pragma once

enum class Animation {
  NONE,
  // A space invader and AGH, about 15 s. It begins with a line that switches every
  // dot on and off, so it is also played after power-up, when their position is
  // not known yet. Leaves "AGH" on the display.
  INVADER,
  // Falling blocks fill three rows, about 14 s. Leaves an empty display.
  TETRIS,
};

// Returns after the end of the animation. may_continue is called often in the
// meantime, and when it returns false, the animation is broken off.
void play_animation(Animation animation, bool (*may_continue)() = nullptr);
