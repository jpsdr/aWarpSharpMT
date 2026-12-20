// aWarpSharp - AVX2 kernels, see aWarpSharp_AVX2.h.
// Same operations as the C and SSE2 code of aWarpSharp.cpp (same tree of averages, saturated additions...),
// so the results are identical.

#include "./aWarpSharp_AVX2.h"

#if (defined(_MSC_VER) && (_MSC_VER>=1800)) || defined(__AVX2__)
#define AWS_HAS_AVX2 1
#include <immintrin.h>
#include <string.h>
#endif

#ifndef AWS_HAS_AVX2

bool AWS_AVX2_Compiled(void) { return(false); }

// Never called (AWS_AVX2_Compiled() is false), they only have to exist for the link.
#define AWS_STUB_V7(T) int32_t AWS_MarcV7_AVX2(T *,const T *const *,const T *const *,const int32_t,const int32_t) { return(0); }
#define AWS_STUB_V2(T) int32_t AWS_MarcV2_AVX2(T *,const T *,const T *,const T *,const T *,const int32_t) { return(0); }
#define AWS_STUB_H(T) \
	int32_t AWS_MarcH6_AVX2(T *,const T *,int32_t x,const int32_t) { return(x); } \
	int32_t AWS_MarcH2_AVX2(T *,const T *,int32_t x,const int32_t) { return(x); }

AWS_STUB_V7(uint8_t) AWS_STUB_V7(uint16_t) AWS_STUB_V7(float)
AWS_STUB_V2(uint8_t) AWS_STUB_V2(uint16_t) AWS_STUB_V2(float)
AWS_STUB_H(uint8_t) AWS_STUB_H(uint16_t) AWS_STUB_H(float)

int32_t AWS_SobelOrig_AVX2(uint8_t *,const uint8_t *,const uint8_t *,const uint8_t *,int32_t x,const int32_t,
	const int32_t,const int32_t,const int32_t) { return(x); }
int32_t AWS_SobelOrig_AVX2(uint16_t *,const uint16_t *,const uint16_t *,const uint16_t *,int32_t x,const int32_t,
	const int32_t,const int32_t,const int32_t) { return(x); }
int32_t AWS_SobelOrig_AVX2(float *,const float *,const float *,const float *,int32_t x,const int32_t,
	const float,const float,const float) { return(x); }

#else

#ifdef _MSC_VER
#define AWS_INLINE __forceinline
#else
#define AWS_INLINE inline __attribute__((always_inline))
#endif

bool AWS_AVX2_Compiled(void) { return(true); }

// The vectors are passed by reference (Visual Studio refuses them by value on x86).
template<typename T> struct AWSVec;

template<> struct AWSVec<uint8_t>
{
	typedef __m256i V;
	enum { N=32 };
	static AWS_INLINE V ld(const uint8_t *p) { return(_mm256_loadu_si256((const __m256i *)p)); }
	static AWS_INLINE void st(uint8_t *p,const V &v) { _mm256_storeu_si256((__m256i *)p,v); }
	static AWS_INLINE V set(const int32_t v) { return(_mm256_set1_epi8((char)v)); }
	static AWS_INLINE V avg(const V &a,const V &b) { return(_mm256_avg_epu8(a,b)); }
	static AWS_INLINE V absd(const V &a,const V &b) { return(_mm256_or_si256(_mm256_subs_epu8(a,b),_mm256_subs_epu8(b,a))); }
	static AWS_INLINE V wrapadd(const V &a,const V &b,const V &wrap) { return(_mm256_and_si256(_mm256_add_epi8(a,b),wrap)); }
	static AWS_INLINE V vmin(const V &a,const V &b) { return(_mm256_min_epu8(a,b)); }
	static AWS_INLINE V addmin(const V &a,const V &b,const V &) { return(_mm256_adds_epu8(a,b)); }
};

template<> struct AWSVec<uint16_t>
{
	typedef __m256i V;
	enum { N=16 };
	static AWS_INLINE V ld(const uint16_t *p) { return(_mm256_loadu_si256((const __m256i *)p)); }
	static AWS_INLINE void st(uint16_t *p,const V &v) { _mm256_storeu_si256((__m256i *)p,v); }
	static AWS_INLINE V set(const int32_t v) { return(_mm256_set1_epi16((short)v)); }
	static AWS_INLINE V avg(const V &a,const V &b) { return(_mm256_avg_epu16(a,b)); }
	static AWS_INLINE V absd(const V &a,const V &b) { return(_mm256_or_si256(_mm256_subs_epu16(a,b),_mm256_subs_epu16(b,a))); }
	static AWS_INLINE V wrapadd(const V &a,const V &b,const V &wrap) { return(_mm256_and_si256(_mm256_add_epi16(a,b),wrap)); }
	static AWS_INLINE V vmin(const V &a,const V &b) { return(_mm256_min_epu16(a,b)); }
	static AWS_INLINE V addmin(const V &a,const V &b,const V &pmax) { return(_mm256_min_epu16(_mm256_adds_epu16(a,b),pmax)); }
};

