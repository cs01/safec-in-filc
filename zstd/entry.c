// The only function Fil-C calls. Everything it is given is a byte buffer, and every pointer the decoder makes lives in
// 'work', which nobody else reads.
#define ZSTD_STATIC_LINKING_ONLY
#include "zstd.h"
#ifdef __SAFE_C__
#include "safec.h"
#else
#define __counted_by(n)
#endif
size_t zs_work_size(void) { return ZSTD_estimateDCtxSize(); }
size_t zs_decompress(unsigned char *__counted_by(work_size) work, size_t work_size,
                     unsigned char *__counted_by(dst_size) dst, size_t dst_size,
                     const unsigned char *__counted_by(src_size) src, size_t src_size) {
  ZSTD_DCtx *d = ZSTD_initStaticDCtx(work, work_size);
  if (!d) return (size_t)-1;
  return ZSTD_decompressDCtx(d, dst, dst_size, src, src_size);
}
