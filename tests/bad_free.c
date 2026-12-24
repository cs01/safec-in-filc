// Safe C must refuse this: a borrowed pointer isn't the callee's to free.
#include <safec.h>
#include <stdlib.h>
void sc_free(int *__single p) { free(p); }