template<> struct AWSVec<float>
{
	typedef __m256 V;
	enum { N=8 };
	static AWS_INLINE V ld(const float *p) { return(_mm256_loadu_ps(p)); }
	static AWS_INLINE void st(float *p,const V &v) { _mm256_storeu_ps(p,v); }
	static AWS_INLINE V set(const float v) { return(_mm256_set1_ps(v)); }
	static AWS_INLINE V avg(const V &a,const V &b) { return(_mm256_mul_ps(_mm256_add_ps(a,b),_mm256_set1_ps(0.5f))); }
	static AWS_INLINE V absd(const V &a,const V &b) { return(_mm256_andnot_ps(_mm256_set1_ps(-0.0f),_mm256_sub_ps(a,b))); }
	static AWS_INLINE V wrapadd(const V &a,const V &b,const V &wrap)
	{
		const V s=_mm256_add_ps(a,b);

		return(_mm256_sub_ps(s,_mm256_and_ps(_mm256_cmp_ps(s,wrap,_CMP_GE_OQ),wrap)));
	}
	static AWS_INLINE V vmin(const V &a,const V &b) { return(_mm256_min_ps(a,b)); }
	static AWS_INLINE V addmin(const V &a,const V &b,const V &pmax) { return(_mm256_min_ps(_mm256_add_ps(a,b),pmax)); }
};


template<typename T>
static int32_t MarcV7_T(T *d,const T *const *up,const T *const *dn,const int32_t mode,const int32_t w)
{
	typedef AWSVec<T> M;
	const int32_t wv=w-(w % M::N);

	for(int32_t x=0; x<wv; x+=M::N)
	{
		typename M::V q[7];

		q[0]=M::ld(dn[0]+x);
		for(int32_t k=1; k<=6; k++)
			q[k]=(mode==0) ? M::ld(dn[k]+x):((mode==2) ? M::ld(up[k]+x):M::avg(M::ld(up[k]+x),M::ld(dn[k]+x)));

		const typename M::V outer=M::avg(M::avg(q[6],q[5]),M::avg(q[4],q[3]));
		const typename M::V inner=M::avg(M::avg(q[2],q[1]),q[0]);

		M::st(d+x,M::avg(M::avg(outer,inner),inner));
	}
	_mm256_zeroupper();
	return(wv);
}

template<typename T>
static int32_t MarcV2_T(T *d,const T *a,const T *b,const T *c,const T *e,const int32_t w)
{
	typedef AWSVec<T> M;
	const int32_t wv=w-(w % M::N);

	for(int32_t x=0; x<wv; x+=M::N)
	{
		const typename M::V vc=M::ld(c+x);

		M::st(d+x,M::avg(M::avg(vc,M::avg(M::ld(b+x),vc)),M::avg(M::ld(a+x),M::ld(e+x))));
	}
	_mm256_zeroupper();
	return(wv);
}

template<typename T>
static int32_t MarcH6_T(T *d,const T *s,int32_t x,const int32_t w)
{
	typedef AWSVec<T> M;

	for( ; x+M::N+6<=w; x+=M::N)
	{
		const typename M::V a12=M::avg(M::avg(M::ld(s+x-1),M::ld(s+x+1)),M::avg(M::ld(s+x-2),M::ld(s+x+2)));
		const typename M::V a34=M::avg(M::avg(M::ld(s+x-3),M::ld(s+x+3)),M::avg(M::ld(s+x-4),M::ld(s+x+4)));
		const typename M::V a56=M::avg(M::avg(M::ld(s+x-5),M::ld(s+x+5)),M::avg(M::ld(s+x-6),M::ld(s+x+6)));
		const typename M::V a012=M::avg(M::ld(s+x),a12);
		const typename M::V a3456=M::avg(a34,a56);

		M::st(d+x,M::avg(a012,M::avg(a012,a3456)));
	}
	_mm256_zeroupper();
	return(x);
}

template<typename T>
static int32_t MarcH2_T(T *d,const T *s,int32_t x,const int32_t w)
{
	typedef AWSVec<T> M;

	for( ; x+M::N+2<=w; x+=M::N)
	{
		const typename M::V l1r1=M::avg(M::ld(s+x-1),M::ld(s+x+1));
		const typename M::V l2r2=M::avg(M::ld(s+x-2),M::ld(s+x+2));

		M::st(d+x,M::avg(M::avg(M::ld(s+x),l1r1),l2r2));
	}
	_mm256_zeroupper();
	return(x);
}

