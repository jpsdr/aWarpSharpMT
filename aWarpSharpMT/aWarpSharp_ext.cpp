// aWarpSharp extension for aWarpSharpMT, see aWarpSharp_ext.h
//
// Everything here is plain C++ (no assembler), working on rows, so it can be split between threads.
// The default parameters on 8-16 bits don't use it, they keep the assembler code.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include "./aWarpSharp_ext.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace awx
{
namespace
{

// Integer samples carry thresholds and pixel_max as int, float samples as float.
template<typename T>
using Num=typename std::conditional<std::is_same<T,float>::value,float,int>::type;

template<typename T>
struct IsFloat : public std::is_same<T,float> {};

// ***************************************************************************************
// Planes
// ***************************************************************************************

template<typename T>
struct Plane
{
	T *p;
	ptrdiff_t stride;    // samples
	int w,h;

	Plane() : p(0),stride(0),w(0),h(0) {}
	T *row(int y) const { return p+static_cast<ptrdiff_t>(y)*stride; }
};

template<typename T>
struct CPlane
{
	const T *p;
	ptrdiff_t stride;    // samples
	int w,h;

	CPlane() : p(0),stride(0),w(0),h(0) {}
	CPlane(const Plane<T> &o) : p(o.p),stride(o.stride),w(o.w),h(o.h) {}
	const T *row(int y) const { return p+static_cast<ptrdiff_t>(y)*stride; }
};

// Scratch plane owned by one call.
template<typename T>
struct Buf
{
	std::vector<T> mem;
	Plane<T> plane;

	Buf(int w,int h)
	{
		const ptrdiff_t stride=(static_cast<ptrdiff_t>(w)+15) & ~static_cast<ptrdiff_t>(15);

		mem.assign(static_cast<size_t>(stride)*static_cast<size_t>((h>0) ? h:1)+64,T(0));
		plane.p=&mem[0];
		plane.stride=stride;
		plane.w=w;
		plane.h=h;
	}
};

template<typename T>
void copyPlane(const CPlane<T> &s,const Plane<T> &d)
{
	for (int y=0; y<d.h; y++) memcpy(d.row(y),s.row(y),static_cast<size_t>(d.w)*sizeof(T));
}

template<typename T>
void fillPlane(const Plane<T> &d,T v)
{
	for (int y=0; y<d.h; y++) std::fill(d.row(y),d.row(y)+d.w,v);
}

// Run on the rows [0,rows), through the Parallel object if there is one.
void runRows(Parallel *par,int rows,const std::function<void(int,int)> &f)
{
	if ((par!=0) && (rows>1)) par->Run(rows,f);
	else f(0,rows);
}

// ***************************************************************************************
// Sample scale
// ***************************************************************************************

// Integer samples: value on the 8-bit scale shifted to the bit depth; float: divided by 255.
inline int scale8(int v,int bits,std::false_type) { return v << (bits-8); }
inline float scale8(int v,int,std::true_type) { return static_cast<float>(v)/255.0f; }

template<typename T>
Num<T> scale8(int v,int bits) { return scale8(v,bits,typename IsFloat<T>::type()); }

inline int pixelMax(int bits,std::false_type) { return (1 << bits)-1; }
inline float pixelMax(int,std::true_type) { return 1.0f; }

template<typename T>
Num<T> pixelMax(int bits) { return pixelMax(bits,typename IsFloat<T>::type()); }

// MarcFD's gradient sum wraps around like PADDB: integer at 2^bits-1 (a mask), float at 256/255.
inline int origWrap(int bits,std::false_type) { return (1 << bits)-1; }
inline float origWrap(int,std::true_type) { return 256.0f/255.0f; }

template<typename T>
Num<T> origWrap(int bits) { return origWrap(bits,typename IsFloat<T>::type()); }

inline int neutralChroma(int bits,std::false_type) { return 128 << (bits-8); }
inline float neutralChroma(int,std::true_type) { return 0.0f; }

template<typename T>
T neutralChroma(int bits) { return static_cast<T>(neutralChroma(bits,typename IsFloat<T>::type())); }

// ***************************************************************************************
// Scalar reference formulas
// ***************************************************************************************

// Rounded average (pavgb/pavgw); float: exact mean.
inline int avg(int a,int b) { return (a+b+1) >> 1; }
inline float avg(float a,float b) { return (a+b)*0.5f; }

inline int absd(int a,int b) { return std::abs(a-b); }
inline float absd(float a,float b) { return std::fabs(a-b); }

template<typename T>
inline Num<T> load(const T *p,int i) { return static_cast<Num<T> >(p[i]); }

// Edge strength of one sample from its 3x3 neighbourhood (u = row above, m = row, d = row below; l, c, r = columns).
// The saturating steps of aWarpSharp2 (paddusb) give min(value,thresh) for any thresh<=pixel_max.
template<typename N>
inline N sobelPx(N ul,N uc,N ur,N ml,N mr,N dl,N dc,N dr,N thresh,N pmax)
{
	const N v=absd(avg(uc,avg(ul,ur)),avg(dc,avg(dl,dr)));
	const N h=absd(avg(ml,avg(dl,ul)),avg(mr,avg(dr,ur)));
	N a=std::min(v+h,pmax);

	a=std::min(a+std::max(h,v),pmax);
	a=std::min(std::min(a+a,pmax)+a,pmax);
	a=std::min(a+a,pmax);
	return std::min(a,thresh);
}

template<typename T>
void sobelRowScalar(const T *u,const T *m,const T *d,T *dst,int x0,int x1,Num<T> thresh,Num<T> pmax)
{
	for (int x=x0; x<x1; x++)
		dst[x]=static_cast<T>(sobelPx(load(u,x-1),load(u,x),load(u,x+1),load(m,x-1),load(m,x+1),load(d,x-1),
			load(d,x),load(d,x+1),thresh,pmax));
}

// MarcFD's edge mask of one sample: the gradient sum wraps around (integer: & wrap, float: minus wrap once it
// reaches wrap), then x3, + |h-v|, x3, each clamped at pixel_max. The right side of h averages all four corners.
inline int wrapSum(int s,int wrap) { return s & wrap; }
inline float wrapSum(float s,float wrap) { return (s>=wrap) ? (s-wrap):s; }

template<typename N>
inline N sobelOrigPx(N ul,N uc,N ur,N ml,N mr,N dl,N dc,N dr,N thresh,N pmax,N wrap)
{
	const N top=avg(ul,ur),bottom=avg(dl,dr);
	const N v=absd(avg(uc,top),avg(dc,bottom));
	const N h=absd(avg(ml,avg(ul,dl)),avg(mr,avg(top,bottom)));
	const N sum=wrapSum(h+v,wrap);
	N e=std::min(pmax,std::min(pmax,sum+sum)+sum);

	e=std::min(pmax,e+absd(h,v));
	e=std::min(pmax,std::min(pmax,e+e)+e);
	return std::min(e,thresh);
}

template<typename T>
void sobelOrigRowScalar(const T *u,const T *m,const T *d,T *dst,int x0,int x1,Num<T> thresh,Num<T> pmax,Num<T> wrap)
{
	for (int x=x0; x<x1; x++)
		dst[x]=static_cast<T>(sobelOrigPx(load(u,x-1),load(u,x),load(u,x+1),load(m,x-1),load(m,x+1),load(d,x-1),
			load(d,x),load(d,x+1),thresh,pmax,wrap));
}

// Radius 6 blur of a centre sample c and its six pairs of neighbours at distance 1..6 (p[k], q[k]).
template<typename N>
inline N blur6(N c,const N *p,const N *q)
{
	const N a12=avg(avg(p[0],q[0]),avg(p[1],q[1]));
	const N a34=avg(avg(p[2],q[2]),avg(p[3],q[3]));
	const N a56=avg(avg(p[4],q[4]),avg(p[5],q[5]));
	const N a012=avg(c,a12);
	const N a3456=avg(a34,a56);

	return avg(a012,avg(a012,a3456));
}

// Radius 2 blur: c, pairs at distance 1 (p1, q1) and 2 (p2, q2).
template<typename N>
inline N blur2(N c,N p1,N q1,N p2,N q2)
{
	N a=avg(avg(p2,q2),c);

	a=avg(a,c);
	return avg(a,avg(p1,q1));
}

template<typename T>
void blurH6RowScalar(const T *s,T *d,int x0,int x1)
{
	for (int x=x0; x<x1; x++)
	{
		Num<T> p[6],q[6];

		for (int k=0; k<6; k++)
		{
			p[k]=load(s,x-k-1);
			q[k]=load(s,x+k+1);
		}
		d[x]=static_cast<T>(blur6(load(s,x),p,q));
	}
}

// A whole row of the radius 6 blur (w>=12): the first six columns take all six neighbours from the right, the last
// six from the left (the edge formula of aWarpSharp2 for more than 8 bits).
template<typename T>
inline T blurH6Side(const T *s,int x,int dir)
{
	Num<T> p[6];

	for (int k=0; k<6; k++) p[k]=load(s,x+dir*(k+1));
	return static_cast<T>(blur6(load(s,x),p,p));
}

template<typename T>
void blurH6RowFull(const T *s,T *d,int w)
{
	for (int x=0; x<6; x++) d[x]=blurH6Side(s,x,1);
	blurH6RowScalar(s,d,6,w-6);
	for (int x=w-6; x<w; x++) d[x]=blurH6Side(s,x,-1);
}

// The same with the neighbours clamped to the row on both sides, for every column (what aWarpSharpMT does
// for 8 bits since the fix of the right border, and MarcFD's blur).
template<typename T>
void blurH6RowClamped(const T *s,T *d,int w)
{
	const int wm1=w-1;

	for (int x=0; x<w; x++)
	{
		Num<T> p[6],q[6];

		for (int k=0; k<6; k++)
		{
			p[k]=load(s,std::max(0,x-k-1));
			q[k]=load(s,std::min(wm1,x+k+1));
		}
		d[x]=static_cast<T>(blur6(load(s,x),p,q));
	}
}

template<typename T>
void blurH2RowScalar(const T *s,T *d,int x0,int x1)
{
	for (int x=x0; x<x1; x++)
		d[x]=static_cast<T>(blur2(load(s,x),load(s,x-1),load(s,x+1),load(s,x-2),load(s,x+2)));
}

template<typename T>
void blurV6RowScalar(const T *const *rows,T *d,int x0,int x1)
{
	for (int x=x0; x<x1; x++)
	{
		Num<T> p[6],q[6];

		for (int k=0; k<6; k++)
		{
			p[k]=load(rows[5-k],x);
			q[k]=load(rows[7+k],x);
		}
		d[x]=static_cast<T>(blur6(load(rows[6],x),p,q));
	}
}

template<typename T>
void blurV2RowScalar(const T *const *rows,T *d,int x0,int x1)
{
	for (int x=x0; x<x1; x++)
		d[x]=static_cast<T>(blur2(load(rows[2],x),load(rows[1],x),load(rows[3],x),load(rows[0],x),load(rows[4],x)));
}

// One output row of the warp. src is row 0 of the source plane (aWarp4: four times the size), eu/ec/ed the mask rows
// above, at and below y (clamped at the plane edges).
template<typename T>
struct WarpRow
{
	const T *src;
	ptrdiff_t src_stride;      // samples
	const T *eu,*ec,*ed;
	T *dst;
	int y,w,h;                 // output plane
	int depthH,depthV;         // integer: depth << (21-bits)
	float depthHf,depthVf;     // float: displacement in pixels per unit of mask difference
	Num<T> pixel_max;

	WarpRow() : src(0),src_stride(0),eu(0),ec(0),ed(0),dst(0),y(0),w(0),h(0),depthH(0),depthV(0),depthHf(0.0f),
		depthVf(0.0f),pixel_max(0) {}
};

// Warp of one integer sample: displacement from the mask gradient in 1/128 pixel (SEt's fixed point), bilinear
// interpolation with 7-bit weights. SMAGL=2 reads a source four times the size (aWarp4).
template<int SMAGL,typename T>
inline T warpPx(const WarpRow<T> &r,int x)
{
	const int w=r.w;
	const int left=r.ec[(x>0) ? (x-1):0];
	const int right=r.ec[(x<(w-1)) ? (x+1):(w-1)];
	int hd=((left-right)*r.depthH) >> 14;
	int vd=((static_cast<int>(r.eu[x])-static_cast<int>(r.ed[x]))*r.depthV) >> 14;

	vd=std::max(std::min(vd,(r.h-1-r.y)*128-1),-r.y*128);

	int rh=(hd << SMAGL) & 127;
	const int rv=(vd << SMAGL) & 127;

	hd >>= (7-SMAGL);
	vd >>= (7-SMAGL);
	hd+=x << SMAGL;

	const int xmax=(w-1) << SMAGL;

	if (!((hd>=0) && (hd<xmax))) rh=0;
	hd=std::max(std::min(hd,xmax),0);

	const T *s0=r.src+(static_cast<ptrdiff_t>(r.y << SMAGL)+vd)*r.src_stride+hd;
	// A plane of one row (source at the mask size): no row below, its weight is 0 there.
	const T *s1=((r.h << SMAGL)>1) ? (s0+r.src_stride):s0;
	// Without a fraction the right neighbour (past the row end at the right edge) is not read.
	const int t=(rh!=0) ? ((s0[0]*(128-rh)+s0[1]*rh+64) >> 7):s0[0];
	const int b=(rh!=0) ? ((s1[0]*(128-rh)+s1[1]*rh+64) >> 7):s1[0];
	const int v=(t*(128-rv)+b*rv+64) >> 7;

	return static_cast<T>(std::min(std::max(v,0),static_cast<int>(r.pixel_max)));
}

// Float warp: the same steps with exact fractions instead of 1/128 pixel.
template<int SMAGL>
inline float warpPxF(const WarpRow<float> &r,int x)
{
	const int w=r.w;
	const float smag=static_cast<float>(1 << SMAGL);
	const float left=r.ec[(x>0) ? (x-1):0];
	const float right=r.ec[(x<(w-1)) ? (x+1):(w-1)];
	const float hd=(left-right)*r.depthHf;
	float vd=(r.eu[x]-r.ed[x])*r.depthVf;

	vd=std::max(std::min(vd,static_cast<float>(r.h-1-r.y)-1.0f/128.0f),-static_cast<float>(r.y));

	const float hp=(static_cast<float>(x)+hd)*smag;
	const float vp=vd*smag;
	const float xmax=static_cast<float>((w-1) << SMAGL);
	int ix;
	float fx;

	if ((hp>=0.0f) && (hp<xmax))
	{
		ix=static_cast<int>(std::floor(hp));
		fx=hp-static_cast<float>(ix);
	}
	else
	{
		ix=(hp<0.0f) ? 0:((w-1) << SMAGL);
		fx=0.0f;
	}

	const int iv=static_cast<int>(std::floor(vp));
	const float fy=vp-static_cast<float>(iv);
	const float *s0=r.src+(static_cast<ptrdiff_t>(r.y << SMAGL)+iv)*r.src_stride+ix;
	const float *s1=((r.h << SMAGL)>1) ? (s0+r.src_stride):s0;
	const float t=(fx!=0.0f) ? (s0[0]+(s0[1]-s0[0])*fx):s0[0];
	const float b=(fx!=0.0f) ? (s1[0]+(s1[1]-s1[0])*fx):s1[0];

	return t+(b-t)*fy;
}

template<int SMAGL,typename T>
inline void warpRowT(const WarpRow<T> &r,int x0,int x1,std::false_type)
{
	for (int x=x0; x<x1; x++) r.dst[x]=warpPx<SMAGL>(r,x);
}

template<int SMAGL,typename T>
inline void warpRowT(const WarpRow<T> &r,int x0,int x1,std::true_type)
{
	for (int x=x0; x<x1; x++) r.dst[x]=warpPxF<SMAGL>(r,x);
}

template<int SMAGL,typename T>
inline void warpRow(const WarpRow<T> &r,int x0,int x1)
{
	warpRowT<SMAGL>(r,x0,x1,typename IsFloat<T>::type());
}

// ***************************************************************************************
// MarcFD's original blur and warp
// ***************************************************************************************

inline int div256Round(int v) { return (v+64)/256; }
inline float div256Round(float v) { return v/256.0f; }

// One pass of MarcFD's HQ blur, in place and row by row: each row reads the rows above as already blurred,
// taps 1 4 10 1 on rows y-2, y-1, y, y+2 (the centre row stands in for y+1), then 1 4 6 4 1 across.
// Rows 0, 1, h-2, h-1 stay. It can't be split between threads.
template<typename T>
void blurHQPass(const Plane<T> &m)
{
	typedef Num<T> N;
	const int w=m.w,h=m.h;

	if ((w<1) || (h<5)) return;

	std::vector<N> buf(static_cast<size_t>(w)+4);
	N *row=&buf[0]+2;

	for (int y=2; y<(h-2); y++)
	{
		const T *a=m.row(y-2),*b=m.row(y-1),*c=m.row(y),*e=m.row(y+2);

		for (int x=0; x<w; x++) row[x]=load(a,x)+4*load(b,x)+10*load(c,x)+load(e,x);
		row[-2]=row[-1]=row[0];
		row[w]=row[w+1]=row[w-1];

		T *o=m.row(y);

		for (int x=0; x<w; x++)
		{
			const N v=row[x-2]+4*row[x-1]+6*row[x]+4*row[x+1]+row[x+2];

			o[x]=static_cast<T>(div256Round(v));
		}
	}
}

inline int64_t floorDiv(int64_t x,int64_t d) { return (x>=0) ? (x/d):(-((-x+d-1)/d)); }

template<typename T>
struct Orig
{
	typedef Num<T> N;
	int bits;

	static N blur7(const N *q)
	{
		const N outer=avg(avg(q[6],q[5]),avg(q[4],q[3]));
		const N inner=avg(avg(q[2],q[1]),q[0]);

		return avg(avg(outer,inner),inner);
	}

	// bm=1, bm=2 horizontal step: rows [y0,y1)
	void blurH(const CPlane<T> &s,const Plane<T> &d,int y0,int y1) const
	{
		const int w=s.w;

		for (int y=y0; y<y1; y++)
		{
			if (w>0) blurH6RowClamped(s.row(y),d.row(y),w);
		}
	}

	// Rows 0..5 read six rows below, the last six six rows above (these win in planes of 7..11 rows), the rest both.
	void blurV(const CPlane<T> &s,const Plane<T> &d,int y0,int y1) const
	{
		const int w=s.w,h=s.h;

		for (int y=y0; y<y1; y++)
		{
			const int mode=((h>6) && (y>=(h-6))) ? 2:((y<6) ? 0:1);
			const T *up[7];
			const T *dn[7];

			for (int k=0; k<=6; k++)
			{
				up[k]=s.row(std::max(0,std::min(h-1,y-k)));
				dn[k]=s.row(std::max(0,std::min(h-1,y+k)));
			}

			T *o=d.row(y);

			for (int x=0; x<w; x++)
			{
				N q[7];

				q[0]=load(dn[0],x);
				for (int k=1; k<=6; k++)
					q[k]=(mode==0) ? load(dn[k],x):((mode==2) ? load(up[k],x):avg(load(up[k],x),load(dn[k],x)));
				o[x]=static_cast<T>(blur7(q));
			}
		}
	}

	// bm=0 horizontal step: rows [y0,y1)
	void blurH2(const CPlane<T> &s,const Plane<T> &d,int y0,int y1) const
	{
		const int w=s.w,wm1=w-1;

		for (int y=y0; y<y1; y++)
		{
			const T *r=s.row(y);
			T *o=d.row(y);

			for (int x=0; x<w; x++)
			{
				const N c=load(r,x);
				const N l1=load(r,std::max(0,x-1)),r1=load(r,std::min(wm1,x+1));
				const N l2=load(r,std::max(0,x-2)),r2=load(r,std::min(wm1,x+2));

				o[x]=static_cast<T>(avg(avg(c,avg(l1,r1)),avg(l2,r2)));
			}
		}
	}

	// Rows 2..h-3; the centre row is read twice where the next row belongs (the original's MM3/MM4 load).
	void blurV2(const CPlane<T> &s,const Plane<T> &d,int y0,int y1) const
	{
		const int w=s.w,h=s.h;

		if (h<4) return;

		for (int y=std::max(2,y0); y<std::min(h-2,y1); y++)
		{
			const T *a=s.row(y-2),*b=s.row(y-1),*c=s.row(y),*e=s.row(y+2);
			T *o=d.row(y);

			for (int x=0; x<w; x++)
				o[x]=static_cast<T>(avg(avg(load(c,x),avg(load(b,x),load(c,x))),avg(load(a,x),load(e,x))));
		}
	}

	// bm: 0 HQ (type 2), 1 fast 3-pass (type 3), 2 fast 1-pass (type 4)
	void blur(const Plane<T> &m,const Plane<T> &t,int bm,int passes,Parallel *par) const
	{
		const int h=m.h;

		for (int i=0; i<passes; i++)
		{
			if (bm==0)
			{
				blurHQPass(m);
			}
			else if (bm==2)
			{
				runRows(par,h,[&](int y0,int y1) { blurH(CPlane<T>(m),t,y0,y1); });
				runRows(par,h,[&](int y0,int y1) { blurV(CPlane<T>(t),m,y0,y1); });
			}
			else
			{
				runRows(par,h,[&](int y0,int y1) { blurH2(CPlane<T>(m),t,y0,y1); });
				runRows(par,h,[&](int y0,int y1) { blurV2(CPlane<T>(t),m,y0,y1); });
			}
		}
	}

	// Integer samples: the steps of the original in 1/256 pixel from the gradient of the mask on the 8-bit scale
	// (PMULHW and PADDSW of the original), source rows clamped to the plane.
	void warpRows(const CPlane<T> &s,const CPlane<T> &e,const Plane<T> &d,int depthH,int depthV,int y0,int y1,
		std::false_type) const
	{
		const int w=s.w,h=s.h,wm1=w-1;

		for (int y=y0; y<y1; y++)
		{
			T *o=d.row(y);

			if ((y==0) || (y==(h-1)))
			{
				memcpy(o,s.row(y),static_cast<size_t>(w)*sizeof(T));
				continue;
			}

			const T *above=e.row(y-1);
			const T *below=e.row(y+1);

			for (int x=0; x<w; x++)
			{
				const N gx=load(above,std::max(0,x-1))-load(above,std::min(wm1,x+1));
				const N gy=load(above,x)-load(below,x);
				const int64_t den=static_cast<int64_t>(65536) << (bits-8);
				const int dx=static_cast<int>(std::max<int64_t>(-32768,std::min<int64_t>(32767,
					2*floorDiv(static_cast<int64_t>(gx)*128*depthH,den))));
				int dy=static_cast<int>(std::max<int64_t>(-32768,std::min<int64_t>(32767,
					2*floorDiv(static_cast<int64_t>(gy)*128*depthV,den))));

				dy=std::max(std::max(-y*256,-16384),std::min(dy,std::min((h-1-y)*256-1,16384)));

				const int ix=static_cast<int>(floorDiv(dx,256)),iy=static_cast<int>(floorDiv(dy,256));
				int sx=x+ix;
				const int sy=y+iy;
				int fx=dx-ix*256;
				const int fy=dy-iy*256;

				// The original could read outside a row. Use a defined edge extension.
				if ((sx<0) || (sx>=wm1))
				{
					sx=std::max(0,std::min(sx,wm1));
					fx=0;
				}

				const int sx1=std::min(sx+1,wm1);
				const T *a=s.row(std::min(sy,h-1));
				const T *b=s.row(std::min(sy+1,h-1));
				const int top=(a[sx]*(256-fx)+a[sx1]*fx+128)/256;
				const int bot=(b[sx]*(256-fx)+b[sx1]*fx+128)/256;

				o[x]=static_cast<T>((top*(256-fy)+bot*fy+128)/256);
			}
		}
	}

	// Float samples: the integer steps with exact fractions, 2*gx*255*128*depth/65536 in 1/256 pixel.
	void warpRows(const CPlane<T> &s,const CPlane<T> &e,const Plane<T> &d,int depthH,int depthV,int y0,int y1,
		std::true_type) const
	{
		const int w=s.w,h=s.h,wm1=w-1;

		for (int y=y0; y<y1; y++)
		{
			T *o=d.row(y);

			if ((y==0) || (y==(h-1)))
			{
				memcpy(o,s.row(y),static_cast<size_t>(w)*sizeof(T));
				continue;
			}

			const T *above=e.row(y-1);
			const T *below=e.row(y+1);

			for (int x=0; x<w; x++)
			{
				const float gx=load(above,std::max(0,x-1))-load(above,std::min(wm1,x+1));
				const float gy=load(above,x)-load(below,x);
				const float dx=std::max(-32768.0f,std::min(32767.0f,gx*255.0f*static_cast<float>(depthH)/256.0f));
				float dy=std::max(-32768.0f,std::min(32767.0f,gy*255.0f*static_cast<float>(depthV)/256.0f));

				dy=std::max(std::max(-static_cast<float>(y)*256.0f,-16384.0f),
					std::min(dy,std::min(static_cast<float>(h-1-y)*256.0f-1.0f,16384.0f)));

				const float sxf=static_cast<float>(x)+dx/256.0f,syf=static_cast<float>(y)+dy/256.0f;
				int sx=static_cast<int>(std::floor(sxf));
				const int sy=static_cast<int>(std::floor(syf));
				float fx=sxf-static_cast<float>(sx);
				const float fy=syf-static_cast<float>(sy);

				if ((sx<0) || (sx>=wm1))
				{
					sx=std::max(0,std::min(sx,wm1));
					fx=0.0f;
				}

				const int sx1=std::min(sx+1,wm1);
				const T *a=s.row(std::min(sy,h-1));
				const T *b=s.row(std::min(sy+1,h-1));
				const float top=a[sx]+(a[sx1]-a[sx])*fx;
				const float bot=b[sx]+(b[sx1]-b[sx])*fx;

				o[x]=top+(bot-top)*fy;
			}
		}
	}

	// Rows 0 and h-1 are copied.
	void warp(const CPlane<T> &s,const CPlane<T> &e,const Plane<T> &d,int depthH,int depthV,Parallel *par) const
	{
		runRows(par,d.h,[&](int y0,int y1) { warpRows(s,e,d,depthH,depthV,y0,y1,typename IsFloat<T>::type()); });
	}
};

// ***************************************************************************************
// Operations on planes
// ***************************************************************************************

inline int mpeg2Round(int v,int shift) { return (v+(1 << (shift-1))) >> shift; }
inline float mpeg2Round(float v,int shift) { return v/static_cast<float>(1 << shift); }

template<typename T>
struct Ops
{
	typedef Num<T> N;
	int bits;
	int wmode;    // warp: 0 aWarpSharp2, 1 MarcFD's (Orig::warp)

	Orig<T> orig() const { Orig<T> o; o.bits=bits; return o; }

	// Edge mask. Integer samples keep two quirks of the SSE2/AVX code, which works in 16-byte blocks: in rows 0 and 1
	// the first block takes the sample itself for the left neighbour in the row above and in the row, in the last two
	// rows the last block takes the sample itself for the right neighbour in the row below and in the row.
	// Columns 0 and w-1 repeat columns 1 and w-2, rows -1 and h repeat rows 0 and h-1.
	void sobelRows(const CPlane<T> &s,const Plane<T> &d,int thresh8,int y0,int y1) const
	{
		const int w=s.w,h=s.h;
		const N thr=scale8<T>(thresh8,bits),pmax=pixelMax<T>(bits);
		const bool quirks=!IsFloat<T>::value;
		const int block=16/static_cast<int>(sizeof(T));
		const int last_block=block*((w+block-1)/block-1);

		for (int y=y0; y<y1; y++)
		{
			const T *u=s.row((y>0) ? (y-1):0);
			const T *m=s.row(y);
			const T *dn=s.row((y<(h-1)) ? (y+1):(h-1));
			T *o=d.row(y);

			if (w<3)
			{
				for (int x=0; x<w; x++) o[x]=m[x];
				continue;
			}

			sobelRowScalar(u,m,dn,o,1,w-1,thr,pmax);
			if (quirks && (y>=(h-2)))
			{
				for (int x=std::max(last_block,1); x<(w-1); x++)
					o[x]=static_cast<T>(sobelPx(load(u,x-1),load(u,x),load(u,x+1),load(m,x-1),load(m,x),load(dn,x-1),
						load(dn,x),load(dn,x),thr,pmax));
			}
			else
			{
				if (quirks && (y<2))
				{
					for (int x=1; x<std::min(block,w-1); x++)
						o[x]=static_cast<T>(sobelPx(load(u,x),load(u,x),load(u,x+1),load(m,x),load(m,x+1),load(dn,x-1),
							load(dn,x),load(dn,x+1),thr,pmax));
				}
			}
			o[0]=o[1];
			o[w-1]=o[w-2];
		}
	}

	// MarcFD's edge mask (mode=1, sobelOrigPx): every row and column, neighbours clamped at the borders.
	void sobelOrigRows(const CPlane<T> &s,const Plane<T> &d,int thresh8,int y0,int y1) const
	{
		const N thr=scale8<T>(thresh8,bits),pmax=pixelMax<T>(bits),wrap=origWrap<T>(bits);
		const int w=s.w,h=s.h;

		for (int y=y0; y<y1; y++)
		{
			const T *u=s.row(std::max(0,y-1));
			const T *m=s.row(y);
			const T *dn=s.row(std::min(h-1,y+1));
			T *o=d.row(y);

			for (int x=0; x<w; x++)
			{
				const int l=std::max(0,x-1),r=std::min(w-1,x+1);

				o[x]=static_cast<T>(sobelOrigPx(load(u,l),load(u,x),load(u,r),load(m,l),load(m,r),load(dn,l),
					load(dn,x),load(dn,r),thr,pmax,wrap));
			}
		}
	}

	// mode 0: aWarpSharp2's edge mask, 1: MarcFD's.
	void mask(const CPlane<T> &s,const Plane<T> &d,int thresh8,int mode,Parallel *par) const
	{
		if (mode==1)
			runRows(par,s.h,[&](int y0,int y1) { sobelOrigRows(s,d,thresh8,y0,y1); });
		else
			runRows(par,s.h,[&](int y0,int y1) { sobelRows(s,d,thresh8,y0,y1); });
	}

	// Radius 6 edge columns of the formula of the SSE2/AVX code for more than 8 bits: the first six take all
	// neighbours from the right, the last six from the left.
	static N blurH6Edge(const T *s,int x,int w)
	{
		N p[6],q[6];

		for (int k6=1; k6<=6; k6++)
		{
			int i=(x>=(w-6)) ? (x-k6):((x<6) ? (x+k6):-1);
			int l=i,r=i;

			if (i<0)
			{
				l=x-k6;
				r=x+k6;
			}
			l=std::max(0,std::min(l,w-1));
			r=std::max(0,std::min(r,w-1));
			p[k6-1]=load(s,l);
			q[k6-1]=load(s,r);
		}
		return blur6(load(s,x),p,q);
	}

	static N blurH2Clamped(const T *s,int x,int w)
	{
		const int wm1=w-1;

		return blur2(load(s,x),load(s,std::max(0,std::min(x-1,wm1))),load(s,std::max(0,std::min(x+1,wm1))),
			load(s,std::max(0,std::min(x-2,wm1))),load(s,std::max(0,std::min(x+2,wm1))));
	}

	// Horizontal blur step of one row.
	void blurRowH(const T *s,T *o,int w,int type) const
	{
		if (type==0)
		{
			if (bits==8)
			{
				blurH6RowClamped(s,o,w);
			}
			else
			{
				if (w>=12) blurH6RowFull(s,o,w);
				else
				{
					for (int x=0; x<w; x++) o[x]=static_cast<T>(blurH6Edge(s,x,w));
				}
			}
		}
		else
		{
			if (w>=5)
			{
				for (int x=0; x<2; x++) o[x]=static_cast<T>(blurH2Clamped(s,x,w));
				blurH2RowScalar(s,o,2,w-2);
				for (int x=w-2; x<w; x++) o[x]=static_cast<T>(blurH2Clamped(s,x,w));
			}
			else
			{
				for (int x=0; x<w; x++) o[x]=static_cast<T>(blurH2Clamped(s,x,w));
			}
		}
	}

	// Vertical blur step of row y; at(yy) gives row yy (0<=yy<h) of the horizontal step.
	template<typename At>
	void blurRowV(const At &at,T *o,int y,int h,int w,int type) const
	{
		const T *rows[13];
		auto r=[&](int yy) -> const T * { return at(std::max(0,std::min(yy,h-1))); };

		if (type==0)
		{
			// Rows 0..5 take their six neighbours from below, the last six rows (from row 6 on) from above.
			for (int k6=1; k6<=6; k6++)
			{
				int above,below;

				if (y<6) above=below=y+k6;
				else
				{
					if (y>=(h-6)) above=below=y-k6;
					else
					{
						above=y-k6;
						below=y+k6;
					}
				}
				rows[6-k6]=r(above);
				rows[6+k6]=r(below);
			}
			rows[6]=at(y);
			blurV6RowScalar(rows,o,0,w);
		}
		else
		{
			rows[0]=r((y>1) ? (y-2):((y>0) ? (y-1):y));
			rows[1]=r((y>0) ? (y-1):y);
			rows[2]=at(y);
			rows[3]=r((y<(h-1)) ? (y+1):y);
			rows[4]=r((y<(h-2)) ? (y+2):((y<(h-1)) ? (y+1):y));
			blurV2RowScalar(rows,o,0,w);
		}
	}

	// One pass in two sweeps over the plane: horizontal step mask -> t, vertical step back into mask.
	void blurSweeps(const Plane<T> &m,const Plane<T> &t,int type,bool hz,bool vt,Parallel *par) const
	{
		const int w=m.w,h=m.h;
		const size_t bytes=static_cast<size_t>(w)*sizeof(T);

		runRows(par,h,[&](int y0,int y1)
		{
			for (int y=y0; y<y1; y++)
			{
				if (hz) blurRowH(m.row(y),t.row(y),w,type);
				else memcpy(t.row(y),m.row(y),bytes);
			}
		});
		runRows(par,h,[&](int y0,int y1)
		{
			for (int y=y0; y<y1; y++)
			{
				if (vt) blurRowV([&](int yy) -> const T * { return t.row(yy); },m.row(y),y,h,w,type);
				else memcpy(m.row(y),t.row(y),bytes);
			}
		});
	}

	// blur passes in both directions, then the passes of the larger of blurH/blurV in its direction only.
	// t: scratch plane of the size of m. type 2..4: MarcFD's blurs, each pass works in both directions
	// (blurH==blurV, checked by the Engine).
	void blur(const Plane<T> &m,const Plane<T> &t,int type,int blurH,int blurV,Parallel *par) const
	{
		if (type>=2)
		{
			orig().blur(m,t,(type==2) ? 0:((type==3) ? 1:2),blurH,par);
			return;
		}

		const int both=std::min(blurH,blurV),rest=std::max(blurH,blurV)-both;
		const bool hz=blurH>both,vt=blurV>both;

		for (int i=0; i<both; i++) blurSweeps(m,t,type,true,true,par);
		for (int i=0; i<rest; i++) blurSweeps(m,t,type,hz,vt,par);
	}

	static N reduceH(const T *r,int x,int s)
	{
		return (s!=0) ? avg(reduceH(r,x,s-1),reduceH(r,x+(1 << (s-1)),s-1)):load(r,x);
	}

	static N reduceV(const CPlane<T> &p,int x,int y,int ssw,int s)
	{
		return (s!=0) ? avg(reduceV(p,x,y,ssw,s-1),reduceV(p,x,y+(1 << (s-1)),ssw,s-1)):reduceH(p.row(y),x,ssw);
	}

	// Luma mask to chroma size. 4:2:0 and 4:2:2 as aWarpSharpMT (MPEG-1: rounded pair averages, horizontal first;
	// MPEG-2: 1-2-1 horizontal filter, vertical sum for 4:2:0), 4:1:1 as aWarpSharpMT; other subsamplings
	// average pairs the same way.
	void guideRows(const CPlane<T> &y,const Plane<T> &c,int ssw,int ssh,bool mpeg2,int y0,int y1) const
	{
		for (int yy=y0; yy<y1; yy++)
		{
			T *o=c.row(yy);
			const T *a=y.row(yy << ssh);

			if (mpeg2 && (ssw==1) && (ssh<=1))
			{
				const T *b=y.row((yy << ssh)+ssh);
				N c2=(ssh!=0) ? (load(a,0)+load(b,0)):load(a,0);

				for (int x=0; x<c.w; x++)
				{
					const N c0=c2;
					const N c1=(ssh!=0) ? (load(a,2*x)+load(b,2*x)):load(a,2*x);

					c2=(ssh!=0) ? (load(a,2*x+1)+load(b,2*x+1)):load(a,2*x+1);
					o[x]=static_cast<T>(mpeg2Round(c0+c1+c1+c2,(ssh!=0) ? 3:2));
				}
			}
			else
			{
				if ((ssw==2) && (ssh==0))
				{
					if (mpeg2)
					{
						// Left edge, then 1 2 3 4 3 2 1 across
						if (c.w>0)
							o[0]=static_cast<T>(mpeg2Round(10*load(a,0)+3*load(a,1)+2*load(a,2)+load(a,3),4));
						for (int x=1; x<c.w; x++)
						{
							const int x4=x << 2;

							o[x]=static_cast<T>(mpeg2Round(load(a,x4-3)+2*load(a,x4-2)+3*load(a,x4-1)+4*load(a,x4)+
								3*load(a,x4+1)+2*load(a,x4+2)+load(a,x4+3),4));
						}
					}
					else
					{
						for (int x=0; x<c.w; x++)
						{
							const int x4=x << 2;

							o[x]=static_cast<T>(mpeg2Round(load(a,x4)+load(a,x4+1)+load(a,x4+2)+load(a,x4+3),2));
						}
					}
				}
				else
				{
					if ((ssw==1) && (ssh==1))
					{
						const T *b=y.row((yy << 1)+1);

						for (int x=0; x<c.w; x++)
							o[x]=static_cast<T>(avg(avg(load(a,2*x),load(a,2*x+1)),avg(load(b,2*x),load(b,2*x+1))));
					}
					else
					{
						if ((ssw==1) && (ssh==0))
						{
							for (int x=0; x<c.w; x++) o[x]=static_cast<T>(avg(load(a,2*x),load(a,2*x+1)));
						}
						else
						{
							for (int x=0; x<c.w; x++) o[x]=static_cast<T>(reduceV(y,x << ssw,yy << ssh,ssw,ssh));
						}
					}
				}
			}
		}
	}

	void guide(const CPlane<T> &y,const Plane<T> &c,int ssw,int ssh,bool mpeg2,Parallel *par) const
	{
		runRows(par,c.h,[&](int y0,int y1) { guideRows(y,c,ssw,ssh,mpeg2,y0,y1); });
	}

	// Warp of a plane along a mask of its size; src is the plane itself (smagl 0) or four times its size (smagl 2).
	// wmode 1 (smagl 0 only): MarcFD's warp, depths in its units (aWarpSharp's depth*blurlevel*128).
	void warp(const CPlane<T> &src,const CPlane<T> &e,const Plane<T> &d,int depthH,int depthV,int smagl,
		Parallel *par) const
	{
		if (wmode==1)
		{
			orig().warp(src,e,d,depthH,depthV,par);
			return;
		}

		WarpRow<T> r;

		r.src=src.p;
		r.src_stride=src.stride;
		r.w=d.w;
		r.h=d.h;
		r.pixel_max=pixelMax<T>(bits);
		r.depthHf=static_cast<float>(depthH);
		r.depthVf=static_cast<float>(depthV);
		if (!IsFloat<T>::value)
		{
			r.depthH=depthH*(1 << (21-bits));
			r.depthV=depthV*(1 << (21-bits));
		}

		runRows(par,d.h,[&](int y0,int y1)
		{
			WarpRow<T> rr=r;

			for (int y=y0; y<y1; y++)
			{
				rr.y=y;
				rr.eu=e.row((y>0) ? (y-1):0);
				rr.ec=e.row(y);
				rr.ed=e.row((y<(d.h-1)) ? (y+1):y);
				rr.dst=d.row(y);
				if (smagl!=0) warpRow<2>(rr,0,d.w);
				else warpRow<0>(rr,0,d.w);
			}
		});
	}

	// aWarp4 planes that are not cared for: every fourth sample of the large clip.
	static void pointSample(const CPlane<T> &s,const Plane<T> &d)
	{
		for (int y=0; y<d.h; y++)
		{
			const T *a=s.row(y*4);
			T *o=d.row(y);

			for (int x=0; x<d.w; x++) o[x]=a[x*4];
		}
	}
};

template<typename T>
CPlane<T> viewIn(const FrameView &f,int i,int w,int h)
{
	CPlane<T> p;

	p.p=reinterpret_cast<const T *>(f.data[i]);
	p.stride=f.stride[i]/static_cast<ptrdiff_t>(sizeof(T));
	p.w=w;
	p.h=h;
	return p;
}

template<typename T>
Plane<T> viewOut(const FrameOut &f,int i,int w,int h)
{
	Plane<T> p;

	p.p=reinterpret_cast<T *>(f.data[i]);
	p.stride=f.stride[i]/static_cast<ptrdiff_t>(sizeof(T));
	p.w=w;
	p.h=h;
	return p;
}

const char *kindName(Kind k)
{
	switch (k)
	{
		case KindWarpSharp2 : return "aWarpSharp2";
		case KindWarpSharp : return "aWarpSharp";
		case KindSobel : return "aSobel";
		case KindBlur : return "aBlur";
		case KindWarp : return "aWarp";
		case KindWarp4 : return "aWarp4";
	}
	return "aWarpSharp";
}

}


Engine::Engine(const Params &p,const Format &f) : p_(p),fmt_(f)
{
	const std::string name=kindName(p.kind);

	if (!(((f.bits>=8) && (f.bits<=16)) || (f.bits==32)))
		throw std::runtime_error(name+": unsupported bit depth");
	if (f.planes==1) p_.chroma=ChromaIgnore;
	if (!p.original)
	{
		if ((p.thresh<0) || (p.thresh>255)) throw std::runtime_error(name+": 'thresh' must be 0..255");
		if ((p.threshC<0) || (p.threshC>255)) throw std::runtime_error(name+": 'threshC' must be 0..255");
		if (p.blur<0) throw std::runtime_error(name+": 'blur' must be >=0");
		if (p.blurV<0) throw std::runtime_error(name+": 'blurV' must be >=0");
		if (p.blurC<0) throw std::runtime_error(name+": 'blurC' must be >=0");
		if (p.blurVC<0) throw std::runtime_error(name+": 'blurVC' must be >=0");
		if ((p.type<0) || (p.type>4)) throw std::runtime_error(name+": 'type' must be 0..4");
		if ((p.mode<0) || (p.mode>1)) throw std::runtime_error(name+": 'mode' must be 0,1");
		if ((p.wmode<0) || (p.wmode>1)) throw std::runtime_error(name+": 'wmode' must be 0,1");
		if ((p.type>=2) && ((p.blurV!=p.blur) || (p.blurVC!=p.blurC)))
			throw std::runtime_error(name+": type=2..4 blur in both directions in one pass: 'blurV' must be equal to 'blur' and 'blurVC' to 'blurC'");
		if ((p.depth<-128) || (p.depth>127)) throw std::runtime_error(name+": 'depth' must be -128..127");
		if ((p.depthC<-128) || (p.depthC>127)) throw std::runtime_error(name+": 'depthC' must be -128..127");
		if ((p.depthV<-128) || (p.depthV>127)) throw std::runtime_error(name+": 'depthV' must be -128..127");
		if ((p.depthVC<-128) || (p.depthVC>127)) throw std::runtime_error(name+": 'depthVC' must be -128..127");
		if ((p.chroma<0) || (p.chroma>6)) throw std::runtime_error(name+": 'chroma' must be 0..6");
	}
	if ((f.width<1) || (f.height<1)) throw std::runtime_error(name+": empty clip");
}


void Engine::Process(const FrameView &src,const FrameView &edge,const FrameOut &out,Parallel *par) const
{
	if (fmt_.bits==32) Run<float>(src,edge,out,par);
	else
	{
		if (fmt_.bits>8) Run<uint16_t>(src,edge,out,par);
		else Run<uint8_t>(src,edge,out,par);
	}
}


template<typename T>
void Engine::Run(const FrameView &srcf,const FrameView &edgef,const FrameOut &outf,Parallel *par) const
{
	const Params &p=p_;
	Ops<T> ops;

	ops.bits=fmt_.bits;
	ops.wmode=p.wmode;

	const int np=fmt_.planes;
	const int ch=p.chroma;
	const int scale=(p.kind==KindWarp4) ? 4:1;
	CPlane<T> src[3],edg[3];
	Plane<T> dst[3];

	for (int i=0; i<np; i++)
	{
		const int w=fmt_.PlaneWidth(i),h=fmt_.PlaneHeight(i);

		src[i]=viewIn<T>(srcf,i,w*scale,h*scale);
		dst[i]=viewOut<T>(outf,i,w,h);
		if ((p.kind==KindWarp) || (p.kind==KindWarp4)) edg[i]=viewIn<T>(edgef,i,w,h);
	}

	// Warp depths; wmode=1 counts in the units of MarcFD's aWarpSharp: aWarpSharp2 depth*256, aWarpSharp's
	// depth*blurlevel*128 (original=true, chroma divided by the subsampling in each direction).
	int dH=p.depth,dV=p.depthV,dCH=p.depthC,dCV=p.depthVC;

	if (p.original)
	{
		dH=dV=std::min(p.origDepth,32767);
		dCH=std::min(p.origDepth >> fmt_.ssw,32767);
		dCV=std::min(p.origDepth >> fmt_.ssh,32767);
	}
	else
	{
		if (p.wmode==1)
		{
			dH*=256;
			dV*=256;
			dCH*=256;
			dCV*=256;
		}
	}

	const T neutral=neutralChroma<T>(fmt_.bits);

	auto chromaFill=[&]()
	{
		for (int i=1; i<np; i++) fillPlane(dst[i],neutral);
	};
	auto chromaCopy=[&]()
	{
		for (int i=1; i<np; i++)
		{
			if (p.kind==KindWarp4) Ops<T>::pointSample(src[i],dst[i]);
			else copyPlane(src[i],dst[i]);
		}
	};

	switch (p.kind)
	{
		case KindSobel :
		{
			if (ch<5) ops.mask(src[0],dst[0],p.thresh,p.mode,par);
			else copyPlane(src[0],dst[0]);
			if (np==1) break;
			if (ch==ChromaZero) chromaFill();
			else
			{
				if ((ch==ChromaIgnore) || (ch==ChromaCopy)) chromaCopy();
				else
				{
					for (int i=1; i<np; i++) ops.mask(src[i],dst[i],p.threshC,p.mode,par);
				}
			}
			break;
		}
		case KindBlur :
		{
			Buf<T> tmp(fmt_.width,fmt_.height);

			for (int i=0; i<np; i++) copyPlane(src[i],dst[i]);

			auto blurPlane=[&](int i,int bh,int bv)
			{
				Plane<T> t=tmp.plane;

				t.w=dst[i].w;
				t.h=dst[i].h;
				ops.blur(dst[i],t,p.type,bh,bv,par);
			};

			if (ch<5) blurPlane(0,p.blur,p.blurV);
			if (np==1) break;
			if (ch==ChromaZero) chromaFill();
			else
			{
				if (ch>=ChromaProcess)
				{
					for (int i=1; i<np; i++) blurPlane(i,p.blurC,p.blurVC);
				}
			}
			break;
		}
		case KindWarp :
		case KindWarp4 :
		{
			const int smagl=(p.kind==KindWarp4) ? 2:0;
			const bool w4=(p.kind==KindWarp4);

			if ((ch<5) && (w4 || (dH!=0) || (dV!=0))) ops.warp(src[0],edg[0],dst[0],dH,dV,smagl,par);
			else
			{
				if (w4) Ops<T>::pointSample(src[0],dst[0]);
				else copyPlane(src[0],dst[0]);
			}
			if (np==1) break;

			const bool cdepth=w4 || (dCH!=0) || (dCV!=0);

			if (ch==ChromaZero) chromaFill();
			else
			{
				if ((ch==ChromaIgnore) || (ch==ChromaCopy) || !cdepth) chromaCopy();
				else
				{
					if ((ch==ChromaProcess) || (ch==ChromaOnly))
					{
						for (int i=1; i<np; i++) ops.warp(src[i],edg[i],dst[i],dCH,dCV,smagl,par);
					}
					else
					{
						CPlane<T> guide=edg[0];
						Buf<T> g(dst[1].w,dst[1].h);

						if ((fmt_.ssw!=0) || (fmt_.ssh!=0))
						{
							ops.guide(edg[0],g.plane,fmt_.ssw,fmt_.ssh,p.mpeg2,par);
							guide=CPlane<T>(g.plane);
						}
						for (int i=1; i<np; i++) ops.warp(src[i],guide,dst[i],dCH,dCV,smagl,par);
					}
				}
			}
			break;
		}
		case KindWarpSharp2 :
		case KindWarpSharp :
		{
			// The output planes serve as blur scratch (the warp writes them afterwards), as in the original.
			Buf<T> maskY(fmt_.width,fmt_.height);

			if (ch!=ChromaOnly)
			{
				ops.mask(src[0],maskY.plane,p.thresh,p.mode,par);
				ops.blur(maskY.plane,dst[0],p.type,p.blur,p.blurV,par);
				if (p.origShow)
				{
					copyPlane(CPlane<T>(maskY.plane),dst[0]);
					for (int i=1; i<np; i++) copyPlane(src[i],dst[i]);
					break;
				}
				if ((ch!=ChromaGuideOnly) && ((dH!=0) || (dV!=0)))
					ops.warp(src[0],maskY.plane,dst[0],dH,dV,0,par);
				else copyPlane(src[0],dst[0]);
			}
			else copyPlane(src[0],dst[0]);
			if (np==1) break;

			const bool cdepth=(dCH!=0) || (dCV!=0);

			if (ch==ChromaZero) chromaFill();
			else
			{
				if ((ch==ChromaIgnore) || (ch==ChromaCopy) || !cdepth) chromaCopy();
				else
				{
					if ((ch==ChromaProcess) || (ch==ChromaOnly))
					{
						Buf<T> mc(dst[1].w,dst[1].h);

						for (int i=1; i<np; i++)
						{
							ops.mask(src[i],mc.plane,p.threshC,p.mode,par);
							ops.blur(mc.plane,dst[i],p.type,p.blurC,p.blurVC,par);
							ops.warp(src[i],mc.plane,dst[i],dCH,dCV,0,par);
						}
					}
					else
					{
						CPlane<T> guide=maskY.plane;
						Buf<T> g(dst[1].w,dst[1].h);

						if ((fmt_.ssw!=0) || (fmt_.ssh!=0))
						{
							ops.guide(maskY.plane,g.plane,fmt_.ssw,fmt_.ssh,p.mpeg2,par);
							guide=CPlane<T>(g.plane);
						}
						for (int i=1; i<np; i++) ops.warp(src[i],guide,dst[i],dCH,dCV,0,par);
					}
				}
			}
			break;
		}
	}
}

}
