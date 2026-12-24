// Safe C must refuse this: it would keep the borrowed pointer after the call.
#include <safec.h>
static int first;
static int *__single saved = &first;
void sc_keep(int *__single p) { saved = p; }
