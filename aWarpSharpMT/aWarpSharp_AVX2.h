// aWarpSharp - AVX2 kernels (specific file, the code of this file needs a compiler with AVX2 intrinsics).
// The functions work on the beginning of the rows, as many samples as they can with whole vectors, return how
// many samples (or the new x) they have done, and the caller finishes with its SSE2 or C code.
// If the compiler doesn't support AVX2 intrinsics (Visual Studio before 2013), AWS_AVX2_Compiled() returns false
// and the other functions are never called.

#ifndef __AWARPSHARP_AVX2_H__
#define __AWARPSHARP_AVX2_H__

#include <stdint.h>

bool AWS_AVX2_Compiled(void);

// Fast MarcFD blurs. Vertical, one row: up[0..6] and dn[0..6] are the rows around the centre, mode as in the
// vertical step of type 4 (0: rows below, 1: average of above and below, 2: rows above).
int32_t AWS_MarcV7_AVX2(uint8_t *d,const uint8_t *const *up,const uint8_t *const *dn,const int32_t mode,const int32_t w);
int32_t AWS_MarcV7_AVX2(uint16_t *d,const uint16_t *const *up,const uint16_t *const *dn,const int32_t mode,const int32_t w);
int32_t AWS_MarcV7_AVX2(float *d,const float *const *up,const float *const *dn,const int32_t mode,const int32_t w);

// Vertical step of type 3, rows y-2 (a), y-1 (b), y (c) and y+2 (e).
int32_t AWS_MarcV2_AVX2(uint8_t *d,const uint8_t *a,const uint8_t *b,const uint8_t *c,const uint8_t *e,const int32_t w);
int32_t AWS_MarcV2_AVX2(uint16_t *d,const uint16_t *a,const uint16_t *b,const uint16_t *c,const uint16_t *e,const int32_t w);
int32_t AWS_MarcV2_AVX2(float *d,const float *a,const float *b,const float *c,const float *e,const int32_t w);

// Horizontal steps from x (the borders before it are already done), returns the new x.
int32_t AWS_MarcH6_AVX2(uint8_t *d,const uint8_t *s,int32_t x,const int32_t w);
int32_t AWS_MarcH6_AVX2(uint16_t *d,const uint16_t *s,int32_t x,const int32_t w);
int32_t AWS_MarcH6_AVX2(float *d,const float *s,int32_t x,const int32_t w);
int32_t AWS_MarcH2_AVX2(uint8_t *d,const uint8_t *s,int32_t x,const int32_t w);
int32_t AWS_MarcH2_AVX2(uint16_t *d,const uint16_t *s,int32_t x,const int32_t w);
int32_t AWS_MarcH2_AVX2(float *d,const float *s,int32_t x,const int32_t w);

// Edge mask of the original (mask=1), from x (the first column is already done), returns the new x.
int32_t AWS_SobelOrig_AVX2(uint8_t *o,const uint8_t *u,const uint8_t *m,const uint8_t *d,int32_t x,const int32_t w,
	const int32_t thresh,const int32_t pmax,const int32_t wrap);
int32_t AWS_SobelOrig_AVX2(uint16_t *o,const uint16_t *u,const uint16_t *m,const uint16_t *d,int32_t x,const int32_t w,
	const int32_t thresh,const int32_t pmax,const int32_t wrap);
int32_t AWS_SobelOrig_AVX2(float *o,const float *u,const float *m,const float *d,int32_t x,const int32_t w,
	const float thresh,const float pmax,const float wrap);

#endif