template<typename T,typename N>
static int32_t SobelOrig_T(T *o,const T *u,const T *m,const T *d,int32_t x,const int32_t w,const N thresh,const N pmax,const N wrap)
{
	typedef AWSVec<T> S;
	const typename S::V vt=S::set(thresh),vp=S::set(pmax),vw=S::set(wrap);

	for( ; x+S::N+1<=w; x+=S::N)
	{
		const typename S::V ul=S::ld(u+x-1),uc=S::ld(u+x),ur=S::ld(u+x+1);
		const typename S::V ml=S::ld(m+x-1),mr=S::ld(m+x+1);
		const typename S::V dl=S::ld(d+x-1),dc=S::ld(d+x),dr=S::ld(d+x+1);
		const typename S::V top=S::avg(ul,ur),bottom=S::avg(dl,dr);
		const typename S::V v=S::absd(S::avg(uc,top),S::avg(dc,bottom));
		const typename S::V h=S::absd(S::avg(ml,S::avg(ul,dl)),S::avg(mr,S::avg(top,bottom)));
		const typename S::V sum=S::wrapadd(h,v,vw);
		typename S::V e=S::addmin(S::addmin(sum,sum,vp),sum,vp);

		e=S::addmin(e,S::absd(h,v),vp);
		e=S::addmin(S::addmin(e,e,vp),e,vp);
		S::st(o+x,S::vmin(e,vt));
	}
	_mm256_zeroupper();
	return(x);
}


int32_t AWS_MarcV7_AVX2(uint8_t *d,const uint8_t *const *up,const uint8_t *const *dn,const int32_t mode,const int32_t w)
{ return(MarcV7_T<uint8_t>(d,up,dn,mode,w)); }
int32_t AWS_MarcV7_AVX2(uint16_t *d,const uint16_t *const *up,const uint16_t *const *dn,const int32_t mode,const int32_t w)
{ return(MarcV7_T<uint16_t>(d,up,dn,mode,w)); }
int32_t AWS_MarcV7_AVX2(float *d,const float *const *up,const float *const *dn,const int32_t mode,const int32_t w)
{ return(MarcV7_T<float>(d,up,dn,mode,w)); }

int32_t AWS_MarcV2_AVX2(uint8_t *d,const uint8_t *a,const uint8_t *b,const uint8_t *c,const uint8_t *e,const int32_t w)
{ return(MarcV2_T<uint8_t>(d,a,b,c,e,w)); }
int32_t AWS_MarcV2_AVX2(uint16_t *d,const uint16_t *a,const uint16_t *b,const uint16_t *c,const uint16_t *e,const int32_t w)
{ return(MarcV2_T<uint16_t>(d,a,b,c,e,w)); }
int32_t AWS_MarcV2_AVX2(float *d,const float *a,const float *b,const float *c,const float *e,const int32_t w)
{ return(MarcV2_T<float>(d,a,b,c,e,w)); }

int32_t AWS_MarcH6_AVX2(uint8_t *d,const uint8_t *s,int32_t x,const int32_t w) { return(MarcH6_T<uint8_t>(d,s,x,w)); }
int32_t AWS_MarcH6_AVX2(uint16_t *d,const uint16_t *s,int32_t x,const int32_t w) { return(MarcH6_T<uint16_t>(d,s,x,w)); }
int32_t AWS_MarcH6_AVX2(float *d,const float *s,int32_t x,const int32_t w) { return(MarcH6_T<float>(d,s,x,w)); }
int32_t AWS_MarcH2_AVX2(uint8_t *d,const uint8_t *s,int32_t x,const int32_t w) { return(MarcH2_T<uint8_t>(d,s,x,w)); }
int32_t AWS_MarcH2_AVX2(uint16_t *d,const uint16_t *s,int32_t x,const int32_t w) { return(MarcH2_T<uint16_t>(d,s,x,w)); }
int32_t AWS_MarcH2_AVX2(float *d,const float *s,int32_t x,const int32_t w) { return(MarcH2_T<float>(d,s,x,w)); }

int32_t AWS_SobelOrig_AVX2(uint8_t *o,const uint8_t *u,const uint8_t *m,const uint8_t *d,int32_t x,const int32_t w,
	const int32_t thresh,const int32_t pmax,const int32_t wrap)
{ return(SobelOrig_T<uint8_t,int32_t>(o,u,m,d,x,w,thresh,pmax,wrap)); }
int32_t AWS_SobelOrig_AVX2(uint16_t *o,const uint16_t *u,const uint16_t *m,const uint16_t *d,int32_t x,const int32_t w,
	const int32_t thresh,const int32_t pmax,const int32_t wrap)
{ return(SobelOrig_T<uint16_t,int32_t>(o,u,m,d,x,w,thresh,pmax,wrap)); }
int32_t AWS_SobelOrig_AVX2(float *o,const float *u,const float *m,const float *d,int32_t x,const int32_t w,
	const float thresh,const float pmax,const float wrap)
{ return(SobelOrig_T<float,float>(o,u,m,d,x,w,thresh,pmax,wrap)); }

#endif
