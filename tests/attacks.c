// Each argument is one wrong call. All but the last three must be stopped.
#include "../loops.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static uint8_t *shared;
static atomic_int go;

// Frees the buffer while watch() reads it, then makes objects of the same size so that reused memory shows up.
static void *freer(void *arg) {
  (void)arg;
  while (!atomic_load(&go)) {}
  struct timespec t = {0, 20000000};
  nanosleep(&t, 0);
  free(shared);
  shared = 0;
  long made = 0;
  for (time_t end = time(0) + 3; time(0) < end; made++) {
    uint8_t *q = malloc(4096);
    memset(q, 'y', 4096);
    free(q);
  }
  printf("%ld objects made during the call, ", made);
  return 0;
}
__attribute__((noinline)) static uint8_t *fresh(void) {
  shared = malloc(4096);
  memset(shared, 'x', 4096);
  return shared;
}
__attribute__((noinline)) static uintptr_t only_a_number(void) { return (uintptr_t)fresh(); }

static int during_call(const char *how) {
  uint64_t rounds = 5000000, changed;
  pthread_t t;
  if (!strcmp(how, "control")) {  // Fil-C sees a number, so the memory can be reused: proves the test can notice
    uintptr_t a = only_a_number();
    pthread_create(&t, 0, freer, 0);
    atomic_store(&go, 1);
    changed = zunsafe_call("watch", a, (size_t)4096, rounds);
  } else {
    uint8_t *p = fresh();
    pthread_create(&t, 0, freer, 0);
    zcheck_readonly(p, 4096);
    atomic_store(&go, 1);
    changed = !strcmp(how, "race") ? zunsafe_call("watch", p, (size_t)4096, rounds)
                                   : zunsafe_fast_call("watch", p, (size_t)4096, rounds);
  }
  pthread_join(t, 0);
  printf("%lu bytes changed\n", (unsigned long)changed);
  return changed != 0;
}

int main(int argc, char **argv) {
  const char *how = argc > 1 ? argv[1] : "";
  uint32_t *p = calloc(16, 4);
  if (!strcmp(how, "count_too_big")) sum(p, 17);
  else if (!strcmp(how, "middle")) sum(p + 8, 9);
  else if (!strcmp(how, "huge_count")) sum(p, SIZE_MAX / 2);
  else if (!strcmp(how, "freed")) { free(p); sum(p, 16); }
  else if (!strcmp(how, "made_up_address")) sum((uint32_t *)(uintptr_t)0x1000, 1);
  else if (!strcmp(how, "bad_index_inside")) { p[0] = 1000000; hop(p, 16); }
  else return during_call(how);
  return 0;
}
