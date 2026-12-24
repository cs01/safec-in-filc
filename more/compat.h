// Lets the same source build with Safe C, Fil-C and ordinary C.
#ifdef __SAFE_C__
#include <safec.h>
#else
#define __counted_by(n)
#define __counted_by_or_null(n)
#define _Nullable
#endif
#include <stddef.h>
#include <stdint.h>
#include <string.h>
