// Power cut in the middle of starting a new sector: does the log still keep 30 days months later?
#define main main_
#include "data_log_test.cpp"
#undef main
int main(int argc, char **argv) {
  const time_t T0 = 1798761600 + 77;
  int cut = atoi(argv[1]);
  wipe();
  WALL0 = T0;
  boot();
  while (!(sector_number == 10 && slot == SLOTS)) live(1, false);
  while (n_pending < 9) live(1, false);
  BUDGET = cut;
  try {
    live(1, false);
  } catch (PowerCut &) {
  }
  BUDGET = -1;
  WALL0 = time(0) + 30;
  boot();
  for (int i = 0; i < 75; i++) {
    live(3000, false);
    WALL0 = time(0) + 30;
    boot();
  }
  size_t n = all(time(0) / 60 - 43200).size();
  char t[120];
  snprintf(t, 120, "cut after %d bytes: after 156 days there are %zu readings of the last 30 days", cut, n);
  ok(t, n >= 43200);
  return done();
}
