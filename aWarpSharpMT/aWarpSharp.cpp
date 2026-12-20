// aWarpSharp package 2016.06.23 for Avisynth+ and Avisynth 2.6
// based on Firesledge's 2015.12.30 for Avisynth 2.5
// aWarpSharp package 2012.03.28 for Avisynth 2.5
// Copyright (C) 2003 MarcFD, 2012 Skakov Pavel
// 2015 Firesledge
// 2016 pinterf
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#include <emmintrin.h>
#include <smmintrin.h>
#include <immintrin.h> // _mm_undefined

#include "./avs/minmax.h"
#include "./aWarpSharp.h"

// For VS2010
#ifndef _mm_undefined_si128
#define _mm_undefined_si128 _mm_setzero_si128
#endif

#define myfree(ptr) if (ptr!=nullptr) { free(ptr); ptr=nullptr;}
#define myAlignedFree(ptr) if (ptr!=nullptr) { _aligned_free(ptr); ptr=nullptr;}

static bool aWarpSharp_Enable_SSE2,aWarpSharp_Enable_SSE41,aWarpSharp_Enable_AVX;

static ThreadPoolInterface *poolInterface;

extern "C" void JPSDR_Warp2_8_SSE2(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,int32_t src_pitch,
	int32_t edg_pitchp,int32_t edg_pitchn,int32_t y_limit_min,int32_t y_limit_max,const short *x_limit_min,const short *x_limit_max,
	int32_t i_,int32_t depthH,int32_t depthV);
extern "C" void JPSDR_Warp2_8_AVX(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,int32_t src_pitch,
	int32_t edg_pitchp,int32_t edg_pitchn,int32_t y_limit_min,int32_t y_limit_max,const short *x_limit_min,const short *x_limit_max,
	int32_t i_,int32_t depthH,int32_t depthV);
extern "C" void JPSDR_Warp0_8_SSE2(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,int32_t src_pitch,
	int32_t edg_pitchp,int32_t edg_pitchn,int32_t y_limit_min,int32_t y_limit_max,const short *x_limit_min,const short *x_limit_max,
	int32_t i_,uint32_t depthH,int32_t depthV);
extern "C" void JPSDR_Warp0_8_AVX(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,int32_t src_pitch,
	int32_t edg_pitchp,int32_t edg_pitchn,int32_t y_limit_min,int32_t y_limit_max,const short *x_limit_min,const short *x_limit_max,
	int32_t i_,int32_t depthH,int32_t depthV);

extern "C" void JPSDR_Sobel_8_SSE2(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_8_SSE2_a(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_8_SSE2_b(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_8_AVX(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_8_AVX_a(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_8_AVX_b(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_SSE2(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_SSE2_a(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_SSE2_b(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_AVX(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_AVX_a(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);
extern "C" void JPSDR_Sobel_16_AVX_b(const unsigned char *psrc,unsigned char *pdst,int32_t src_pitch,int32_t y_,int32_t height,
	int32_t i_,int32_t thresh);

extern "C" void JPSDR_H_BlurR6_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR6_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size,const unsigned char *dq0toF);

extern "C" void JPSDR_H_BlurR6a_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6b_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6c_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_V_BlurR6a_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6b_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6c_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);

extern "C" void JPSDR_V_BlurR6a_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6b_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6c_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);

extern "C" void JPSDR_H_BlurR6_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR6a_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6b_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6c_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_H_BlurR6_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR6a_16_AVX(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6b_16_AVX(unsigned char *psrc2,unsigned char *ptmp2);
extern "C" void JPSDR_H_BlurR6c_16_AVX(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_V_BlurR6a_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6b_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6c_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);

extern "C" void JPSDR_V_BlurR6a_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6b_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);
extern "C" void JPSDR_V_BlurR6c_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t tmp_pitch, int32_t src_row_size_16);

extern "C" void JPSDR_H_BlurR2_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR2_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size,const unsigned char *dq0toF);

extern "C" void JPSDR_H_BlurR2a_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_V_BlurR2_8_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16,
	int32_t tmp_pitchp1,int32_t tmp_pitchp2,int32_t tmp_pitchn1,int32_t tmp_pitchn2);
extern "C" void JPSDR_V_BlurR2_8_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16,
	int32_t tmp_pitchp1,int32_t tmp_pitchp2,int32_t tmp_pitchn1,int32_t tmp_pitchn2);

extern "C" void JPSDR_H_BlurR2_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR2a_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_H_BlurR2_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16);
extern "C" void JPSDR_H_BlurR2a_16_AVX(unsigned char *psrc2,unsigned char *ptmp2);

extern "C" void JPSDR_V_BlurR2_16_SSE2(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16,
	int32_t tmp_pitchp1,int32_t tmp_pitchp2,int32_t tmp_pitchn1,int32_t tmp_pitchn2);
extern "C" void JPSDR_V_BlurR2_16_AVX(unsigned char *psrc2,unsigned char *ptmp2,int32_t src_row_size_16,
	int32_t tmp_pitchp1,int32_t tmp_pitchp2,int32_t tmp_pitchn1,int32_t tmp_pitchn2);

extern "C" void JPSDR_GuideChroma1_8_SSE2(const unsigned char *py,unsigned char *pu,int32_t pitch_y,int32_t width_uv_8);
extern "C" void JPSDR_GuideChroma2_8_SSE2(const unsigned char *py,unsigned char *pu,int32_t width_uv_8);
extern "C" void JPSDR_GuideChroma1_8_AVX(const unsigned char *py,unsigned char *pu,int32_t pitch_y,int32_t width_uv_8);
extern "C" void JPSDR_GuideChroma2_8_AVX(const unsigned char *py,unsigned char *pu,int32_t width_uv_8);

extern "C" void JPSDR_GuideChroma1_16_AVX(const uint16_t *py,uint16_t *pu,int32_t pitch_y,int32_t width_uv_8);
extern "C" void JPSDR_GuideChroma2_16_AVX(const uint16_t *py,uint16_t *pu,int32_t width_uv_8);

__declspec(align(16)) static const unsigned char dq0toF[0x10]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};


// ***************************************
// Code for original aWarpSharp - Begin
// ***************************************

static AVS_FORCEINLINE int32_t avg(int32_t a, int32_t b) { return((a+b+1)/2); }
static AVS_FORCEINLINE int32_t floor_div(int32_t x, int32_t d) { return((x>=0) ? x/d : -((-x+d-1)/d)); }

static AVS_FORCEINLINE int32_t sample(const unsigned char *src,int32_t x,int32_t y,int32_t wm1,int32_t hm1,int32_t pitch)
{
	return(src[static_cast<ptrdiff_t>(clamp(y,0,hm1))*pitch+clamp(x,0,wm1)]);
}

static AVS_FORCEINLINE int32_t blur_value(const int32_t q[7])
{
  const int32_t outer=avg(avg(q[6],q[5]),avg(q[4],q[3]));
  const int32_t inner=avg(avg(q[2],q[1]),q[0]);

  return(avg(avg(outer,inner),inner));
}


// The original writes each completed row back before reading the next.
// Therefore this stage must run serially, in ascending row order.
// The problem of not MT is that srcp8=dstp8 when called.
static void orig_BlurHQ_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t width,const int32_t height)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	const int32_t hm2=height-2;
	unsigned char *dst=dstp8;
	std::vector<int> row(width);
	
	dst+=2*dst_pitch;
	
	for (int32_t y=2; y<hm2; y++)
	{
		const int32_t ym2=y-2;
		const int32_t ym1=y-1;
		const int32_t yp2=y+2;

		for (int32_t x=0; x<width; x++)
			row[x]=sample(srcp8,x,ym2,wm1,hm1,src_pitch)+4*sample(srcp8,x,ym1,wm1,hm1,src_pitch)
				+10*sample(srcp8,x,y,wm1,hm1,src_pitch)+sample(srcp8,x,yp2,wm1,hm1,src_pitch);

		for (int32_t x=0; x<width; x++)
			dst[x] = static_cast<unsigned char>((row[max(0,x-2)]+4*row[max(0,x-1)]+6*row[x]+4*row[min(wm1,x+1)]+row[min(wm1,x+2)]+64)/256);
			
		dst+=dst_pitch;
	}
}


static void orig_Sobel_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,int threshold)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	for (int32_t y=0; y<height; y++)
	{
		const int32_t ym1=y-1;
		const int32_t yp1=y+1;

		for (int32_t x=0; x<width; x++)
		{
			const int32_t xm1=x-1;
			const int32_t xp1=x+1;

			const int tl=sample(srcp8,xm1,ym1,wm1,hm1,src_pitch),tr=sample(srcp8,xp1,ym1,wm1,hm1,src_pitch);
			const int bl=sample(srcp8,xm1,yp1,wm1,hm1,src_pitch),br=sample(srcp8,xp1,yp1,wm1,hm1,src_pitch);
			const int top=avg(tl,tr), bottom = avg(bl,br);
			const int v=abs(avg(sample(srcp8,x,ym1,wm1,hm1,src_pitch),top)-avg(sample(srcp8,x,yp1,wm1,hm1,src_pitch),bottom));
			// MM4/MM7 were overwritten by the vertical part in the original.
			const int h=abs(avg(sample(srcp8,xm1,y,wm1,hm1,src_pitch),avg(tl,bl))-
				avg(sample(srcp8,xp1,y,wm1,hm1,src_pitch),avg(top,bottom)));
			const int sum=(h+v)&255; // Original PADDB, not PADDUSB.
			int edge=min(255,min(255,2*sum)+sum);

			edge=min(255,edge+abs(h-v));
			edge=min(255,min(255,2*edge)+edge);
			dst[x]=static_cast<unsigned char>(min(edge,threshold));
		}

		dst+=dst_pitch;
	}
}


static void orig_Sobel_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,int threshold,const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	dst+=ymin*dst_pitch;

	for (int32_t y=ymin; y<ymax; y++)
	{
		const int32_t ym1=y-1;
		const int32_t yp1=y+1;

		for (int32_t x=0; x<width; x++)
		{
			const int32_t xm1=x-1;
			const int32_t xp1=x+1;

			const int tl=sample(srcp8,xm1,ym1,wm1,hm1,src_pitch),tr=sample(srcp8,xp1,ym1,wm1,hm1,src_pitch);
			const int bl=sample(srcp8,xm1,yp1,wm1,hm1,src_pitch),br=sample(srcp8,xp1,yp1,wm1,hm1,src_pitch);
			const int top=avg(tl,tr),bottom=avg(bl,br);
			const int v=abs(avg(sample(srcp8,x,ym1,wm1,hm1,src_pitch),top)-avg(sample(srcp8,x,yp1,wm1,hm1,src_pitch),bottom));
			// MM4/MM7 were overwritten by the vertical part in the original.
			const int h=abs(avg(sample(srcp8,xm1,y,wm1,hm1,src_pitch),avg(tl,bl))-
				avg(sample(srcp8,xp1,y,wm1,hm1,src_pitch),avg(top,bottom)));
			const int sum=(h+v)&255; // Original PADDB, not PADDUSB.
			int edge=min(255,min(255,2*sum)+sum);

			edge=min(255,edge+abs(h-v));
			edge=min(255,min(255,2*edge)+edge);
			dst[x]=static_cast<unsigned char>(min(edge,threshold));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurH_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	for (int32_t y=0; y<height; y++)
	{
		for (int32_t x=0; x<width; x++)
		{
			int q[7];
			
			q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
			for (int32_t k=1; k<=6; k++)
				q[k]=avg(sample(srcp8,x-k,y,wm1,hm1,src_pitch),sample(srcp8,x+k,y,wm1,hm1,src_pitch));

			dst[x]=static_cast<unsigned char>(blur_value(q));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurH_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	dst+=ymin*dst_pitch;

	for (int32_t y=ymin; y<ymax; y++)
	{
		for (int32_t x=0; x<width; x++)
		{
			int q[7];
			
			q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
			for (int32_t k=1; k<=6; k++)
				q[k]=avg(sample(srcp8,x-k,y,wm1,hm1,src_pitch),sample(srcp8,x+k,y,wm1,hm1,src_pitch));

			dst[x]=static_cast<unsigned char>(blur_value(q));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurV_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;
	int32_t y0,y1;

	y0=0; y1=min(height,6);
	
	for (int32_t y=y0; y<y1; y++)
	{
		for (int32_t x=0; x<width; x++)
		{
			int q[7];
			
			q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
			for (int32_t k=1; k<=6; k++)
				q[k]=sample(srcp8,x,y+k,wm1,hm1,src_pitch);

			dst[x]=static_cast<unsigned char>(blur_value(q));
		}

		dst+=dst_pitch;
	}
	
	if ((height-6)>6)
	{
		y0=6; y1=height-6;
		
		dst=dstp8+y0*dst_pitch;

		for (int32_t y=y0; y<y1; y++)
		{
			for (int32_t x=0; x<width; x++)
			{
				int q[7];
			
				q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
				for (int32_t k=1; k<=6; k++)
					q[k]=avg(sample(srcp8,x,y-k,wm1,hm1,src_pitch),sample(srcp8,x,y+k,wm1,hm1,src_pitch));

				dst[x]=static_cast<unsigned char>(blur_value(q));
			}

			dst+=dst_pitch;
		}
	}

	if (height>6)
	{
		y0=height-6; y1=height;
		
		dst=dstp8+y0*dst_pitch;

		for (int32_t y=y0; y<y1; y++)
		{
			for (int32_t x=0; x<width; x++)
			{
				int q[7];
			
				q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
				for (int32_t k=1; k<=6; k++)
					q[k]=sample(srcp8,x,y-k,wm1,hm1,src_pitch);

				dst[x]=static_cast<unsigned char>(blur_value(q));
			}

			dst+=dst_pitch;
		}
	}
}


static void orig_BlurV_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;
	int32_t y0,y1;

	if (ymin<6)
	{
		y0=ymin; y1=min(ymax,6);
		
		dst=dstp8+y0*dst_pitch;
	
		for (int32_t y=y0; y<y1; y++)
		{
			for (int32_t x=0; x<width; x++)
			{
				int q[7];
			
				q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
				for (int32_t k=1; k<=6; k++)
					q[k]=sample(srcp8,x,y+k,wm1,hm1,src_pitch);

				dst[x]=static_cast<unsigned char>(blur_value(q));
			}

			dst+=dst_pitch;
		}
	}
	
	if ((ymax>=6) && ((height-6)>6))
	{
		y0=max(6,ymin); y1=min(height-6,ymax);
		
		dst=dstp8+y0*dst_pitch;

		for (int32_t y=y0; y<y1; y++)
		{
			for (int32_t x=0; x<width; x++)
			{
				int q[7];
			
				q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
				for (int32_t k=1; k<=6; k++)
					q[k]=avg(sample(srcp8,x,y-k,wm1,hm1,src_pitch),sample(srcp8,x,y+k,wm1,hm1,src_pitch));

				dst[x]=static_cast<unsigned char>(blur_value(q));
			}

			dst+=dst_pitch;
		}
	}
	
	if ((ymax>=(height-6)) && (height>6))
	{
		y0=max(ymin,height-6); y1=min(ymax,height);
		
		dst=dstp8+y0*dst_pitch;

		for (int32_t y=y0; y<y1; y++)
		{
			for (int32_t x=0; x<width; x++)
			{
				int q[7];
			
				q[0]=sample(srcp8,x,y,wm1,hm1,src_pitch);
				for (int32_t k=1; k<=6; k++)
					q[k]=sample(srcp8,x,y-k,wm1,hm1,src_pitch);

				dst[x]=static_cast<unsigned char>(blur_value(q));
			}

			dst+=dst_pitch;
		}
	}
}


static void orig_BlurH2_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	for (int32_t y=0; y<height; y++)
	{
		for (int32_t x=0; x<width; x++)
		{
			dst[x]=static_cast<unsigned char>(avg(
				avg(sample(srcp8,x,y,wm1,hm1,src_pitch),avg(sample(srcp8,x-1,y,wm1,hm1,src_pitch),sample(srcp8,x+1,y,wm1,hm1,src_pitch))),
				avg(sample(srcp8,x-2,y,wm1,hm1,src_pitch),sample(srcp8,x+2,y,wm1,hm1,src_pitch))));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurH2_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	unsigned char *dst=dstp8;

	dst+=ymin*dst_pitch;

	for (int32_t y=ymin; y<ymax; y++)
	{
		for (int32_t x=0; x<width; x++)
		{
			dst[x]=static_cast<unsigned char>(avg(
				avg(sample(srcp8,x,y,wm1,hm1,src_pitch),avg(sample(srcp8,x-1,y,wm1,hm1,src_pitch),sample(srcp8,x+1,y,wm1,hm1,src_pitch))),
				avg(sample(srcp8,x-2,y,wm1,hm1,src_pitch),sample(srcp8,x+2,y,wm1,hm1,src_pitch))));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurV2_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	const int32_t hm2=height-2;
	unsigned char *dst=dstp8;

	if (height<4) return;
	
	dst+=dst_pitch*2;
	
	for (int32_t y=2; y<hm2; y++)
	{
		const int32_t ym2=y-2;
		const int32_t ym1=y-1;
		const int32_t yp2=y+2;

		for (int32_t x=0; x<width; x++)
		{
			// Both MM3 and MM4 load the center row, not center and next row.
			dst[x] = static_cast<unsigned char>(avg(
				avg(sample(srcp8,x,y,wm1,hm1,src_pitch),avg(sample(srcp8,x,ym1,wm1,hm1,src_pitch),sample(srcp8,x,y,wm1,hm1,src_pitch))),
				avg(sample(srcp8,x,ym2,wm1,hm1,src_pitch),sample(srcp8,x,yp2,wm1,hm1,src_pitch))));
		}

		dst+=dst_pitch;
	}
}


static void orig_BlurV2_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const int32_t hm1=height-1;
	const int32_t hm2=height-2;
	unsigned char *dst=dstp8;
	int32_t y0,y1;

	if (height<4) return;
	
	y0=max(2,ymin);
	y1=min(ymax,height-2);

	dst+=y0*dst_pitch;

	for (int32_t y=y0; y<y1; y++)
	{
		const int32_t ym2=y-2;
		const int32_t ym1=y-1;
		const int32_t yp2=y+2;

		for (int32_t x=0; x<width; x++)
		{
			// Both MM3 and MM4 load the center row, not center and next row.
			dst[x] = static_cast<unsigned char>(avg(
				avg(sample(srcp8,x,y,wm1,hm1,src_pitch),avg(sample(srcp8,x,ym1,wm1,hm1,src_pitch),sample(srcp8,x,y,wm1,hm1,src_pitch))),
				avg(sample(srcp8,x,ym2,wm1,hm1,src_pitch),sample(srcp8,x,yp2,wm1,hm1,src_pitch))));
		}

		dst+=dst_pitch;
	}
}


static void orig_Guide_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height)
{
	const unsigned char *src=srcp8;
	unsigned char *dst=dstp8;
	const int32_t src_pitch2=src_pitch*2;

	for (int32_t y=0; y<height; y++)
	{
		const unsigned char *a=src;
		const unsigned char *b=a+src_pitch;
		
		// YV12: rounded horizontal pairs first, then rounded vertical pair.
		for (int32_t x=0; x<width; x++)
		{
			dst[x]=static_cast<unsigned char>(avg(avg(a[0],a[1]),avg(b[0],b[1])));

			a+=2;
			b+=2;
		}
		
		src+=src_pitch2;
		dst+=dst_pitch;
	}
}


static void orig_Guide_MT_c(const unsigned char *srcp8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t dst_pitch,const int32_t width,const int32_t height,const int32_t ymin,const int32_t ymax)
{
	const unsigned char *src=srcp8;
	unsigned char *dst=dstp8;
	const int32_t src_pitch2=src_pitch*2;

	src+=ymin*src_pitch2;
	dst+=ymin*dst_pitch;

	for (int32_t y=ymin; y<ymax; y++)
	{
		const unsigned char *a=src;
		const unsigned char *b=a+src_pitch;
		
		// YV12: rounded horizontal pairs first, then rounded vertical pair.
		for (int32_t x=0; x<width; x++)
		{
			dst[x]=static_cast<unsigned char>(avg(avg(a[0],a[1]),avg(b[0],b[1])));

			a+=2;
			b+=2;
		}
		
		src+=src_pitch2;
		dst+=dst_pitch;
	}
}


static void orig_Warp_c(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
  const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,int depth)
{
	const int32_t wm1=width-1;
	const unsigned char *above=edgep8,*below=edgep8;
	unsigned char *dst=dstp8;
	
	below+=(edge_pitch*2);
	
	for (int32_t y=0; y<height; y++)
	{
		if ((y==0) || (y==(height-1)))
		{
			memcpy(dst,srcp8+static_cast<ptrdiff_t>(y)*src_pitch,width);

			dst+=dst_pitch;
			continue;
		}

		for (int x=0; x<width; x++)
		{
			const int gx=above[max(0,x-1)]-above[min(wm1,x+1)];
			const int gy=above[x]-below[x];
			
			// PMULHW followed by PADDSW, preserving fractional legacy depth.
			const int dx=clamp(2*floor_div(gx*128*depth,65536),-32768,32767);
			
			int dy=clamp(2*floor_div(gy*128*depth,65536),-32768,32767);
			
			dy=clamp(dy,max(-y*256,-16384),min((height-1-y)*256-1,16384));
			
			const int ix=floor_div(dx,256),iy=floor_div(dy,256);
			int sx=x+ix,sy=y+iy;
			int fx=dx-ix*256;
			const int fy=dy-iy*256;

			// The original could read outside a row. Use a defined edge extension.
			if ((sx<0) || (sx>=wm1)) { sx=clamp(sx,0,wm1); fx=0; }
			
			const int sx1 = min(sx+1,wm1);
			const unsigned char *a=srcp8+static_cast<ptrdiff_t>(sy)*src_pitch;
			const unsigned char *b=a+src_pitch;
			const int top=(a[sx]*(256-fx)+a[sx1]*fx+128)/256;
			const int bottom=(b[sx]*(256-fx)+b[sx1]*fx+128)/256;

			dst[x]=static_cast<unsigned char>((top*(256-fy)+bottom*fy+128)/256);
		}
		
		above+=edge_pitch;
		below+=edge_pitch;
		dst+=dst_pitch;
	}
}


static void orig_Warp_MT_c(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
  const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,int depth,
  const int32_t ymin,const int32_t ymax)
{
	const int32_t wm1=width-1;
	const unsigned char *above=edgep8,*below=edgep8;
	unsigned char *dst=dstp8;
	
	below+=edge_pitch*2;
	dst+=ymin*dst_pitch;
	
	if (ymin>0)
	{
		above+=(ymin-1)*edge_pitch;
		below+=(ymin-1)*edge_pitch;
	}
	
	for (int32_t y=ymin; y<ymax; y++)
	{
		if ((y==0) || (y==(height-1)))
		{
			memcpy(dst,srcp8+static_cast<ptrdiff_t>(y)*src_pitch,width);

			dst+=dst_pitch;
			continue;
		}

		for (int x=0; x<width; x++)
		{
			const int gx=above[max(0,x-1)]-above[min(wm1,x+1)];
			const int gy=above[x]-below[x];
			
			// PMULHW followed by PADDSW, preserving fractional legacy depth.
			const int dx=clamp(2*floor_div(gx*128*depth,65536),-32768,32767);
			
			int dy=clamp(2*floor_div(gy*128*depth,65536),-32768,32767);
			
			dy=clamp(dy,max(-y*256,-16384),min((height-1-y)*256-1,16384));
			
			const int ix=floor_div(dx,256),iy=floor_div(dy,256);
			int sx=x+ix,sy=y+iy;
			int fx=dx-ix*256;
			const int fy=dy-iy*256;

			// The original could read outside a row. Use a defined edge extension.
			if ((sx<0) || (sx>=wm1)) { sx=clamp(sx,0,wm1); fx=0; }
			
			const int sx1=min(sx+1,wm1);
			const unsigned char *a=srcp8+static_cast<ptrdiff_t>(sy)*src_pitch;
			const unsigned char *b=a+src_pitch;
			const int top=(a[sx]*(256-fx)+a[sx1]*fx+128)/256;
			const int bottom=(b[sx]*(256-fx)+b[sx1]*fx+128)/256;

			dst[x]=static_cast<unsigned char>((top*(256-fy)+bottom*fy+128)/256);
		}
		
		above+=edge_pitch;
		below+=edge_pitch;
		dst+=dst_pitch;
	}
}


// ***************************************
// Code for original aWarpSharp - End
// ***************************************


// warp0: SMAGL is 0
// warp2: SMAGL is 2 called from aWarp4
// uint8_t or uint16_t
template<int SMAGL,typename pixel_t>
static void warp_c(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample)
{
  const pixel_t *srcp = (const pixel_t *)srcp8;
  const pixel_t *srcp2 = (const pixel_t *) (srcp8+(((height==1) && (SMAGL==0)) ? 0:src_pitch_));
  const pixel_t *edgeptr = (const pixel_t *)edgep8;
  pixel_t *dstp = (pixel_t *)dstp8;

  const int32_t src_pitch = src_pitch_/sizeof(pixel_t);
  const int32_t edge_pitch = edge_pitch_/sizeof(pixel_t);
  const int32_t dst_pitch = dst_pitch_/sizeof(pixel_t);

  const int SMAG = 1 << SMAGL; // 180313

  const int wmod8 = ((int)width >> 3) << 3;
  const int lastx = ((width&7)!=0) ? wmod8 : ((wmod8>8) ? wmod8-8:0);
  const int beforelastx = (lastx>8) ? lastx-8:0;

  const int32_t c = width-1;
  const bool width_m8 = (width>8);
  const int width_m16 = (width>16) ? ((int)width)-16:0;
  const int width_left8 = (int)width-lastx;

  const int32_t x_limit_min[8] = {0*SMAG,-1*SMAG,-2*SMAG,-3*SMAG,-4*SMAG,-5*SMAG,-6*SMAG,-7*SMAG};
  const int32_t x_limit_max[8] = {c*SMAG,(c-1)*SMAG,(c-2)*SMAG,(c-3)*SMAG,(c-4)*SMAG,(c-5)*SMAG,(c-6)*SMAG,(c-7)*SMAG};

  const int32_t pixel_max = (1 << bits_per_sample)-1;

  const int ARITH_BITS = 7;
  const int ARITH_ONE = (1 << ARITH_BITS); // 128
  const int ARITH_ROUNDER = (1 << (ARITH_BITS - 1)); // 64

  // depth is 8 bits, scale up to always have 30 bit result
  // bits_per_sample  diff of two uint_16   depth bitdepth   result bitdepth
  //                                        mul'd depth bd   max safe result bd
  //        16               17                    8            17+8=25
  //                                               13           17+13=30
  //        14               15                    8            15+8=23
  //                                               15           15+15=30
  //        12               13                    8            13+8=21
  //                                               17           13+17=30
  //        10               11                    8            11+8=19
  //                                               19           11+19=30
  //         8                9                    8             9+8=17  (like at 8 bit pixels, but there we shift the pixels by 7 instead of depthV )
  //                    diff shl7: 16 bits         8            16+8=24

  // good for 8 bit
  depth <<= (21-bits_per_sample);
  depthV <<= (21-bits_per_sample);

  for (int32_t y=0; y<height; y++)
  {
    const int32_t y_limit_min = -y*ARITH_ONE;
    const int32_t y_limit_max = (height-1-y)*ARITH_ONE -1;
    const int32_t edg_pitchp = (y!=0) ? -edge_pitch:0;
    const int32_t edg_pitchn = (y!=(height-1)) ? edge_pitch:0;

    const pixel_t *edgprev_ptr=edgeptr,*edgnext_ptr=edgeptr;
    pixel_t *dst=dstp;

    edgprev_ptr += edg_pitchp;
    edgnext_ptr += edg_pitchn;

    int32_t edge_right[8],edge_left[8];
	
	if (width_m8)
	{
		for (uint8_t i=1; i<8; i++)
		{
			edge_left[i]=edgeptr[i-1];
			edge_right[i]=edgeptr[i+1];
		}
		edge_left[0]=edge_left[1];
		edge_right[0]=edgeptr[1];
	}
	else
	{
		if (width>2)
		{
			for (uint8_t i=1; i<(width-1); i++)
			{
				edge_left[i]=edgeptr[i-1];
				edge_right[i]=edgeptr[i+1];
			}
			edge_left[0]=edge_left[1];
			edge_right[0]=edgeptr[1];
			edge_left[width-1]=edgeptr[width-2];
			edge_right[width-1]=edgeptr[width-1];
		}
		else
		{
			if (width==2)
			{
				edge_left[0]=edgeptr[0];
				edge_right[0]=edgeptr[1];
				edge_left[1]=edgeptr[0];
				edge_right[1]=edgeptr[1];
			}
			else
			{
				edge_left[0]=edgeptr[0];
				edge_right[0]=edgeptr[0];
			}
		}
	}

    int32_t vert[8], horiz[8];
    int32_t horiz_weight[8];
    int32_t vert_weight[8];
    int32_t horiz_offset_x1[8];
    int32_t curr_0[8],curr_1[8];
    int32_t bottom_0[8],bottom_1[8];
    int32_t curr[8],bottom[8];
    int32_t result[8];
    bool b0[8],b3[8];

	for (int x=0; x<width_m16; x+=8)
    {
      for (uint8_t i=0; i<8; i++)
      {
        // depth is -128..127, src is scaled up to give mul result of 30 bits
        // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
        horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
        vert[i]=((edgprev_ptr[x+i]-edgnext_ptr[x+i])*depthV) >> 14; // depthV scaled top-bottom
      }
      // guard vertical offsets
      for (uint8_t i=0; i<8; i++)
        vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

      for (uint8_t i=0; i<8; i++)
      {
        // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
        horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
        vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
        horiz[i] >>= (7-SMAGL); // integer part: the offset itself
        vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
      }

      // horizontal things
      for (uint8_t i=0; i<8; i++)
        horiz[i] += x << SMAGL;

      // guard horizontal offsets min/max
      for (uint8_t i=0; i<8; i++)
        horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

      // mask out out-of-screen offset weights
      for (uint8_t i=0; i<8; i++)
      {
        b3[i] = x_limit_max[i]>(horiz[i]);
        b0[i] = x_limit_min[i]>(horiz[i]);
      }
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
      // keep horizontal weights where out of limit, otherwise zero

      for (uint8_t i=0; i<8; i++)
      {
        // combine vertical and horizontal offset things
        const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
        // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
        // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
		curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
		bottom_0[i] = (int32_t)srcp2[offs];				// next line
		if (horiz_weight[i]!=0)
		{
			curr_1[i] = (int32_t)srcp[offs+1];
			bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
		}
		else
		{
			curr_1[i] = curr_0[i];
			bottom_1[i] = bottom_0[i];
		}
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

        curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
        bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=vert_weight[i],b=ARITH_ONE-a;
        result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // clamp pixel min max
      for (int i=0; i<8; i++)
        result[i] = min(max(result[i],0),pixel_max);

      for (int i=0; i<8; i++)
        dst[x+i]=result[i];

      // preload for next loop
      for (int i=0; i<8; i++)
      {
        edge_left[i]=edgeptr[x+i+8-1];
        edge_right[i]=edgeptr[x+i+8+1];
      }
    }
	
	//Last 8 full raw
	if (width_m8)
    {
      for (uint8_t i=0; i<8; i++)
      {
        // depth is -128..127, src is scaled up to give mul result of 30 bits
        // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
        horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
        vert[i]=((edgprev_ptr[beforelastx+i]-edgnext_ptr[beforelastx+i])*depthV) >> 14; // depthV scaled top-bottom
      }
      // guard vertical offsets
      for (uint8_t i=0; i<8; i++)
        vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

      for (uint8_t i=0; i<8; i++)
      {
        // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
        horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
        vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
        horiz[i] >>= (7-SMAGL); // integer part: the offset itself
        vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
      }

      // horizontal things
      for (uint8_t i=0; i<8; i++)
        horiz[i] += beforelastx << SMAGL;

      // guard horizontal offsets min/max
      for (uint8_t i=0; i<8; i++)
        horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

      // mask out out-of-screen offset weights
      for (uint8_t i=0; i<8; i++)
      {
        b3[i] = x_limit_max[i]>(horiz[i]);
        b0[i] = x_limit_min[i]>(horiz[i]);
      }
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
      // keep horizontal weights where out of limit, otherwise zero

      for (uint8_t i=0; i<8; i++)
      {
        // combine vertical and horizontal offset things
        const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
        // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
        // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
		curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
		bottom_0[i] = (int32_t)srcp2[offs];				// next line
		if (horiz_weight[i]!=0)
		{
			curr_1[i] = (int32_t)srcp[offs+1];
			bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
		}
		else
		{
			curr_1[i] = curr_0[i];
			bottom_1[i] = bottom_0[i];
		}
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

        curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
        bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=vert_weight[i],b=ARITH_ONE-a;
        result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // clamp pixel min max
      for (int i=0; i<8; i++)
        result[i] = min(max(result[i],0),pixel_max);

      for (int i=0; i<8; i++)
        dst[beforelastx+i]=result[i];

      // preload for last loop
      for (int i=0; i<(width_left8-1); i++)
      {
        edge_left[i]=edgeptr[lastx+i-1];
        edge_right[i]=edgeptr[lastx+i+1];
      }
	  edge_left[width_left8-1]=edgeptr[lastx+width_left8-2];
	  edge_right[width_left8-1]=edgeptr[lastx+width_left8-1];
    }

	// Last pixels

    for (uint8_t i=0; i<width_left8; i++)
    {
      // depth is -128..127, src is scaled up to give mul result of 30 bits
      // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
      horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
      vert[i]=((edgprev_ptr[lastx+i]-edgnext_ptr[lastx+i])*depthV) >> 14; // depthV scaled top-bottom
    }
    // guard vertical offsets
    for (uint8_t i=0; i<width_left8; i++)
      vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

    for (uint8_t i=0; i<width_left8; i++)
    {
      // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
      horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
      vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
      horiz[i] >>= (7-SMAGL); // integer part: the offset itself
      vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
    }

    // horizontal things
    for (uint8_t i=0; i<width_left8; i++)
      horiz[i] += lastx << SMAGL;

    // guard horizontal offsets min/max
    for (uint8_t i=0; i<width_left8; i++)
      horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

    // mask out out-of-screen offset weights
    for (uint8_t i=0; i<width_left8; i++)
    {
      b3[i] = x_limit_max[i]>(horiz[i]);
      b0[i] = x_limit_min[i]>(horiz[i]);
    }
    for (uint8_t i=0; i<width_left8; i++)
      horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
    for (uint8_t i=0; i<width_left8; i++)
      horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
    // keep horizontal weights where out of limit, otherwise zero

    for (uint8_t i=0; i<width_left8; i++)
    {
      // combine vertical and horizontal offset things
      const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
      // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
      // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
	  curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
	  bottom_0[i] = (int32_t)srcp2[offs];				// next line
	  if (horiz_weight[i]!=0)
	  {
		curr_1[i] = (int32_t)srcp[offs+1];
		bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
	  }
	  else
	  {
		curr_1[i] = curr_0[i];
		bottom_1[i] = bottom_0[i];
	  }
    }

    // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
    // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
    for (int i=0; i<width_left8; i++)
    {
      const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

      curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
    }

    // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
    for (int i=0; i<width_left8; i++)
    {
      const int32_t a=vert_weight[i],b=ARITH_ONE-a;
      result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
    }

    // clamp pixel min max
    for (int i=0; i<width_left8; i++)
      result[i] = min(max(result[i],0),pixel_max);

    for (int i=0; i<width_left8; i++)
      dst[lastx+i]=result[i];

	// Finish line
    srcp += src_pitch*SMAG; // 180313
    srcp2 += src_pitch*SMAG;// 180313
    edgeptr += edge_pitch;
    dstp += dst_pitch;
  }
}


// warp0: SMAGL is 0
// warp2: SMAGL is 2 called from aWarp4
// uint8_t or uint16_t
template<int SMAGL,typename pixel_t>
static void warp_c_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample,const int32_t ymin,const int32_t ymax)
{
  const int SMAG = 1 << SMAGL; // 180313

  const pixel_t *srcp = (const pixel_t *)(srcp8+(ymin*SMAG*src_pitch_));
  const pixel_t *srcp2 = (const pixel_t *)(srcp8+((ymin*SMAG+1)*src_pitch_));
  const pixel_t *edgeptr = (const pixel_t *)(edgep8+(ymin*edge_pitch_));
  pixel_t *dstp = (pixel_t *)(dstp8+(ymin*dst_pitch_));

  const int32_t src_pitch = src_pitch_/sizeof(pixel_t);
  const int32_t edge_pitch = edge_pitch_/sizeof(pixel_t);
  const int32_t dst_pitch = dst_pitch_/sizeof(pixel_t);

  const int wmod8 = (width >> 3) << 3;
  const int lastx = ((width&7)!=0) ? wmod8 : ((wmod8>8) ? wmod8-8:0);
  const int beforelastx = (lastx>8) ? lastx-8:0;

  const int32_t c = width-1;
  const bool width_m8 = (width>8);
  const int width_m16 = (width>16) ? ((int)width)-16:0;
  const int width_left8 = (int)width-lastx;

  const int32_t x_limit_min[8] = {0*SMAG,-1*SMAG,-2*SMAG,-3*SMAG,-4*SMAG,-5*SMAG,-6*SMAG,-7*SMAG};
  const int32_t x_limit_max[8] = {c*SMAG,(c-1)*SMAG,(c-2)*SMAG,(c-3)*SMAG,(c-4)*SMAG,(c-5)*SMAG,(c-6)*SMAG,(c-7)*SMAG};

  const int32_t pixel_max = (1 << bits_per_sample)-1;

  const int ARITH_BITS = 7;
  const int ARITH_ONE = (1 << ARITH_BITS); // 128
  const int ARITH_ROUNDER = (1 << (ARITH_BITS - 1)); // 64

  // depth is 8 bits, scale up to always have 30 bit result
  // bits_per_sample  diff of two uint_16   depth bitdepth   result bitdepth
  //                                        mul'd depth bd   max safe result bd
  //        16               17                    8            17+8=25
  //                                               13           17+13=30
  //        14               15                    8            15+8=23
  //                                               15           15+15=30
  //        12               13                    8            13+8=21
  //                                               17           13+17=30
  //        10               11                    8            11+8=19
  //                                               19           11+19=30
  //         8                9                    8             9+8=17  (like at 8 bit pixels, but there we shift the pixels by 7 instead of depthV )
  //                    diff shl7: 16 bits         8            16+8=24

  // good for 8 bit
  depth <<= (21-bits_per_sample);
  depthV <<= (21-bits_per_sample);

  for (int32_t y=ymin; y<ymax; y++)
  {
    const int32_t y_limit_min = -y*ARITH_ONE;
    const int32_t y_limit_max = (height-1-y)*ARITH_ONE -1;
    const int32_t edg_pitchp = (y!=0) ? -edge_pitch:0;
    const int32_t edg_pitchn = (y!=(height-1)) ? edge_pitch:0;

    const pixel_t *edgprev_ptr=edgeptr,*edgnext_ptr=edgeptr;
    pixel_t *dst=dstp;

    edgprev_ptr += edg_pitchp;
    edgnext_ptr += edg_pitchn;

    int32_t edge_right[8],edge_left[8];
	
	if (width_m8)
	{
		for (uint8_t i=1; i<8; i++)
		{
			edge_left[i]=edgeptr[i-1];
			edge_right[i]=edgeptr[i+1];
		}
		edge_left[0]=edge_left[1];
		edge_right[0]=edgeptr[1];
	}
	else
	{
		if (width>2)
		{
			for (uint8_t i=1; i<(width-1); i++)
			{
				edge_left[i]=edgeptr[i-1];
				edge_right[i]=edgeptr[i+1];
			}
			edge_left[0]=edge_left[1];
			edge_right[0]=edgeptr[1];
			edge_left[width-1]=edgeptr[width-2];
			edge_right[width-1]=edgeptr[width-1];
		}
		else
		{
			if (width==2)
			{
				edge_left[0]=edgeptr[0];
				edge_right[0]=edgeptr[1];
				edge_left[1]=edgeptr[0];
				edge_right[1]=edgeptr[1];
			}
			else
			{
				edge_left[0]=edgeptr[0];
				edge_right[0]=edgeptr[0];
			}
		}
	}

    int32_t vert[8], horiz[8];
    int32_t horiz_weight[8];
    int32_t vert_weight[8];
    int32_t horiz_offset_x1[8];
    int32_t curr_0[8],curr_1[8];
    int32_t bottom_0[8],bottom_1[8];
    int32_t curr[8],bottom[8];
    int32_t result[8];
    bool b0[8],b3[8];

	for (int x=0; x<width_m16; x+=8)
    {
      for (uint8_t i=0; i<8; i++)
      {
        // depth is -128..127, src is scaled up to give mul result of 30 bits
        // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
        horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
        vert[i]=((edgprev_ptr[x+i]-edgnext_ptr[x+i])*depthV) >> 14; // depthV scaled top-bottom
      }
      // guard vertical offsets
      for (uint8_t i=0; i<8; i++)
        vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

      for (uint8_t i=0; i<8; i++)
      {
        // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
        horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
        vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
        horiz[i] >>= (7-SMAGL); // integer part: the offset itself
        vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
      }

      // horizontal things
      for (uint8_t i=0; i<8; i++)
        horiz[i] += x << SMAGL;

      // guard horizontal offsets min/max
      for (uint8_t i=0; i<8; i++)
        horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

      // mask out out-of-screen offset weights
      for (uint8_t i=0; i<8; i++)
      {
        b3[i] = x_limit_max[i]>(horiz[i]);
        b0[i] = x_limit_min[i]>(horiz[i]);
      }
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
      // keep horizontal weights where out of limit, otherwise zero

      for (uint8_t i=0; i<8; i++)
      {
        // combine vertical and horizontal offset things
        const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
        // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
        // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
		curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
		bottom_0[i] = (int32_t)srcp2[offs];				// next line
		if (horiz_weight[i]!=0)
		{
			curr_1[i] = (int32_t)srcp[offs+1];
			bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
		}
		else
		{
			curr_1[i] = curr_0[i];
			bottom_1[i] = bottom_0[i];
		}
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

        curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
        bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=vert_weight[i],b=ARITH_ONE-a;
        result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // clamp pixel min max
      for (int i=0; i<8; i++)
        result[i] = min(max(result[i],0),pixel_max);

      for (int i=0; i<8; i++)
        dst[x+i]=result[i];

      // preload for next loop
      for (int i=0; i<8; i++)
      {
        edge_left[i]=edgeptr[x+i+8-1];
        edge_right[i]=edgeptr[x+i+8+1];
      }
    }
	
	//Last 8 full raw
	if (width_m8)
    {
      for (uint8_t i=0; i<8; i++)
      {
        // depth is -128..127, src is scaled up to give mul result of 30 bits
        // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
        horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
        vert[i]=((edgprev_ptr[beforelastx+i]-edgnext_ptr[beforelastx+i])*depthV) >> 14; // depthV scaled top-bottom
      }
      // guard vertical offsets
      for (uint8_t i=0; i<8; i++)
        vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

      for (uint8_t i=0; i<8; i++)
      {
        // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
        horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
        vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
        horiz[i] >>= (7-SMAGL); // integer part: the offset itself
        vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
      }

      // horizontal things
      for (uint8_t i=0; i<8; i++)
        horiz[i] += beforelastx << SMAGL;

      // guard horizontal offsets min/max
      for (uint8_t i=0; i<8; i++)
        horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

      // mask out out-of-screen offset weights
      for (uint8_t i=0; i<8; i++)
      {
        b3[i] = x_limit_max[i]>(horiz[i]);
        b0[i] = x_limit_min[i]>(horiz[i]);
      }
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
      for (uint8_t i=0; i<8; i++)
        horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
      // keep horizontal weights where out of limit, otherwise zero

      for (uint8_t i=0; i<8; i++)
      {
        // combine vertical and horizontal offset things
        const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
        // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
        // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
		curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
		bottom_0[i] = (int32_t)srcp2[offs];				// next line
		if (horiz_weight[i]!=0)
		{
			curr_1[i] = (int32_t)srcp[offs+1];
			bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
		}
		else
		{
			curr_1[i] = curr_0[i];
			bottom_1[i] = bottom_0[i];
		}
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

        curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
        bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
      for (int i=0; i<8; i++)
      {
        const int32_t a=vert_weight[i],b=ARITH_ONE-a;
        result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      }

      // clamp pixel min max
      for (int i=0; i<8; i++)
        result[i] = min(max(result[i],0),pixel_max);

      for (int i=0; i<8; i++)
        dst[beforelastx+i]=result[i];

      // preload for last loop
      for (int i=0; i<(width_left8-1); i++)
      {
        edge_left[i]=edgeptr[lastx+i-1];
        edge_right[i]=edgeptr[lastx+i+1];
      }
	  edge_left[width_left8-1]=edgeptr[lastx+width_left8-2];
	  edge_right[width_left8-1]=edgeptr[lastx+width_left8-1];
    }
	

	// Last pixels

    for (uint8_t i=0; i<width_left8; i++)
    {
      // depth is -128..127, src is scaled up to give mul result of 30 bits
      // we are shifting it back by 12 to get a 7-bit fractional integer arithmetic
      horiz[i]=((edge_left[i]-edge_right[i])*depth) >> 14; // depth scaled left-right
      vert[i]=((edgprev_ptr[lastx+i]-edgnext_ptr[lastx+i])*depthV) >> 14; // depthV scaled top-bottom
    }
    // guard vertical offsets
    for (uint8_t i=0; i<width_left8; i++)
      vert[i]=max(min(vert[i],y_limit_max),y_limit_min);

    for (uint8_t i=0; i<width_left8; i++)
    {
      // remainder of the division by 128 (or 32 if it was shifted left by 2 above)
      horiz_weight[i]=(horiz[i] << SMAGL) & 0x7F; // fractional part: for fine weighting
      vert_weight[i]=(vert[i]  << SMAGL) & 0x7F;
      horiz[i] >>= (7-SMAGL); // integer part: the offset itself
      vert[i] >>= (7-SMAGL); // shift by 7 (or 5); division by 128 (or 32)
    }

    // horizontal things
    for (uint8_t i=0; i<width_left8; i++)
      horiz[i] += lastx << SMAGL;

    // guard horizontal offsets min/max
    for (uint8_t i=0; i<width_left8; i++)
      horiz_offset_x1[i]=max(min(x_limit_max[i],horiz[i]),x_limit_min[i]);

    // mask out out-of-screen offset weights
    for (uint8_t i=0; i<width_left8; i++)
    {
      b3[i] = x_limit_max[i]>(horiz[i]);
      b0[i] = x_limit_min[i]>(horiz[i]);
    }
    for (uint8_t i=0; i<width_left8; i++)
      horiz_weight[i] = b3[i] ? horiz_weight[i]:0; // x7 = keep x7 where b3=true (over max)
    for (uint8_t i=0; i<width_left8; i++)
      horiz_weight[i] = (!b0[i]) ? horiz_weight[i]:0; // x0 = x7 where b0=false (below min)
    // keep horizontal weights where out of limit, otherwise zero

    for (uint8_t i=0; i<width_left8; i++)
    {
      // combine vertical and horizontal offset things
      const int32_t offs=vert[i]*src_pitch+horiz_offset_x1[i]+i*SMAG;
      // for 8 bit: _mm_insert_epi16 is split to 00FF (offs) and FF00 (offs)
      // for 16 bit: _mm_insert_epi32 is split to 0000FFFF (offs) and FFFF0000 (offs+1)
	  curr_0[i] = (int32_t)srcp[offs];				// lo FFFF from 
	  bottom_0[i] = (int32_t)srcp2[offs];				// next line
	  if (horiz_weight[i]!=0)
	  {
		curr_1[i] = (int32_t)srcp[offs+1];
		bottom_1[i] = (int32_t)srcp2[offs+1];		// next line
	  }
	  else
	  {
		curr_1[i] = curr_0[i];
		bottom_1[i] = bottom_0[i];
	  }
    }

    // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
    // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
    for (int i=0; i<width_left8; i++)
    {
      const int32_t a=horiz_weight[i],b=ARITH_ONE-a;

      curr[i] = ((curr_0[i]*b+curr_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
      bottom[i] = ((bottom_0[i]*b+bottom_1[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
    }

    // result = result * (1 - vert_weight_x4/128) + x1 * (vert_weight_x4/128)
    for (int i=0; i<width_left8; i++)
    {
      const int32_t a=vert_weight[i],b=ARITH_ONE-a;
      result[i] = ((curr[i]*b+bottom[i]*a)+ARITH_ROUNDER) >> ARITH_BITS;
    }

    // clamp pixel min max
    for (int i=0; i<width_left8; i++)
      result[i] = min(max(result[i],0),pixel_max);

    for (int i=0; i<width_left8; i++)
      dst[lastx+i]=result[i];

	// Finish line
    srcp += src_pitch*SMAG; // 180313
    srcp2 += src_pitch*SMAG;// 180313
    edgeptr += edge_pitch;
    dstp += dst_pitch;
  }
}


// minimum sse4. _mm_mullo_epi32, _mm_insert_epi32, etc...
// warp0: SMAGL is 0, call with warp<0,
// warp2: SMAGL is 2, call with warp called from aWarp4
// uint8_t or uint16_t
template<int SMAGL, bool lessthan16bits>
#if defined(CLANG)
__attribute__((__target__("sse4.1")))
#endif
static void warp_u16_sse41_core(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample)
{
  const uint16_t *srcp = (const uint16_t *)srcp8;
  const uint16_t *srcp2 = (const uint16_t *)(srcp8+src_pitch_);
  const uint16_t *edgeptr = (const uint16_t *)edgep8;
  uint16_t *dstp = (uint16_t *)dstp8;

  const int32_t src_pitch = src_pitch_ >> 1;
  const int32_t edge_pitch = edge_pitch_ >> 1;
  const int32_t dst_pitch = dst_pitch_ >> 1;

  const int SMAG = 1 << SMAGL; // 180313

  const int lastx = ((width-1)>>3)<<3;
  const int last_i = width-1-lastx;

  const __m128i mask_right = _mm_cmpgt_epi16(_mm_setr_epi16(0,1,2,3,4,5,6,7),_mm_set1_epi16(last_i-1));

  const int32_t c=width-1;

  // xlimits: 16 bits
  const __m128i x_limit_min = _mm_setr_epi16(0*SMAG,-1*SMAG,-2*SMAG,-3*SMAG,-4*SMAG,-5*SMAG,-6*SMAG,-7*SMAG);
  const __m128i x_limit_max = _mm_setr_epi16(c*SMAG,(c-1)*SMAG,(c-2)*SMAG,(c-3)*SMAG,(c-4)*SMAG,(c-5)*SMAG,(c-6)*SMAG,(c-7)*SMAG);

  const __m128i pixel_max = _mm_set1_epi16((1 << bits_per_sample)-1);

  const int ARITH_BITS = 7;
  const int ARITH_ONE = (1 << ARITH_BITS); // 128
  const int ARITH_ROUNDER = (1 << (ARITH_BITS - 1)); // 64

  // depth is 8 bits, scale up to always have 30 bit result
  // bits_per_sample  diff of two uint_16   depth bitdepth   result bitdepth
  //                                        mul'd depth bd   max safe result bd
  //        16               17                    8            17+8=25
  //                                               13           17+13=30
  //        14               15                    8            15+8=23
  //                                               15           15+15=30
  //        12               13                    8            13+8=21
  //                                               17           13+17=30
  //        10               11                    8            11+8=19
  //                                               19           11+19=30
  //         8                9                    8             9+8=17  (like at 8 bit pixels, but there we shift the pixels by 7 instead of depthV )
  //                    diff shl7: 16 bits         8            16+8=24

  depth <<= (21-bits_per_sample);
  depthV <<= (21-bits_per_sample);

  const __m128i depth128 = _mm_set1_epi32(depth);
  const __m128i depthV128 = _mm_set1_epi32(depthV);
  const __m128i zero = _mm_setzero_si128();

  for (int32_t y=0; y<height; y++)
  {
    const __m128i y_limit_min = _mm_set1_epi32(-y*ARITH_ONE);
    const __m128i y_limit_max = _mm_set1_epi32((height-1-y)*ARITH_ONE -1);
    const int32_t edg_pitchp = (y!=0) ? -edge_pitch:0;
    const int32_t edg_pitchn = (y!=(height-1)) ? edge_pitch:0;

    const uint16_t *edgprev_ptr=edgeptr,*edgnext_ptr=edgeptr;
    uint16_t *dst = dstp;

    edgprev_ptr += edg_pitchp;
    edgnext_ptr += edg_pitchn;

    // fill leftmost (cannot do -1)
    __m128i edge_left = _mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr)); // edgeptr - 1
    __m128i edge_leftmost = _mm_and_si128(edge_left,_mm_setr_epi16(-1,0,0,0,0,0,0,0)); // 0xFFFF
    edge_left = _mm_or_si128(_mm_slli_si128(edge_left,2),edge_leftmost); // shift 1 words, keep lo word

   // FIX 180318 PF: loadu instead of load.
	__m128i edge_right;

	if (lastx!=0)
	{
		edge_right = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+1));
	}
	else
	{
		edge_right = _mm_srli_si128(_mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr)),2);
		edge_right = _mm_blendv_epi8(edge_right,_mm_set1_epi16(edgeptr[c]),mask_right);
	}

    // 8 pixel at a time (16 bytes, full 128 bit lane)
    // when 32 bit arithmetic needed we have to separate to low and high
    for (int x=0; x<width; x+=8) 
    {
      // FIX 180318 PF: depth instead of depthV in remark.
      // (left-right)*depth  >> 14
      __m128i edge_left_lo = _mm_unpacklo_epi16(edge_left,zero);
      __m128i edge_left_hi = _mm_unpackhi_epi16(edge_left,zero);
      __m128i edge_right_lo = _mm_unpacklo_epi16(edge_right,zero);
      __m128i edge_right_hi = _mm_unpackhi_epi16(edge_right,zero);

      __m128i horiz_lo = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_left_lo,edge_right_lo),depth128),14);
      __m128i horiz_hi = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_left_hi,edge_right_hi),depth128),14);

      // (bottom-top)*depthV  >> 14
      __m128i edge_prev = _mm_load_si128(reinterpret_cast<const __m128i *>(edgprev_ptr+x));
      __m128i edge_next = _mm_load_si128(reinterpret_cast<const __m128i *>(edgnext_ptr+x));
      __m128i edge_prev_lo = _mm_unpacklo_epi16(edge_prev,zero);
      __m128i edge_prev_hi = _mm_unpackhi_epi16(edge_prev,zero);
      __m128i edge_next_lo = _mm_unpacklo_epi16(edge_next,zero);
      __m128i edge_next_hi = _mm_unpackhi_epi16(edge_next,zero);

      __m128i vert_lo = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_prev_lo,edge_next_lo),depthV128),14);
      __m128i vert_hi = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_prev_hi,edge_next_hi),depthV128),14);

      // guard vertical offsets
      vert_lo = _mm_max_epi32(_mm_min_epi32(vert_lo,y_limit_max),y_limit_min);
      vert_hi = _mm_max_epi32(_mm_min_epi32(vert_hi,y_limit_max),y_limit_min);

      // 7-bit fractional part integer arithmetic

      // fractional part: for fine weighting
      const __m128i mask7F_32bit = _mm_set1_epi32(0x7F);
      __m128i horiz_lo_pre = horiz_lo;
      __m128i horiz_hi_pre = horiz_hi;
      __m128i vert_lo_pre = vert_lo;
      __m128i vert_hi_pre = vert_hi;
      if (SMAGL)
	  {
        // shift by 2; multiply by 4
        // FIX 180318 PF: slli instead of srli (when warp2).
        horiz_lo_pre = _mm_slli_epi32(horiz_lo_pre,SMAGL);
        horiz_hi_pre = _mm_slli_epi32(horiz_hi_pre,SMAGL);
        vert_lo_pre = _mm_slli_epi32(vert_lo_pre,SMAGL);
        vert_hi_pre = _mm_slli_epi32(vert_hi_pre,SMAGL);
      }
      __m128i horiz_weight = _mm_packs_epi32(_mm_and_si128(horiz_lo_pre, mask7F_32bit),_mm_and_si128(horiz_hi_pre, mask7F_32bit));
      __m128i vert_weight = _mm_packs_epi32(_mm_and_si128(vert_lo_pre, mask7F_32bit),_mm_and_si128(vert_hi_pre, mask7F_32bit));

      // integer part: the offset itself
      // FIX 180318 PF: No rounding. Same as C.
      horiz_lo = _mm_srai_epi32(horiz_lo,(7-SMAGL));
      horiz_hi = _mm_srai_epi32(horiz_hi,(7-SMAGL));
      __m128i horiz = _mm_packs_epi32(horiz_lo,horiz_hi); // signed 16 bits
      vert_lo = _mm_srai_epi32(vert_lo,7-SMAGL);
      vert_hi = _mm_srai_epi32(vert_hi,7-SMAGL);
      __m128i vert = _mm_packs_epi32(vert_lo,vert_hi);

      // horizontal things
      // add offset
      horiz = _mm_add_epi16(horiz,_mm_set1_epi16(x << SMAGL)); // still 16 bits
                                                         // guard horizontal offsets min/max
      __m128i horiz_offset = _mm_max_epi16(_mm_min_epi16(x_limit_max,horiz),x_limit_min);

      // mask out-of-screen offset weights
      horiz_weight = _mm_and_si128(horiz_weight,_mm_cmpgt_epi16(x_limit_max,horiz)); // mask out over max
      // FIX 180318 PF: change param order in andnot.
      horiz_weight = _mm_andnot_si128(_mm_cmpgt_epi16(x_limit_min,horiz),horiz_weight); // mask out below min

      // combine vertical and horizontal offset
      __m128i srcpitch_and_one = _mm_unpacklo_epi16(_mm_set1_epi16(src_pitch),_mm_set1_epi16(1));
      // const int32_t offs = (vert[i] * src_pitch) + (horiz_offset[i] * 1)     ?? + i; <- i offset later directly
      __m128i offs_lo = _mm_madd_epi16(_mm_unpacklo_epi16(vert,horiz_offset),srcpitch_and_one);
      __m128i offs_hi = _mm_madd_epi16(_mm_unpackhi_epi16(vert,horiz_offset),srcpitch_and_one);

      // read 2x8 pixels
      __m128i curr_01_lo = _mm_undefined_si128();
      __m128i curr_01_hi = _mm_undefined_si128();
      __m128i bottom_01_lo = _mm_undefined_si128();
      __m128i bottom_01_hi = _mm_undefined_si128();
      int offs;
      // lo
      // #0
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);

      // FIX 180318 PF: use *(uint32_t*)& everywhere (8x2 line)!.

      // stuff even and odd pixel pair, see later curr_0 and curr_1, bottom_0 and bottom_1
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+0],0);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+0],0);
      // #1
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+1*SMAG],1);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+1*SMAG],1);
      // #2
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+2*SMAG],2);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+2*SMAG],2);
      // #3
      offs = _mm_cvtsi128_si32(offs_lo);
      // not used anymore // offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+3*SMAG],3);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+3*SMAG],3);
      // high part, source offset is 4-7, target offset is 0-3 again
      // #4
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+4*SMAG],0);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+4*SMAG],0);
      // #5
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+5*SMAG],1);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+5*SMAG],1);
      // #6
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+6*SMAG],2);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+6*SMAG],2);
      // #7
      offs = _mm_cvtsi128_si32(offs_hi);
      // not used anymore // offs_hi = _mm_srli_si128(offs_hi, 4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+7*SMAG],3);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+7*SMAG],3);

      // combine even and odds together
      __m128i mask0000FFFF = _mm_set1_epi32(0xFFFF);
      __m128i curr_0 = _mm_packus_epi32(_mm_and_si128(curr_01_lo,mask0000FFFF),_mm_and_si128(curr_01_hi,mask0000FFFF)); // evens
      __m128i curr_1 = _mm_packus_epi32(_mm_srli_epi32(curr_01_lo,16),_mm_srli_epi32(curr_01_hi,16)); // odds
      __m128i bottom_0 = _mm_packus_epi32(_mm_and_si128(bottom_01_lo,mask0000FFFF),_mm_and_si128(bottom_01_hi,mask0000FFFF)); // evens
      __m128i bottom_1 = _mm_packus_epi32(_mm_srli_epi32(bottom_01_lo,16),_mm_srli_epi32(bottom_01_hi,16)); // odds

      // calculate weighted averages of the four pixel groups
      // each pixel position has one vertical and one horizontal weight (0 to 127)
      __m128i one = _mm_set1_epi16(ARITH_ONE);
      __m128i rounder32bit = _mm_set1_epi32(ARITH_ROUNDER);
      __m128i shifter_to_signed = _mm_set1_epi16(-32768); // to allow signed mul for unsigned 16 bit

      // trick: convert to signed 16 bit (really this is not needed for 10-14 bits)
      if (!lessthan16bits)
      {
        curr_0 = _mm_sub_epi16(curr_0,shifter_to_signed);
        curr_1 = _mm_sub_epi16(curr_1,shifter_to_signed);
        bottom_0 = _mm_sub_epi16(bottom_0,shifter_to_signed);
        bottom_1 = _mm_sub_epi16(bottom_1,shifter_to_signed);
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      __m128i inv_horiz_weight = _mm_sub_epi16(one,horiz_weight);
      
      __m128i curr_lo = _mm_madd_epi16(_mm_unpacklo_epi16(curr_0,curr_1),_mm_unpacklo_epi16(inv_horiz_weight,horiz_weight));
      __m128i curr_hi = _mm_madd_epi16(_mm_unpackhi_epi16(curr_0,curr_1),_mm_unpackhi_epi16(inv_horiz_weight,horiz_weight));
      curr_lo = _mm_srai_epi32(_mm_add_epi32(curr_lo,rounder32bit),ARITH_BITS);
      curr_hi = _mm_srai_epi32(_mm_add_epi32(curr_hi,rounder32bit),ARITH_BITS);
      // back to signed 16 bits
      __m128i curr = _mm_packs_epi32(curr_lo,curr_hi);

      __m128i bottom_lo = _mm_madd_epi16(_mm_unpacklo_epi16(bottom_0,bottom_1),_mm_unpacklo_epi16(inv_horiz_weight,horiz_weight));
      __m128i bottom_hi = _mm_madd_epi16(_mm_unpackhi_epi16(bottom_0,bottom_1),_mm_unpackhi_epi16(inv_horiz_weight,horiz_weight));
      bottom_lo = _mm_srai_epi32(_mm_add_epi32(bottom_lo,rounder32bit),ARITH_BITS);
      bottom_hi = _mm_srai_epi32(_mm_add_epi32(bottom_hi,rounder32bit),ARITH_BITS);
      // back to signed 16 bits
      __m128i bottom = _mm_packs_epi32(bottom_lo,bottom_hi);

      // result = curr * (1 - vert_weight/128) + bottom * (vert_weight/128)
      __m128i inv_vert_weight = _mm_sub_epi16(one,vert_weight);
      __m128i result_lo = _mm_madd_epi16(_mm_unpacklo_epi16(curr,bottom),_mm_unpacklo_epi16(inv_vert_weight,vert_weight));
      __m128i result_hi = _mm_madd_epi16(_mm_unpackhi_epi16(curr,bottom),_mm_unpackhi_epi16(inv_vert_weight,vert_weight));
      result_lo = _mm_srai_epi32(_mm_add_epi32(result_lo,rounder32bit),ARITH_BITS);
      result_hi = _mm_srai_epi32(_mm_add_epi32(result_hi,rounder32bit),ARITH_BITS);

      // combine clamp pixel min max

      // packs clamps -32768..32767 (0..65535 after going back to unsigned)
      __m128i result = _mm_packs_epi32(result_lo,result_hi);
      if (!lessthan16bits)
	  {
        // trick: convert to back to unsigned 16 bit (really this is not needed for 10-14 bits)
        result = _mm_add_epi16(result,shifter_to_signed);
      }
      if (lessthan16bits)
	  {
        // clamp to valid pixel range, not needed for exact 16 bit, since packs has done that
        result = _mm_min_epu16(result,pixel_max);
      }
      
      // for avs+ and 10-16bits pixels we can safely ignore range check, avs+ is guaranteed to have at least 32 bit alignment
      // we need here only align 16
      _mm_store_si128(reinterpret_cast<__m128i *>(dst+x),result);
      // if (x >= wmod8), store less bytes // not needed!

      // preload next 8 pixels
	  // prevent overread
	  if (x<lastx)
	  {
		edge_left = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+x+8-1));

		if ((x+8)<lastx)
		{
			edge_right = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+x+8+1));
		}
		else
		{
			edge_right = _mm_srli_si128(_mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr+lastx)),2);
			edge_right = _mm_blendv_epi8(edge_right,_mm_set1_epi16(edgeptr[c]),mask_right);
		}
	  }
    }

    srcp += src_pitch*SMAG;
    srcp2 += src_pitch*SMAG;
    edgeptr += edge_pitch;
    dstp += dst_pitch;
  }
}


// minimum sse4. _mm_mullo_epi32, _mm_insert_epi32, etc...
// warp0: SMAGL is 0, call with warp<0,
// warp2: SMAGL is 2, call with warp called from aWarp4
// uint8_t or uint16_t
template<int SMAGL,bool lessthan16bits>
#if defined(CLANG)
__attribute__((__target__("sse4.1")))
#endif
static void warp_u16_sse41_core_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample,const int32_t ymin,const int32_t ymax)
{

  const int SMAG = 1 << SMAGL; // 180313

  const uint16_t *srcp = (const uint16_t *)(srcp8+(ymin*SMAG*src_pitch_));
  const uint16_t *srcp2 = (const uint16_t *)(srcp8+((ymin*SMAG+1)*src_pitch_));
  const uint16_t *edgeptr = (const uint16_t *)(edgep8+(ymin*edge_pitch_));
  uint16_t *dstp = (uint16_t *)(dstp8+(ymin*dst_pitch_));

  const int32_t src_pitch = src_pitch_ >> 1;
  const int32_t edge_pitch = edge_pitch_ >> 1;
  const int32_t dst_pitch = dst_pitch_ >> 1;

  const int lastx = ((width-1)>>3)<<3;
  const int last_i = width-1-lastx;

  const __m128i mask_right = _mm_cmpgt_epi16(_mm_setr_epi16(0,1,2,3,4,5,6,7),_mm_set1_epi16(last_i-1));

  const int32_t c=width-1;

  // xlimits: 16 bits
  const __m128i x_limit_min = _mm_setr_epi16(0*SMAG,-1*SMAG,-2*SMAG,-3*SMAG,-4*SMAG,-5*SMAG,-6*SMAG,-7*SMAG);
  const __m128i x_limit_max = _mm_setr_epi16(c*SMAG,(c-1)*SMAG,(c-2)*SMAG,(c-3)*SMAG,(c-4)*SMAG,(c-5)*SMAG,(c-6)*SMAG,(c-7)*SMAG);

  const __m128i pixel_max = _mm_set1_epi16((1 << bits_per_sample)-1);

  const int ARITH_BITS = 7;
  const int ARITH_ONE = (1 << ARITH_BITS); // 128
  const int ARITH_ROUNDER = (1 << (ARITH_BITS - 1)); // 64

  // depth is 8 bits, scale up to always have 30 bit result
  // bits_per_sample  diff of two uint_16   depth bitdepth   result bitdepth
  //                                        mul'd depth bd   max safe result bd
  //        16               17                    8            17+8=25
  //                                               13           17+13=30
  //        14               15                    8            15+8=23
  //                                               15           15+15=30
  //        12               13                    8            13+8=21
  //                                               17           13+17=30
  //        10               11                    8            11+8=19
  //                                               19           11+19=30
  //         8                9                    8             9+8=17  (like at 8 bit pixels, but there we shift the pixels by 7 instead of depthV )
  //                    diff shl7: 16 bits         8            16+8=24

  depth <<= (21-bits_per_sample);
  depthV <<= (21-bits_per_sample);

  const __m128i depth128 = _mm_set1_epi32(depth);
  const __m128i depthV128 = _mm_set1_epi32(depthV);
  const __m128i zero = _mm_setzero_si128();

  for (int32_t y=ymin; y<ymax; y++)
  {
    const __m128i y_limit_min = _mm_set1_epi32(-y*ARITH_ONE);
    const __m128i y_limit_max = _mm_set1_epi32((height-1-y)*ARITH_ONE -1);
    const int32_t edg_pitchp = (y!=0) ? -edge_pitch:0;
    const int32_t edg_pitchn = (y!=(height-1)) ? edge_pitch:0;

    const uint16_t *edgprev_ptr=edgeptr,*edgnext_ptr=edgeptr;
    uint16_t *dst = dstp;

    edgprev_ptr += edg_pitchp;
    edgnext_ptr += edg_pitchn;

    // fill leftmost (cannot do -1)
    __m128i edge_left = _mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr)); // edgeptr - 1
    __m128i edge_leftmost = _mm_and_si128(edge_left,_mm_setr_epi16(-1,0,0,0,0,0,0,0)); // 0xFFFF
    edge_left = _mm_or_si128(_mm_slli_si128(edge_left,2),edge_leftmost); // shift 1 words, keep lo word

   // FIX 180318 PF: loadu instead of load.
	__m128i edge_right;

	if (lastx!=0)
	{
		edge_right = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+1));
	}
	else
	{
		edge_right = _mm_srli_si128(_mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr)),2);
		edge_right = _mm_blendv_epi8(edge_right,_mm_set1_epi16(edgeptr[c]),mask_right);
	}

    // 8 pixel at a time (16 bytes, full 128 bit lane)
    // when 32 bit arithmetic needed we have to separate to low and high
    for (int x=0; x<width; x+=8) 
    {
      // FIX 180318 PF: depth instead of depthV in remark.
      // (left-right)*depth  >> 14
      __m128i edge_left_lo = _mm_unpacklo_epi16(edge_left,zero);
      __m128i edge_left_hi = _mm_unpackhi_epi16(edge_left,zero);
      __m128i edge_right_lo = _mm_unpacklo_epi16(edge_right,zero);
      __m128i edge_right_hi = _mm_unpackhi_epi16(edge_right,zero);

      __m128i horiz_lo = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_left_lo,edge_right_lo),depth128),14);
      __m128i horiz_hi = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_left_hi,edge_right_hi),depth128),14);

      // (bottom-top)*depthV  >> 14
      __m128i edge_prev = _mm_load_si128(reinterpret_cast<const __m128i *>(edgprev_ptr+x));
      __m128i edge_next = _mm_load_si128(reinterpret_cast<const __m128i *>(edgnext_ptr+x));
      __m128i edge_prev_lo = _mm_unpacklo_epi16(edge_prev,zero);
      __m128i edge_prev_hi = _mm_unpackhi_epi16(edge_prev,zero);
      __m128i edge_next_lo = _mm_unpacklo_epi16(edge_next,zero);
      __m128i edge_next_hi = _mm_unpackhi_epi16(edge_next,zero);

      __m128i vert_lo = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_prev_lo,edge_next_lo),depthV128),14);
      __m128i vert_hi = _mm_srai_epi32(_mm_mullo_epi32(_mm_sub_epi32(edge_prev_hi,edge_next_hi),depthV128),14);

      // guard vertical offsets
      vert_lo = _mm_max_epi32(_mm_min_epi32(vert_lo,y_limit_max),y_limit_min);
      vert_hi = _mm_max_epi32(_mm_min_epi32(vert_hi,y_limit_max),y_limit_min);

      // 7-bit fractional part integer arithmetic

      // fractional part: for fine weighting
      const __m128i mask7F_32bit = _mm_set1_epi32(0x7F);
      __m128i horiz_lo_pre = horiz_lo;
      __m128i horiz_hi_pre = horiz_hi;
      __m128i vert_lo_pre = vert_lo;
      __m128i vert_hi_pre = vert_hi;
      if (SMAGL)
	  {
        // shift by 2; multiply by 4
        // FIX 180318 PF: slli instead of srli (when warp2).
        horiz_lo_pre = _mm_slli_epi32(horiz_lo_pre,SMAGL);
        horiz_hi_pre = _mm_slli_epi32(horiz_hi_pre,SMAGL);
        vert_lo_pre = _mm_slli_epi32(vert_lo_pre,SMAGL);
        vert_hi_pre = _mm_slli_epi32(vert_hi_pre,SMAGL);
      }
      __m128i horiz_weight = _mm_packs_epi32(_mm_and_si128(horiz_lo_pre, mask7F_32bit),_mm_and_si128(horiz_hi_pre, mask7F_32bit));
      __m128i vert_weight = _mm_packs_epi32(_mm_and_si128(vert_lo_pre, mask7F_32bit),_mm_and_si128(vert_hi_pre, mask7F_32bit));

      // integer part: the offset itself
      // FIX 180318 PF: No rounding. Same as C.
      horiz_lo = _mm_srai_epi32(horiz_lo,(7-SMAGL));
      horiz_hi = _mm_srai_epi32(horiz_hi,(7-SMAGL));
      __m128i horiz = _mm_packs_epi32(horiz_lo,horiz_hi); // signed 16 bits
      vert_lo = _mm_srai_epi32(vert_lo,7-SMAGL);
      vert_hi = _mm_srai_epi32(vert_hi,7-SMAGL);
      __m128i vert = _mm_packs_epi32(vert_lo,vert_hi);

      // horizontal things
      // add offset
      horiz = _mm_add_epi16(horiz,_mm_set1_epi16(x << SMAGL)); // still 16 bits
                                                         // guard horizontal offsets min/max
      __m128i horiz_offset = _mm_max_epi16(_mm_min_epi16(x_limit_max,horiz),x_limit_min);

      // mask out-of-screen offset weights
      horiz_weight = _mm_and_si128(horiz_weight,_mm_cmpgt_epi16(x_limit_max,horiz)); // mask out over max
      // FIX 180318 PF: change param order in andnot.
      horiz_weight = _mm_andnot_si128(_mm_cmpgt_epi16(x_limit_min,horiz),horiz_weight); // mask out below min

      // combine vertical and horizontal offset
      __m128i srcpitch_and_one = _mm_unpacklo_epi16(_mm_set1_epi16(src_pitch),_mm_set1_epi16(1));
      // const int32_t offs = (vert[i] * src_pitch) + (horiz_offset[i] * 1)     ?? + i; <- i offset later directly
      __m128i offs_lo = _mm_madd_epi16(_mm_unpacklo_epi16(vert,horiz_offset),srcpitch_and_one);
      __m128i offs_hi = _mm_madd_epi16(_mm_unpackhi_epi16(vert,horiz_offset),srcpitch_and_one);

      // read 2x8 pixels
      __m128i curr_01_lo = _mm_undefined_si128();
      __m128i curr_01_hi = _mm_undefined_si128();
      __m128i bottom_01_lo = _mm_undefined_si128();
      __m128i bottom_01_hi = _mm_undefined_si128();
      int offs;
      // lo
      // #0
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);

      // FIX 180318 PF: use *(uint32_t*)& everywhere (8x2 line)!.

      // stuff even and odd pixel pair, see later curr_0 and curr_1, bottom_0 and bottom_1
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+0],0);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+0],0);
      // #1
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+1*SMAG],1);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+1*SMAG],1);
      // #2
      offs = _mm_cvtsi128_si32(offs_lo);
      offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+2*SMAG],2);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+2*SMAG],2);
      // #3
      offs = _mm_cvtsi128_si32(offs_lo);
      // not used anymore // offs_lo = _mm_srli_si128(offs_lo,4);
      curr_01_lo = _mm_insert_epi32(curr_01_lo,*(uint32_t *)&srcp[offs+3*SMAG],3);
      bottom_01_lo = _mm_insert_epi32(bottom_01_lo,*(uint32_t *)&srcp2[offs+3*SMAG],3);
      // high part, source offset is 4-7, target offset is 0-3 again
      // #4
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+4*SMAG],0);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+4*SMAG],0);
      // #5
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+5*SMAG],1);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+5*SMAG],1);
      // #6
      offs = _mm_cvtsi128_si32(offs_hi);
      offs_hi = _mm_srli_si128(offs_hi,4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+6*SMAG],2);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+6*SMAG],2);
      // #7
      offs = _mm_cvtsi128_si32(offs_hi);
      // not used anymore // offs_hi = _mm_srli_si128(offs_hi, 4);
      curr_01_hi = _mm_insert_epi32(curr_01_hi,*(uint32_t *)&srcp[offs+7*SMAG],3);
      bottom_01_hi = _mm_insert_epi32(bottom_01_hi,*(uint32_t *)&srcp2[offs+7*SMAG],3);

      // combine even and odds together
      __m128i mask0000FFFF = _mm_set1_epi32(0xFFFF);
      __m128i curr_0 = _mm_packus_epi32(_mm_and_si128(curr_01_lo,mask0000FFFF),_mm_and_si128(curr_01_hi,mask0000FFFF)); // evens
      __m128i curr_1 = _mm_packus_epi32(_mm_srli_epi32(curr_01_lo,16),_mm_srli_epi32(curr_01_hi,16)); // odds
      __m128i bottom_0 = _mm_packus_epi32(_mm_and_si128(bottom_01_lo,mask0000FFFF),_mm_and_si128(bottom_01_hi,mask0000FFFF)); // evens
      __m128i bottom_1 = _mm_packus_epi32(_mm_srli_epi32(bottom_01_lo,16),_mm_srli_epi32(bottom_01_hi,16)); // odds

      // calculate weighted averages of the four pixel groups
      // each pixel position has one vertical and one horizontal weight (0 to 127)
      __m128i one = _mm_set1_epi16(ARITH_ONE);
      __m128i rounder32bit = _mm_set1_epi32(ARITH_ROUNDER);
      __m128i shifter_to_signed = _mm_set1_epi16(-32768); // to allow signed mul for unsigned 16 bit

      // trick: convert to signed 16 bit (really this is not needed for 10-14 bits)
      if (!lessthan16bits)
      {
        curr_0 = _mm_sub_epi16(curr_0,shifter_to_signed);
        curr_1 = _mm_sub_epi16(curr_1,shifter_to_signed);
        bottom_0 = _mm_sub_epi16(bottom_0,shifter_to_signed);
        bottom_1 = _mm_sub_epi16(bottom_1,shifter_to_signed);
      }

      // curr = curr_0 * (1 - x0/128) + curr_1 * (x0/128)
      // bottom = bottom_0 * (1 - x0/128) + bottom_1 * (x0/128)
      __m128i inv_horiz_weight = _mm_sub_epi16(one,horiz_weight);
      
      __m128i curr_lo = _mm_madd_epi16(_mm_unpacklo_epi16(curr_0,curr_1),_mm_unpacklo_epi16(inv_horiz_weight,horiz_weight));
      __m128i curr_hi = _mm_madd_epi16(_mm_unpackhi_epi16(curr_0,curr_1),_mm_unpackhi_epi16(inv_horiz_weight,horiz_weight));
      curr_lo = _mm_srai_epi32(_mm_add_epi32(curr_lo,rounder32bit),ARITH_BITS);
      curr_hi = _mm_srai_epi32(_mm_add_epi32(curr_hi,rounder32bit),ARITH_BITS);
      // back to signed 16 bits
      __m128i curr = _mm_packs_epi32(curr_lo,curr_hi);

      __m128i bottom_lo = _mm_madd_epi16(_mm_unpacklo_epi16(bottom_0,bottom_1),_mm_unpacklo_epi16(inv_horiz_weight,horiz_weight));
      __m128i bottom_hi = _mm_madd_epi16(_mm_unpackhi_epi16(bottom_0,bottom_1),_mm_unpackhi_epi16(inv_horiz_weight,horiz_weight));
      bottom_lo = _mm_srai_epi32(_mm_add_epi32(bottom_lo,rounder32bit),ARITH_BITS);
      bottom_hi = _mm_srai_epi32(_mm_add_epi32(bottom_hi,rounder32bit),ARITH_BITS);
      // back to signed 16 bits
      __m128i bottom = _mm_packs_epi32(bottom_lo,bottom_hi);

      // result = curr * (1 - vert_weight/128) + bottom * (vert_weight/128)
      __m128i inv_vert_weight = _mm_sub_epi16(one,vert_weight);
      __m128i result_lo = _mm_madd_epi16(_mm_unpacklo_epi16(curr,bottom),_mm_unpacklo_epi16(inv_vert_weight,vert_weight));
      __m128i result_hi = _mm_madd_epi16(_mm_unpackhi_epi16(curr,bottom),_mm_unpackhi_epi16(inv_vert_weight,vert_weight));
      result_lo = _mm_srai_epi32(_mm_add_epi32(result_lo,rounder32bit),ARITH_BITS);
      result_hi = _mm_srai_epi32(_mm_add_epi32(result_hi,rounder32bit),ARITH_BITS);

      // combine clamp pixel min max

      // packs clamps -32768..32767 (0..65535 after going back to unsigned)
      __m128i result = _mm_packs_epi32(result_lo,result_hi);
      if (!lessthan16bits)
	  {
        // trick: convert to back to unsigned 16 bit (really this is not needed for 10-14 bits)
        result = _mm_add_epi16(result,shifter_to_signed);
      }
      if (lessthan16bits)
	  {
        // clamp to valid pixel range, not needed for exact 16 bit, since packs has done that
        result = _mm_min_epu16(result,pixel_max);
      }
      
      // for avs+ and 10-16bits pixels we can safely ignore range check, avs+ is guaranteed to have at least 32 bit alignment
      // we need here only align 16
      _mm_store_si128(reinterpret_cast<__m128i *>(dst+x),result);
      // if (x >= wmod8), store less bytes // not needed!

      // preload next 8 pixels
	  // prevent overread
	  if (x<lastx)
	  {
		edge_left = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+x+8-1));

		if ((x+8)<lastx)
		{
			edge_right = _mm_loadu_si128(reinterpret_cast<const __m128i *>(edgeptr+x+8+1));
		}
		else
		{
			edge_right = _mm_srli_si128(_mm_load_si128(reinterpret_cast<const __m128i *>(edgeptr+lastx)),2);
			edge_right = _mm_blendv_epi8(edge_right,_mm_set1_epi16(edgeptr[c]),mask_right);
		}
	  }
    }

    srcp += src_pitch*SMAG;
    srcp2 += src_pitch*SMAG;
    edgeptr += edge_pitch;
    dstp += dst_pitch;
  }
}


// this has to be called
// PF
static void warp0_u16(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample)
{
  if (aWarpSharp_Enable_SSE41)
  {
    if (bits_per_sample<16)
      warp_u16_sse41_core<0,true>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
    else
      warp_u16_sse41_core<0,false>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
  }
  else
  {
    warp_c<0,uint16_t>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
  }
}

// PF180313
static void warp2_u16(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample)
{
  if (aWarpSharp_Enable_SSE41)
  {
    if (bits_per_sample<16)
      warp_u16_sse41_core<2,true>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
    else
      warp_u16_sse41_core<2,false>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
  }
  else
  {
    warp_c<2,uint16_t>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample);
  }
}


// this has to be called
// PF
static void warp0_u16_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample,const int32_t ymin,const int32_t ymax)
{
  if (aWarpSharp_Enable_SSE41)
  {
    if (bits_per_sample<16)
      warp_u16_sse41_core_MT<0,true>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,
		ymin,ymax);
    else
      warp_u16_sse41_core_MT<0,false>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,
		ymin,ymax);
  }
  else
  {
    warp_c_MT<0,uint16_t>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,ymin,ymax);
  }
}


// PF180313
static void warp2_u16_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
  const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,int depth,int depthV,
  const uint8_t bits_per_sample,const int32_t ymin,const int32_t ymax)
{
  if (aWarpSharp_Enable_SSE41)
  {
    if (bits_per_sample<16)
      warp_u16_sse41_core_MT<2,true>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,
		ymin,ymax);
    else
      warp_u16_sse41_core_MT<2,false>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,
		ymin,ymax);
  }
  else
  {
    warp_c_MT<2,uint16_t>(srcp8,edgep8,dstp8,src_pitch_,edge_pitch_,dst_pitch_,width,height,depth,depthV,bits_per_sample,
		ymin,ymax);
  }
}


// ***************************************
// SEt's warp, 32 bits float
// ***************************************

// FWARP_TEST_BEGIN
// Rows [ymin,ymax) of the float warp. depth and depthV are in the units of aWarpSharp2 (pixels for a mask difference of
// 1.0 are depth/1.0, the 8 bits code gives diff*depth/256 pixels for a diff in 0..255). SMAGL=2 reads a source four times
// the size of the mask (aWarp4). The displacement is not fixed point here, only limited like the integer code.
template<int SMAGL>
static void warp_32_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
	const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,const int depth,const int depthV,
	const int32_t ymin,const int32_t ymax)
{
	const int32_t src_pitch=src_pitch_/(int32_t)sizeof(float);
	const int32_t edge_pitch=edge_pitch_/(int32_t)sizeof(float);
	const int32_t dst_pitch=dst_pitch_/(int32_t)sizeof(float);
	const float depthHf=(float)depth,depthVf=(float)depthV;
	const float smag=(float)(1 << SMAGL);
	const float xmax=(float)((width-1) << SMAGL);

	for (int32_t y=ymin; y<ymax; y++)
	{
		const float *ec=(const float *)edgep8+(ptrdiff_t)y*edge_pitch;
		const float *eu=(const float *)edgep8+(ptrdiff_t)((y>0) ? (y-1):0)*edge_pitch;
		const float *ed=(const float *)edgep8+(ptrdiff_t)((y<(height-1)) ? (y+1):y)*edge_pitch;
		const float *srow=(const float *)srcp8+(ptrdiff_t)(y << SMAGL)*src_pitch;
		float *dst=(float *)dstp8+(ptrdiff_t)y*dst_pitch;

		for (int32_t x=0; x<width; x++)
		{
			const float left=ec[(x>0) ? (x-1):0];
			const float right=ec[(x<(width-1)) ? (x+1):(width-1)];
			const float hd=(left-right)*depthHf;
			float vd=(eu[x]-ed[x])*depthVf;

			vd=max(min(vd,(float)(height-1-y)-1.0f/128.0f),-(float)y);

			const float hp=((float)x+hd)*smag;
			const float vp=vd*smag;
			int ix;
			float fx;

			if ((hp>=0.0f) && (hp<xmax))
			{
				ix=(int)floor(hp);
				fx=hp-(float)ix;
			}
			else
			{
				ix=(hp<0.0f) ? 0:((width-1) << SMAGL);
				fx=0.0f;
			}

			const int iv=(int)floor(vp);
			const float fy=vp-(float)iv;
			const float *s0=srow+(ptrdiff_t)iv*src_pitch+ix;
			const float *s1=((height << SMAGL)>1) ? (s0+src_pitch):s0;
			const float t=(fx!=0.0f) ? (s0[0]+(s0[1]-s0[0])*fx):s0[0];
			const float b=(fx!=0.0f) ? (s1[0]+(s1[1]-s1[0])*fx):s1[0];

			dst[x]=t+(b-t)*fy;
		}
	}
}
// FWARP_TEST_END

static void Warp0_32_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,const int depth,const int depthV,
	const int32_t ymin,const int32_t ymax)
{
	warp_32_MT<0>(srcp8,edgep8,dstp8,src_pitch,edge_pitch,dst_pitch,width,height,depth,depthV,ymin,ymax);
}

static void Warp0_32(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,const int depth,const int depthV)
{
	warp_32_MT<0>(srcp8,edgep8,dstp8,src_pitch,edge_pitch,dst_pitch,width,height,depth,depthV,0,height);
}


static void Warp2_32_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,const int depth,const int depthV,
	const int32_t ymin,const int32_t ymax)
{
	warp_32_MT<2>(srcp8,edgep8,dstp8,src_pitch,edge_pitch,dst_pitch,width,height,depth,depthV,ymin,ymax);
}

static void Warp2_32(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch,
	const int32_t edge_pitch,const int32_t dst_pitch,const int32_t width,const int32_t height,const int depth,const int depthV)
{
	warp_32_MT<2>(srcp8,edgep8,dstp8,src_pitch,edge_pitch,dst_pitch,width,height,depth,depthV,0,height);
}

// ***************************************
// MarcFD's warp (aWarp wmode=1), 8 to 16 bits and float
// ***************************************

// MARCWARP_TEST_BEGIN
static AVS_FORCEINLINE int64_t floor_div_64(const int64_t x,const int64_t d) { return((x>=0) ? (x/d):(-((-x+d-1)/d))); }

// Rows [ymin,ymax) of the warp of the original aWarpSharp, for samples of 8 to 16 bits. The displacement is taken
// from the mask gradient on the 8 bits scale, in 1/256 pixel (PMULHW then PADDSW of the original): the horizontal one
// from the row above the sample, the vertical one from the rows above and below. depthH/depthV are in its units, which
// are 256 times the ones of aWarpSharp2 (aWarpSharp: depth*blurlevel*128). The first and last rows are copied.
// The original could read outside a row at the edges, here the edge sample is repeated.
template<typename T>
static void MarcWarp_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
	const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,const int depthH,const int depthV,
	const uint8_t bits_per_sample,const int32_t ymin,const int32_t ymax)
{
	const int32_t src_pitch=src_pitch_/(int32_t)sizeof(T);
	const int32_t edge_pitch=edge_pitch_/(int32_t)sizeof(T);
	const int32_t dst_pitch=dst_pitch_/(int32_t)sizeof(T);
	const int32_t wm1=width-1;
	const int64_t den=(int64_t)65536 << (bits_per_sample-8);

	for (int32_t y=ymin; y<ymax; y++)
	{
		const T *src=(const T *)srcp8+(ptrdiff_t)y*src_pitch;
		T *dst=(T *)dstp8+(ptrdiff_t)y*dst_pitch;

		if ((y==0) || (y==(height-1)))
		{
			memcpy(dst,src,(size_t)width*sizeof(T));
			continue;
		}

		const T *eu=(const T *)edgep8+(ptrdiff_t)(y-1)*edge_pitch;
		const T *ed=(const T *)edgep8+(ptrdiff_t)(y+1)*edge_pitch;

		for (int32_t x=0; x<width; x++)
		{
			const int gx=(int)eu[max(0,x-1)]-(int)eu[min(wm1,x+1)];
			const int gy=(int)eu[x]-(int)ed[x];
			const int dx=(int)max((int64_t)-32768,min((int64_t)32767,2*floor_div_64((int64_t)gx*128*depthH,den)));
			int dy=(int)max((int64_t)-32768,min((int64_t)32767,2*floor_div_64((int64_t)gy*128*depthV,den)));

			dy=max(max(-y*256,-16384),min(dy,min((height-1-y)*256-1,16384)));

			const int ix=floor_div(dx,256),iy=floor_div(dy,256);
			int sx=x+ix;
			const int sy=y+iy;
			int fx=dx-ix*256;
			const int fy=dy-iy*256;

			if ((sx<0) || (sx>=wm1))
			{
				sx=max(0,min(sx,wm1));
				fx=0;
			}

			const int sx1=min(sx+1,wm1);
			const T *a=(const T *)srcp8+(ptrdiff_t)min(sy,height-1)*src_pitch;
			const T *b=(const T *)srcp8+(ptrdiff_t)min(sy+1,height-1)*src_pitch;
			const int top=((int)a[sx]*(256-fx)+(int)a[sx1]*fx+128)/256;
			const int bot=((int)b[sx]*(256-fx)+(int)b[sx1]*fx+128)/256;

			dst[x]=(T)((top*(256-fy)+bot*fy+128)/256);
		}
	}
}

// Float samples: the same steps with exact fractions, the mask difference is brought to the 8 bits scale (*255).
static void MarcWarp_32_MT(const unsigned char *srcp8,const unsigned char *edgep8,unsigned char *dstp8,const int32_t src_pitch_,
	const int32_t edge_pitch_,const int32_t dst_pitch_,const int32_t width,const int32_t height,const int depthH,const int depthV,
	const int32_t ymin,const int32_t ymax)
{
	const int32_t src_pitch=src_pitch_/(int32_t)sizeof(float);
	const int32_t edge_pitch=edge_pitch_/(int32_t)sizeof(float);
	const int32_t dst_pitch=dst_pitch_/(int32_t)sizeof(float);
	const int32_t wm1=width-1;
	const float depthHf=(float)depthH,depthVf=(float)depthV;

	for (int32_t y=ymin; y<ymax; y++)
	{
		const float *src=(const float *)srcp8+(ptrdiff_t)y*src_pitch;
		float *dst=(float *)dstp8+(ptrdiff_t)y*dst_pitch;

		if ((y==0) || (y==(height-1)))
		{
			memcpy(dst,src,(size_t)width*sizeof(float));
			continue;
		}

		const float *eu=(const float *)edgep8+(ptrdiff_t)(y-1)*edge_pitch;
		const float *ed=(const float *)edgep8+(ptrdiff_t)(y+1)*edge_pitch;

		for (int32_t x=0; x<width; x++)
		{
			const float gx=eu[max(0,x-1)]-eu[min(wm1,x+1)];
			const float gy=eu[x]-ed[x];
			const float dx=max(-32768.0f,min(32767.0f,gx*255.0f*depthHf/256.0f));
			float dy=max(-32768.0f,min(32767.0f,gy*255.0f*depthVf/256.0f));

			dy=max(max(-(float)y*256.0f,-16384.0f),min(dy,min((float)(height-1-y)*256.0f-1.0f,16384.0f)));

			const float sxf=(float)x+dx/256.0f,syf=(float)y+dy/256.0f;
			int sx=(int)floor(sxf);
			const int sy=(int)floor(syf);
			float fx=sxf-(float)sx;
			const float fy=syf-(float)sy;

			if ((sx<0) || (sx>=wm1))
			{
				sx=max(0,min(sx,wm1));
				fx=0.0f;
			}

			const int sx1=min(sx+1,wm1);
			const float *a=(const float *)srcp8+(ptrdiff_t)min(sy,height-1)*src_pitch;
			const float *b=(const float *)srcp8+(ptrdiff_t)min(sy+1,height-1)*src_pitch;
			const float top=a[sx]+(a[sx1]-a[sx])*fx;
			const float bot=b[sx]+(b[sx1]-b[sx])*fx;

			dst[x]=top+(bot-top)*fy;
		}
	}
}
// MARCWARP_TEST_END


// Warp of the original aWarpSharp of a whole plane (single thread), row_size in bytes. depth and depthV are on the
// scale of aWarpSharp2 (multiplied by 256 here).
static void MarcWarp_Plane(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,const int32_t src_pitch,
	const int32_t edg_pitch,const int32_t dst_pitch,const int32_t dst_row_size,const int32_t dst_height,const int depth,
	const int depthV,const uint8_t pixelsize,const uint8_t bits_per_pixel)
{
	if (pixelsize==1)
		MarcWarp_MT<uint8_t>(psrc,pedg,pdst,src_pitch,edg_pitch,dst_pitch,dst_row_size,dst_height,depth*256,depthV*256,8,0,dst_height);
	else
	{
		if (pixelsize==2)
			MarcWarp_MT<uint16_t>(psrc,pedg,pdst,src_pitch,edg_pitch,dst_pitch,dst_row_size >> 1,dst_height,depth*256,depthV*256,
				bits_per_pixel,0,dst_height);
		else
			MarcWarp_32_MT(psrc,pedg,pdst,src_pitch,edg_pitch,dst_pitch,dst_row_size >> 2,dst_height,depth*256,depthV*256,0,dst_height);
	}
}

static void Warp0_8(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,const int32_t src_pitch,
	const int32_t edg_pitch,const int32_t dst_pitch,const int32_t dst_row_size,const int32_t dst_height,int32_t depthH,
	int32_t depthV)
{
	if ( (!aWarpSharp_Enable_SSE2) || (((reinterpret_cast<uintptr_t>(psrc) |
		reinterpret_cast<uintptr_t>(pedg) | reinterpret_cast<uintptr_t>(pdst)) & 15)!=0) ||
		(((src_pitch | edg_pitch | dst_pitch) & 15)!=0) ||
		(dst_height==1) || (src_pitch>32767) || (src_pitch<-32768) || (dst_row_size>32760) )
	{
		warp_c<0,uint8_t>(psrc,pedg,pdst,src_pitch,
			edg_pitch,dst_pitch,dst_row_size,dst_height,
			depthH,depthV,8);
		return;
	}

	const int32_t i = -((dst_row_size+3)&~3);
	const int32_t c = dst_row_size + i - 1;

	psrc -= i;
	pedg -= i;
	pdst -= i;

	depthH <<= 8;
	depthV <<= 8;

	const short x_limit_min[8] = {(short)i,(short)(i-1),(short)(i-2),(short)(i-3),(short)(i-4),(short)(i-5),(short)(i-6),
		(short)(i-7)};
	const short x_limit_max[8] = {(short)c,(short)(c-1),(short)(c-2),(short)(c-3),(short)(c-4),(short)(c-5),(short)(c-6),
		(short)(c-7)};

  if (aWarpSharp_Enable_AVX)
  {
    for (int32_t y=0; y<dst_height; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp0_8_AVX(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
  else
  {
    for (int32_t y=0; y<dst_height; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp0_8_SSE2(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
}


static void Warp0_8_MT(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,const int32_t src_pitch,
	const int32_t edg_pitch,const int32_t dst_pitch,const int32_t dst_row_size,const int32_t dst_height,int32_t depthH,
	int32_t depthV,const int32_t ymin,const int32_t ymax)
{
	if ( (!aWarpSharp_Enable_SSE2) || (((reinterpret_cast<uintptr_t>(psrc) |
		reinterpret_cast<uintptr_t>(pedg) | reinterpret_cast<uintptr_t>(pdst)) & 15)!=0) ||
		(((src_pitch | edg_pitch | dst_pitch) & 15)!=0) ||
		(src_pitch>32767) || (src_pitch<-32768) || (dst_row_size>32760) )
	{
		warp_c_MT<0,uint8_t>(psrc,pedg,pdst,src_pitch,
			edg_pitch,dst_pitch,dst_row_size,dst_height,
			depthH,depthV,8,ymin,ymax);
		return;
	}

	const int32_t i = -((dst_row_size+3)&~3);
	const int32_t c = dst_row_size + i - 1;

	psrc -= i;
	pedg -= i;
	pdst -= i;

	depthH <<= 8;
	depthV <<= 8;

	const short x_limit_min[8] = {(short)i,(short)(i-1),(short)(i-2),(short)(i-3),(short)(i-4),(short)(i-5),(short)(i-6),
		(short)(i-7)};
	const short x_limit_max[8] = {(short)c,(short)(c-1),(short)(c-2),(short)(c-3),(short)(c-4),(short)(c-5),(short)(c-6),
		(short)(c-7)};

  psrc += src_pitch*ymin;
  pedg += edg_pitch*ymin;
  pdst += dst_pitch*ymin;

  if (aWarpSharp_Enable_AVX)
  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp0_8_AVX(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
  else
  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp0_8_SSE2(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
}


static void Warp2_8(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,const int32_t src_pitch,
	const int32_t edg_pitch,const int32_t dst_pitch,const int32_t dst_row_size,const int32_t dst_height,int32_t depthH,
	int32_t depthV)
{
	if ( (!aWarpSharp_Enable_SSE2) || (((reinterpret_cast<uintptr_t>(psrc) |
		reinterpret_cast<uintptr_t>(pedg) | reinterpret_cast<uintptr_t>(pdst)) & 15)!=0) ||
		(((src_pitch | edg_pitch | dst_pitch) & 15)!=0) ||
		(dst_height==1) || (src_pitch>32767) || (src_pitch<-32768) || (dst_row_size>8184) )
	{
		warp_c<2,uint8_t>(psrc,pedg,pdst,src_pitch,
			edg_pitch,dst_pitch,dst_row_size,dst_height,
			depthH,depthV,8);
		return;
	}

	const int32_t i = -((dst_row_size+3)&~3);
	const int32_t c = dst_row_size + i - 1;
	const int32_t src_pitch4=src_pitch<<2;

	psrc -= (i << 2);
	pedg -= i;
	pdst -= i;

	depthH <<= 8;
	depthV <<= 8;

	const short x_limit_min[8] = {(short)(i<<2),(short)((i-1)<<2),(short)((i-2)<<2),(short)((i-3)<<2),(short)((i-4)<<2),
		(short)((i-5)<<2),(short)((i-6)<<2),(short)((i-7)<<2)};
	const short x_limit_max[8] = {(short)(c<<2),(short)((c-1)<<2),(short)((c-2)<<2),(short)((c-3)<<2),(short)((c-4)<<2),
		(short)((c-5)<<2),(short)((c-6)<<2),(short)((c-7)<<2)};

  if (aWarpSharp_Enable_AVX)
  {
    for (int32_t y=0; y<dst_height; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp2_8_AVX(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch4;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
  else
  {
    for (int32_t y=0; y<dst_height; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp2_8_SSE2(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch4;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
}


static void Warp2_8_MT(const unsigned char *psrc,const unsigned char *pedg,unsigned char *pdst,const int32_t src_pitch,
	const int32_t edg_pitch,const int32_t dst_pitch,const int32_t dst_row_size,const int32_t dst_height,int32_t depthH,
	int32_t depthV,const int32_t ymin,const int32_t ymax)
{
	if ( (!aWarpSharp_Enable_SSE2) || (((reinterpret_cast<uintptr_t>(psrc) |
		reinterpret_cast<uintptr_t>(pedg) | reinterpret_cast<uintptr_t>(pdst)) & 15)!=0) ||
		(((src_pitch | edg_pitch | dst_pitch) & 15)!=0) ||
		(src_pitch>32767) || (src_pitch<-32768) || (dst_row_size>8184) )
	{
		warp_c_MT<2,uint8_t>(psrc,pedg,pdst,src_pitch,
			edg_pitch,dst_pitch,dst_row_size,dst_height,
			depthH,depthV,8,ymin,ymax);
		return;
	}

	const int32_t i = -((dst_row_size+3)&~3);
	const int32_t c = dst_row_size + i - 1;
	const int32_t src_pitch4=src_pitch<<2;

	psrc -= (i << 2);
	pedg -= i;
	pdst -= i;

	depthH <<= 8;
	depthV <<= 8;

	const short x_limit_min[8] = {(short)(i<<2),(short)((i-1)<<2),(short)((i-2)<<2),(short)((i-3)<<2),(short)((i-4)<<2),
		(short)((i-5)<<2),(short)((i-6)<<2),(short)((i-7)<<2)};
	const short x_limit_max[8] = {(short)(c<<2),(short)((c-1)<<2),(short)((c-2)<<2),(short)((c-3)<<2),(short)((c-4)<<2),
		(short)((c-5)<<2),(short)((c-6)<<2),(short)((c-7)<<2)};

  psrc += src_pitch4*ymin;
  pedg += edg_pitch*ymin;
  pdst += dst_pitch*ymin;

  if (aWarpSharp_Enable_AVX)
  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp2_8_AVX(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch4;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
  else
  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t y_limit_min = -y * 0x80;
      int32_t y_limit_max = (dst_height - y) * 0x80 - 0x81;
      int32_t edg_pitchp = -(y ? edg_pitch : 0);
      int32_t edg_pitchn = y != dst_height - 1 ? edg_pitch : 0;

	  JPSDR_Warp2_8_SSE2(psrc,pedg,pdst,src_pitch,edg_pitchp,edg_pitchn,y_limit_min,y_limit_max,
		  x_limit_min,x_limit_max,i,depthH,depthV);

      psrc += src_pitch4;
      pedg += edg_pitch;
      pdst += dst_pitch;
	}
  }
}


// WxH min: 4x1, mul: 4x1
// thresh: 0..FFh
// dummy first and last result columns
static void Sobel_8(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch, const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size, int32_t thresh)
{
  const int32_t i = (dst_row_size + 3) >> 2;
  const int32_t ym2 = src_height-2;

  if (aWarpSharp_Enable_AVX)
  {
	JPSDR_Sobel_8_AVX_a(psrc,pdst,src_pitch,0,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	JPSDR_Sobel_8_AVX_a(psrc,pdst,src_pitch,1,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	for (int32_t y=2; y<ym2; y++)
    {
		JPSDR_Sobel_8_AVX(psrc,pdst,src_pitch,y,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
    }

	JPSDR_Sobel_8_AVX_b(psrc,pdst,src_pitch,ym2,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	JPSDR_Sobel_8_AVX_b(psrc,pdst,src_pitch,ym2+1,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
  }
  else
  {
	JPSDR_Sobel_8_SSE2_a(psrc,pdst,src_pitch,0,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	JPSDR_Sobel_8_SSE2_a(psrc,pdst,src_pitch,1,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	for (int32_t y=2; y<ym2; y++)
    {
		JPSDR_Sobel_8_SSE2(psrc,pdst,src_pitch,y,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
    }

	JPSDR_Sobel_8_SSE2_b(psrc,pdst,src_pitch,ym2,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	JPSDR_Sobel_8_SSE2_b(psrc,pdst,src_pitch,ym2+1,src_height,i,thresh);
	pdst[0] = pdst[1];
	pdst[dst_row_size-1] = pdst[dst_row_size-2];
  }
}


static void Sobel_16(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch, const int32_t dst_pitch,
	const int32_t src_height,int32_t dst_row_size, int32_t thresh,uint8_t bit_pixel)
{
  const int32_t i = (dst_row_size + 3) >> 2;
  const int32_t ym2 = src_height-2;
  uint16_t *dst;

  dst_row_size >>= 1;
  thresh <<= (bit_pixel-8);

  if (aWarpSharp_Enable_AVX)
  {
	dst=(uint16_t *)pdst;
    JPSDR_Sobel_16_AVX_a(psrc,pdst,src_pitch,0,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	dst=(uint16_t *)pdst;
    JPSDR_Sobel_16_AVX_a(psrc,pdst,src_pitch,1,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

    for (int32_t y=2; y<ym2; y++)
    {
		dst=(uint16_t *)pdst;

		JPSDR_Sobel_16_AVX(psrc,pdst,src_pitch,y,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];

		psrc += src_pitch;
		pdst += dst_pitch;
    }

	dst=(uint16_t *)pdst;
    JPSDR_Sobel_16_AVX_b(psrc,pdst,src_pitch,ym2,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

	dst=(uint16_t *)pdst;
    JPSDR_Sobel_16_AVX_b(psrc,pdst,src_pitch,ym2+1,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
  }
  else
  {
    dst=(uint16_t *)pdst;
	JPSDR_Sobel_16_SSE2_a(psrc,pdst,src_pitch,0,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

    dst=(uint16_t *)pdst;
	JPSDR_Sobel_16_SSE2_a(psrc,pdst,src_pitch,1,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

    for (int32_t y=2; y<ym2; y++)
    {
		dst=(uint16_t *)pdst;

		JPSDR_Sobel_16_SSE2(psrc,pdst,src_pitch,y,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];

		psrc += src_pitch;
		pdst += dst_pitch;
    }

    dst=(uint16_t *)pdst;
	JPSDR_Sobel_16_SSE2_b(psrc,pdst,src_pitch,ym2,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
	psrc += src_pitch;
	pdst += dst_pitch;

    dst=(uint16_t *)pdst;
	JPSDR_Sobel_16_SSE2_b(psrc,pdst,src_pitch,ym2+1,src_height,i,thresh);
	dst[0]=dst[1];
	dst[dst_row_size-1]=dst[dst_row_size-2];
  }
}


static void Sobel_8_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch, const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size, int32_t thresh,const int32_t ymin,const int32_t ymax,
	const bool top,const bool bottom)
{
  const int32_t i = (dst_row_size + 3) >> 2;
  const int32_t ymin0 = (top)?ymin+2:ymin;
  const int32_t ymax0 = (bottom)?ymax-2:ymax;

  psrc += src_pitch*ymin;
  pdst += dst_pitch*ymin;

  if (aWarpSharp_Enable_AVX)
  {
    if (top)
	{
		JPSDR_Sobel_8_AVX_a(psrc,pdst,src_pitch,ymin,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		JPSDR_Sobel_8_AVX_a(psrc,pdst,src_pitch,ymin+1,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
	}
    for (int32_t y=ymin0; y<ymax0; y++)
    {
		JPSDR_Sobel_8_AVX(psrc,pdst,src_pitch,y,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
    }
	if (bottom)
	{
		JPSDR_Sobel_8_AVX_b(psrc,pdst,src_pitch,ymax0,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];		
		psrc += src_pitch;
		pdst += dst_pitch;

		JPSDR_Sobel_8_AVX_b(psrc,pdst,src_pitch,ymax0+1,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];		
	}
  }
  else
  {
    if (top)
	{
		JPSDR_Sobel_8_SSE2_a(psrc,pdst,src_pitch,ymin,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;	

		JPSDR_Sobel_8_SSE2_a(psrc,pdst,src_pitch,ymin+1,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;		
	}
    for (int32_t y=ymin0; y<ymax0; y++)
    {
		JPSDR_Sobel_8_SSE2(psrc,pdst,src_pitch,y,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
    }
    if (bottom)
	{
		JPSDR_Sobel_8_SSE2_b(psrc,pdst,src_pitch,ymax0,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		JPSDR_Sobel_8_SSE2_b(psrc,pdst,src_pitch,ymax0+1,src_height,i,thresh);
		pdst[0] = pdst[1];
		pdst[dst_row_size-1] = pdst[dst_row_size-2];
	}
  }
}


static void Sobel_16_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch, const int32_t dst_pitch,
	const int32_t src_height,int32_t dst_row_size, int32_t thresh,uint8_t bit_pixel,const int32_t ymin,const int32_t ymax,
	const bool top,const bool bottom)
{
  const int32_t i = (dst_row_size + 3) >> 2;
  const int32_t ymin0 = (top)?ymin+2:ymin;
  const int32_t ymax0 = (bottom)?ymax-2:ymax;
  uint16_t *dst;

  dst_row_size >>= 1;
  thresh <<= (bit_pixel-8);
  psrc += src_pitch*ymin;
  pdst += dst_pitch*ymin;

  if (aWarpSharp_Enable_AVX)
  {
    if (top)
	{
		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_AVX_a(psrc,pdst,src_pitch,ymin,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_AVX_a(psrc,pdst,src_pitch,ymin+1,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
	}
    for (int32_t y=ymin0; y<ymax0; y++)
    {
		dst=(uint16_t *)pdst;

		JPSDR_Sobel_16_AVX(psrc,pdst,src_pitch,y,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];

		psrc += src_pitch;
		pdst += dst_pitch;
    }
    if (bottom)
	{
		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_AVX_b(psrc,pdst,src_pitch,ymax0,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_AVX_b(psrc,pdst,src_pitch,ymax0+1,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
	}
  }
  else
  {
    if (top)
	{
		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_SSE2_a(psrc,pdst,src_pitch,ymin,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_SSE2_a(psrc,pdst,src_pitch,ymin+1,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;
	}
    for (int32_t y=ymin0; y<ymax0; y++)
    {
		dst=(uint16_t *)pdst;

		JPSDR_Sobel_16_SSE2(psrc,pdst,src_pitch,y,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];

		psrc += src_pitch;
		pdst += dst_pitch;
    }
    if (bottom)
	{
		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_SSE2_b(psrc,pdst,src_pitch,ymax0,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
		psrc += src_pitch;
		pdst += dst_pitch;

		dst=(uint16_t *)pdst;
		JPSDR_Sobel_16_SSE2_b(psrc,pdst,src_pitch,ymax0+1,src_height,i,thresh);
		dst[0]=dst[1];
		dst[dst_row_size-1]=dst[dst_row_size-2];
	}
  }
}


// ***************************************
// 32 bits float (C code)
// ***************************************

// FLOAT_TEST_BEGIN
static AVS_FORCEINLINE float avg_32(const float a,const float b) { return((a+b)*0.5f); }
static AVS_FORCEINLINE float absd_32(const float a,const float b) { return(fabsf(a-b)); }

// Same steps as the SSE2 code (saturating adds), 1.0f is the maximum.
static AVS_FORCEINLINE float Sobel_Pixel_32(const float *u,const float *m,const float *d,const int32_t x,const float thresh)
{
	const float v=absd_32(avg_32(u[x],avg_32(u[x-1],u[x+1])),avg_32(d[x],avg_32(d[x-1],d[x+1])));
	const float h=absd_32(avg_32(m[x-1],avg_32(d[x-1],u[x-1])),avg_32(m[x+1],avg_32(d[x+1],u[x+1])));
	float a=min(v+h,1.0f);

	a=min(a+max(h,v),1.0f);
	a=min(min(a+a,1.0f)+a,1.0f);
	a=min(a+a,1.0f);
	return(min(a,thresh));
}


static void Sobel_32_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size,const int32_t thresh,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=dst_row_size >> 2;
	const float thr=(float)thresh/255.0f;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const float *m=(const float *)(psrc+(ptrdiff_t)y*src_pitch);
		const float *u=(const float *)(psrc+(ptrdiff_t)max(0,y-1)*src_pitch);
		const float *d=(const float *)(psrc+(ptrdiff_t)min(src_height-1,y+1)*src_pitch);
		float *o=(float *)(pdst+(ptrdiff_t)y*dst_pitch);

		if (w<3)
		{
			for(int32_t x=0; x<w; x++) o[x]=m[x];
			continue;
		}
		for(int32_t x=1; x<w-1; x++) o[x]=Sobel_Pixel_32(u,m,d,x,thr);
		o[0]=o[1];
		o[w-1]=o[w-2];
	}
}


static void Sobel_32(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size,const int32_t thresh)
{
	Sobel_32_MT(psrc,pdst,src_pitch,dst_pitch,src_height,dst_row_size,thresh,0,src_height);
}
// FLOAT_TEST_END


// ***************************************
// MarcFD's edge mask (aSobel mask=1)
// ***************************************

// SOBELORIG_TEST_BEGIN
static AVS_FORCEINLINE int32_t avg_n(const int32_t a,const int32_t b) { return((a+b+1)>>1); }
static AVS_FORCEINLINE float avg_n(const float a,const float b) { return((a+b)*0.5f); }
static AVS_FORCEINLINE int32_t absd_n(const int32_t a,const int32_t b) { return(a>b ? a-b:b-a); }
static AVS_FORCEINLINE float absd_n(const float a,const float b) { return(fabsf(a-b)); }

// The sum of the two gradients wraps around like the PADDB of the original: integer & wrap (2^bits-1),
// float minus wrap (256/255) once it reaches it.
static AVS_FORCEINLINE int32_t wrap_n(const int32_t s,const int32_t wrap) { return(s & wrap); }
static AVS_FORCEINLINE float wrap_n(const float s,const float wrap) { return((s>=wrap) ? (s-wrap):s); }

template<typename N>
static AVS_FORCEINLINE N Sobel_Orig_Pixel(const N ul,const N uc,const N ur,const N ml,const N mr,const N dl,const N dc,const N dr,
	const N thresh,const N pmax,const N wrap)
{
	const N top=avg_n(ul,ur),bottom=avg_n(dl,dr);
	const N v=absd_n(avg_n(uc,top),avg_n(dc,bottom));
	const N h=absd_n(avg_n(ml,avg_n(ul,dl)),avg_n(mr,avg_n(top,bottom)));
	const N sum=wrap_n(N(h+v),wrap);
	N e=min(pmax,N(min(pmax,N(sum+sum))+sum));

	e=min(pmax,N(e+absd_n(h,v)));
	e=min(pmax,N(min(pmax,N(e+e))+e));
	return(min(e,thresh));
}


// Every column and row, neighbours clamped at the borders. T: sample type, N: type of the computation.
template<typename T,typename N>
static void Sobel_Orig_Rows(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t w,const N thresh,const N pmax,const N wrap,const int32_t ymin,const int32_t ymax)
{
	for(int32_t y=ymin; y<ymax; y++)
	{
		const T *u=(const T *)(psrc+(ptrdiff_t)max(0,y-1)*src_pitch);
		const T *m=(const T *)(psrc+(ptrdiff_t)y*src_pitch);
		const T *d=(const T *)(psrc+(ptrdiff_t)min(src_height-1,y+1)*src_pitch);
		T *o=(T *)(pdst+(ptrdiff_t)y*dst_pitch);

		for(int32_t x=0; x<w; x++)
		{
			const int32_t l=max(0,x-1),r=min(w-1,x+1);

			o[x]=(T)Sobel_Orig_Pixel<N>((N)u[l],(N)u[x],(N)u[r],(N)m[l],(N)m[r],(N)d[l],(N)d[x],(N)d[r],thresh,pmax,wrap);
		}
	}
}


static void Sobel_Orig_8_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size,const int32_t thresh,const int32_t ymin,const int32_t ymax)
{
	Sobel_Orig_Rows<uint8_t,int32_t>(psrc,pdst,src_pitch,dst_pitch,src_height,dst_row_size,thresh,255,255,ymin,ymax);
}


static void Sobel_Orig_16_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size,const int32_t thresh,const uint8_t bits_per_pixel,const int32_t ymin,
	const int32_t ymax)
{
	const int32_t pmax=(1 << bits_per_pixel)-1;

	Sobel_Orig_Rows<uint16_t,int32_t>(psrc,pdst,src_pitch,dst_pitch,src_height,dst_row_size >> 1,thresh << (bits_per_pixel-8),pmax,
		pmax,ymin,ymax);
}


static void Sobel_Orig_32_MT(const unsigned char *psrc,unsigned char *pdst,const int32_t src_pitch,const int32_t dst_pitch,
	const int32_t src_height,const int32_t dst_row_size,const int32_t thresh,const int32_t ymin,const int32_t ymax)
{
	Sobel_Orig_Rows<float,float>(psrc,pdst,src_pitch,dst_pitch,src_height,dst_row_size >> 2,(float)thresh/255.0f,1.0f,256.0f/255.0f,
		ymin,ymax);
}
// SOBELORIG_TEST_END


// ***************************************
// 32 bits float blur (C code), type 0 (radius 6) and 1 (radius 2)
// ***************************************

// FBLUR_TEST_BEGIN
// Radius 6: centre c, pairs at distance 1..6 (p[k], q[k]).
static AVS_FORCEINLINE float Blur6_32(const float c,const float *p,const float *q)
{
	const float a12=avg_32(avg_32(p[0],q[0]),avg_32(p[1],q[1]));
	const float a34=avg_32(avg_32(p[2],q[2]),avg_32(p[3],q[3]));
	const float a56=avg_32(avg_32(p[4],q[4]),avg_32(p[5],q[5]));
	const float a012=avg_32(c,a12);
	const float a3456=avg_32(a34,a56);

	return(avg_32(a012,avg_32(a012,a3456)));
}

// Radius 2: centre c, pairs at distance 1 (p1,q1) and 2 (p2,q2).
static AVS_FORCEINLINE float Blur2_32(const float c,const float p1,const float q1,const float p2,const float q2)
{
	const float a=avg_32(avg_32(p2,q2),c);

	return(avg_32(avg_32(a,c),avg_32(p1,q1)));
}


// The first six columns take their six neighbours from the right, the last six from the left (as the SSE2 code
// for more than 8 bits). In a row of less than 12 columns the neighbours are clamped to the row, and where the
// index is negative the pair is taken symmetric around the sample.
static AVS_FORCEINLINE float BlurR6_Pixel_32(const float *psrc,const int32_t x,const int32_t width)
{
	float p[6],q[6];

	for(int32_t k=1; k<=6; k++)
	{
		const int32_t i=(x>=(width-6)) ? (x-k):((x<6) ? (x+k):-1);
		int32_t l=i,r=i;

		if (i<0)
		{
			l=x-k;
			r=x+k;
		}
		l=max(0,min(l,width-1));
		r=max(0,min(r,width-1));
		p[k-1]=psrc[l];
		q[k-1]=psrc[r];
	}
	return(Blur6_32(psrc[x],p,q));
}

static AVS_FORCEINLINE float BlurR2_Pixel_32(const float *psrc,const int32_t x,const int32_t width)
{
	const int32_t wm1=width-1;

	return(Blur2_32(psrc[x],psrc[max(0,x-1)],psrc[min(wm1,x+1)],psrc[max(0,x-2)],psrc[min(wm1,x+2)]));
}


// Horizontal step psrc -> ptmp (a copy if process is false), rows [ymin,ymax).
static void BlurR6_32_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=src_row_size >> 2;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const float *s=(const float *)(psrc+(ptrdiff_t)y*src_pitch);
		float *d=(float *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (process)
		{
			for(int32_t x=0; x<w; x++) d[x]=BlurR6_Pixel_32(s,x,w);
		}
		else memcpy(d,s,(size_t)src_row_size);
	}
}


static void BlurR2_32_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=src_row_size >> 2;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const float *s=(const float *)(psrc+(ptrdiff_t)y*src_pitch);
		float *d=(float *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (process)
		{
			for(int32_t x=0; x<w; x++) d[x]=BlurR2_Pixel_32(s,x,w);
		}
		else memcpy(d,s,(size_t)src_row_size);
	}
}


// Vertical step ptmp -> psrc (a copy if process is false), rows [ymin,ymax). The first six rows take their
// neighbours from below, the last six from above (as the SSE2 code for more than 8 bits).
static void BlurR6_32_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=src_row_size >> 2;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const float *rp[6],*rq[6];
		float *d=(float *)(psrc+(ptrdiff_t)y*src_pitch);
		const float *c=(const float *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (!process)
		{
			memcpy(d,c,(size_t)src_row_size);
			continue;
		}
		for(int32_t k=1; k<=6; k++)
		{
			int32_t above=y-k,below=y+k;

			if (y<6) above=below=y+k;
			else
			{
				if (y>=(src_height-6)) above=below=y-k;
			}
			above=max(0,min(above,src_height-1));
			below=max(0,min(below,src_height-1));
			rp[k-1]=(const float *)(ptmp+(ptrdiff_t)above*tmp_pitch);
			rq[k-1]=(const float *)(ptmp+(ptrdiff_t)below*tmp_pitch);
		}
		for(int32_t x=0; x<w; x++)
		{
			float p[6],q[6];

			for(int32_t k=0; k<6; k++)
			{
				p[k]=rp[k][x];
				q[k]=rq[k][x];
			}
			d[x]=Blur6_32(c[x],p,q);
		}
	}
}


static void BlurR2_32_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=src_row_size >> 2;

	for(int32_t y=ymin; y<ymax; y++)
	{
		float *d=(float *)(psrc+(ptrdiff_t)y*src_pitch);
		const float *r2=(const float *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (!process)
		{
			memcpy(d,r2,(size_t)src_row_size);
			continue;
		}

		const int32_t y0=(y>1) ? (y-2):((y>0) ? (y-1):y);
		const int32_t y1=(y>0) ? (y-1):y;
		const int32_t y3=(y<(src_height-1)) ? (y+1):y;
		const int32_t y4=(y<(src_height-2)) ? (y+2):((y<(src_height-1)) ? (y+1):y);
		const float *r0=(const float *)(ptmp+(ptrdiff_t)y0*tmp_pitch);
		const float *r1=(const float *)(ptmp+(ptrdiff_t)y1*tmp_pitch);
		const float *r3=(const float *)(ptmp+(ptrdiff_t)y3*tmp_pitch);
		const float *r4=(const float *)(ptmp+(ptrdiff_t)y4*tmp_pitch);

		for(int32_t x=0; x<w; x++) d[x]=Blur2_32(r2[x],r1[x],r3[x],r0[x],r4[x]);
	}
}


// One pass of the whole plane, in the calling thread.
static void BlurR6_32(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool processH,const bool processV)
{
	BlurR6_32_MT_H(psrc,ptmp,src_pitch,tmp_pitch,src_height,src_row_size,processH,0,src_height);
	BlurR6_32_MT_V(psrc,ptmp,src_pitch,tmp_pitch,src_height,src_row_size,processV,0,src_height);
}


static void BlurR2_32(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,const bool processH,const bool processV)
{
	BlurR2_32_MT_H(psrc,ptmp,src_pitch,tmp_pitch,src_height,src_row_size,processH,0,src_height);
	BlurR2_32_MT_V(psrc,ptmp,src_pitch,tmp_pitch,src_height,src_row_size,processV,0,src_height);
}
// FBLUR_TEST_END


// ***************************************
// MarcFD's blurs (aBlur type 2..4), 8 to 16 bits and float
// ***************************************

// MARCBLUR_TEST_BEGIN
static AVS_FORCEINLINE int32_t div256_n(const int32_t v) { return((v+64)/256); }
static AVS_FORCEINLINE float div256_n(const float v) { return(v/256.0f); }

// Seven taps of the fast blur: q[0] centre, q[k] the tap at distance k.
template<typename N>
static AVS_FORCEINLINE N Marc_Blur7(const N *q)
{
	const N outer=avg_n(avg_n(q[6],q[5]),avg_n(q[4],q[3]));
	const N inner=avg_n(avg_n(q[2],q[1]),q[0]);

	return(avg_n(avg_n(outer,inner),inner));
}


// Type 4 (bm=2 of the original), horizontal step psrc -> ptmp: radius 6, neighbours clamped to the row.
template<typename T,typename N>
static void MarcBlur_H6_MT(const unsigned char *psrc,unsigned char *ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=row_size/(int32_t)sizeof(T);
	const int32_t wm1=w-1;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const T *s=(const T *)(psrc+(ptrdiff_t)y*src_pitch);
		T *d=(T *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (!process)
		{
			memcpy(d,s,(size_t)w*sizeof(T));
			continue;
		}
		for(int32_t x=0; x<w; x++)
		{
			const N a12=avg_n(avg_n((N)s[max(0,x-1)],(N)s[min(wm1,x+1)]),avg_n((N)s[max(0,x-2)],(N)s[min(wm1,x+2)]));
			const N a34=avg_n(avg_n((N)s[max(0,x-3)],(N)s[min(wm1,x+3)]),avg_n((N)s[max(0,x-4)],(N)s[min(wm1,x+4)]));
			const N a56=avg_n(avg_n((N)s[max(0,x-5)],(N)s[min(wm1,x+5)]),avg_n((N)s[max(0,x-6)],(N)s[min(wm1,x+6)]));
			const N a012=avg_n((N)s[x],a12);
			const N a3456=avg_n(a34,a56);

			d[x]=(T)avg_n(a012,avg_n(a012,a3456));
		}
	}
}


// Vertical step ptmp -> psrc. The first six rows take the six rows below, the last six the six above (these win
// in a plane of 7 to 11 rows), the other rows the average of both.
template<typename T,typename N>
static void MarcBlur_V7_MT(unsigned char *psrc,const unsigned char *ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=row_size/(int32_t)sizeof(T);
	const int32_t h=src_height;

	for(int32_t y=ymin; y<ymax; y++)
	{
		if (!process)
		{
			memcpy(psrc+(ptrdiff_t)y*src_pitch,ptmp+(ptrdiff_t)y*tmp_pitch,(size_t)w*sizeof(T));
			continue;
		}
		const int32_t mode=((h>6) && (y>=(h-6))) ? 2:((y<6) ? 0:1);
		const T *up[7],*dn[7];
		T *d=(T *)(psrc+(ptrdiff_t)y*src_pitch);

		for(int32_t i=0; i<=6; i++)
		{
			up[i]=(const T *)(ptmp+(ptrdiff_t)max(0,min(h-1,y-i))*tmp_pitch);
			dn[i]=(const T *)(ptmp+(ptrdiff_t)max(0,min(h-1,y+i))*tmp_pitch);
		}
		for(int32_t x=0; x<w; x++)
		{
			N q[7];

			q[0]=(N)dn[0][x];
			for(int32_t k=1; k<=6; k++)
				q[k]=(mode==0) ? (N)dn[k][x]:((mode==2) ? (N)up[k][x]:avg_n((N)up[k][x],(N)dn[k][x]));
			d[x]=(T)Marc_Blur7<N>(q);
		}
	}
}


// Type 3 (bm=1 of the original), horizontal step psrc -> ptmp: neighbours clamped to the row.
// For all the steps, process=false just copies (the other direction of the passes where only one is done).
template<typename T,typename N>
static void MarcBlur_H2_MT(const unsigned char *psrc,unsigned char *ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=row_size/(int32_t)sizeof(T);
	const int32_t wm1=w-1;

	for(int32_t y=ymin; y<ymax; y++)
	{
		const T *s=(const T *)(psrc+(ptrdiff_t)y*src_pitch);
		T *d=(T *)(ptmp+(ptrdiff_t)y*tmp_pitch);

		if (!process)
		{
			memcpy(d,s,(size_t)w*sizeof(T));
			continue;
		}
		for(int32_t x=0; x<w; x++)
		{
			const N l1=(N)s[max(0,x-1)],r1=(N)s[min(wm1,x+1)];
			const N l2=(N)s[max(0,x-2)],r2=(N)s[min(wm1,x+2)];

			d[x]=(T)avg_n(avg_n((N)s[x],avg_n(l1,r1)),avg_n(l2,r2));
		}
	}
}


// Vertical step ptmp -> psrc, rows 2 to h-3 only (the others stay as they are, like the original). The row below
// the centre is the centre again, the row +2 is read as it is.
template<typename T,typename N>
static void MarcBlur_V2_MT(unsigned char *psrc,const unsigned char *ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t row_size,const bool process,const int32_t ymin,const int32_t ymax)
{
	const int32_t w=row_size/(int32_t)sizeof(T);

	if (!process)
	{
		for(int32_t y=ymin; y<ymax; y++)
			memcpy(psrc+(ptrdiff_t)y*src_pitch,ptmp+(ptrdiff_t)y*tmp_pitch,(size_t)w*sizeof(T));
		return;
	}
	if (src_height<4) return;
	for(int32_t y=max(2,ymin); y<min(src_height-2,ymax); y++)
	{
		const T *a=(const T *)(ptmp+(ptrdiff_t)(y-2)*tmp_pitch);
		const T *b=(const T *)(ptmp+(ptrdiff_t)(y-1)*tmp_pitch);
		const T *c=(const T *)(ptmp+(ptrdiff_t)y*tmp_pitch);
		const T *e=(const T *)(ptmp+(ptrdiff_t)(y+2)*tmp_pitch);
		T *d=(T *)(psrc+(ptrdiff_t)y*src_pitch);

		for(int32_t x=0; x<w; x++)
			d[x]=(T)avg_n(avg_n((N)c[x],avg_n((N)b[x],(N)c[x])),avg_n((N)a[x],(N)e[x]));
	}
}


// Type 2 (bm=0 of the original, HQ), one pass in place, row by row: each row reads the rows above as already blurred,
// so it can't be split between threads. Rows 0, 1, h-2 and h-1 stay. Taps 1 4 10 1 on the rows y-2, y-1, y, y+2,
// then 1 4 6 4 1 across (the edge sample repeated twice), divided by 256.
template<typename T,typename N>
static void MarcBlur_HQ(unsigned char *psrc,const int32_t src_pitch,const int32_t src_height,const int32_t row_size)
{
	const int32_t w=row_size/(int32_t)sizeof(T);

	if ((w<1) || (src_height<5)) return;

	std::vector<N> buf((size_t)w+4);
	N *row=&buf[0]+2;

	for(int32_t y=2; y<(src_height-2); y++)
	{
		const T *a=(const T *)(psrc+(ptrdiff_t)(y-2)*src_pitch);
		const T *b=(const T *)(psrc+(ptrdiff_t)(y-1)*src_pitch);
		T *c=(T *)(psrc+(ptrdiff_t)y*src_pitch);
		const T *e=(const T *)(psrc+(ptrdiff_t)(y+2)*src_pitch);

		for(int32_t x=0; x<w; x++) row[x]=(N)a[x]+4*(N)b[x]+10*(N)c[x]+(N)e[x];
		row[-2]=row[-1]=row[0];
		row[w]=row[w+1]=row[w-1];
		for(int32_t x=0; x<w; x++)
			c[x]=(T)div256_n(N(row[x-2]+4*row[x-1]+6*row[x]+4*row[x+1]+row[x+2]));
	}
}
// Whole plane version of a pass of types 3 and 4 (single thread): both directions, or only one when the flag is false.
template<typename T,typename N>
static void MarcBlur_Plane(unsigned char *psrc,unsigned char *ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t row_size,const int type,const bool processH,const bool processV)
{
	if (type==3)
	{
		MarcBlur_H2_MT<T,N>(psrc,ptmp,src_pitch,tmp_pitch,src_height,row_size,processH,0,src_height);
		MarcBlur_V2_MT<T,N>(psrc,ptmp,src_pitch,tmp_pitch,src_height,row_size,processV,0,src_height);
	}
	else
	{
		MarcBlur_H6_MT<T,N>(psrc,ptmp,src_pitch,tmp_pitch,src_height,row_size,processH,0,src_height);
		MarcBlur_V7_MT<T,N>(psrc,ptmp,src_pitch,tmp_pitch,src_height,row_size,processV,0,src_height);
	}
}
// MARCBLUR_TEST_END


static AVS_FORCEINLINE uint8_t BlurR6_Pixel_8(const uint8_t *psrc,const int32_t x,const int32_t width)
{
    const int32_t wm1=width-1;

    const int32_t a1=avg(psrc[max(0,x-1)],psrc[min(wm1,x+1)]);
    const int32_t a2=avg(psrc[max(0,x-2)],psrc[min(wm1,x+2)]);
    const int32_t a3=avg(psrc[max(0,x-3)],psrc[min(wm1,x+3)]);
    const int32_t a4=avg(psrc[max(0,x-4)],psrc[min(wm1,x+4)]);
    const int32_t a5=avg(psrc[max(0,x-5)],psrc[min(wm1,x+5)]);
    const int32_t a6=avg(psrc[max(0,x-6)],psrc[min(wm1,x+6)]);

    const int32_t b1=avg(avg(a2,a1),psrc[x]);
    const int32_t b2=avg(avg(a6,a5),avg(a4,a3));

    return(static_cast<uint8_t>(avg(avg(b2,b1),b1)));
}

// WxH min: 1x12, mul: 1x1 (write 16x1)
// (6+5+4+3)/16 + (2+1)*3/16 + (0)*6/16
static void BlurR6_8(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool processH,bool processV)
{
  unsigned char *psrc2,*ptmp2;
  const int32_t src_row_size_16 = (src_row_size + 15) >> 4;

  psrc2 = psrc;
  ptmp2 = ptmp;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processH)
  {
	  if (aWarpSharp_Enable_AVX)
	  {
	    for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR6_8_AVX(psrc2,ptmp2,src_row_size,dq0toF);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	else
	{
		const int32_t left=min(6,src_row_size);
		const int32_t src_row_size_16w=max(0,src_row_size-12)>>4;
		const int32_t right=left+(src_row_size_16w<<4);

		for (int32_t y=0; y<src_height; y++)
		{
			for (int32_t x=0; x<left; x++)
				ptmp2[x]=BlurR6_Pixel_8(psrc2,x,src_row_size);

			if (src_row_size_16w>0)
				JPSDR_H_BlurR6_8_SSE2(psrc2+6,ptmp2+6,src_row_size_16w);

			for (int32_t x=right; x<src_row_size; x++)
				ptmp2[x]=BlurR6_Pixel_8(psrc2,x,src_row_size);

			psrc2+=src_pitch;
			ptmp2+=tmp_pitch;
		}
	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

  // Vertical Blur
  // WxH min: 1x12, mul: 1x1 (write 16x1)
  psrc2 = psrc;
  ptmp2 = ptmp;

  if (processV)
  {
    int32_t y;
	const int32_t height_6=src_height-6;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (y=0; y<6; y++)
    {
		JPSDR_V_BlurR6a_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	ptmp2 = ptmp;
    for (; y<height_6; y++)
    {
		JPSDR_V_BlurR6b_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

    for (; y<src_height; y++)
    {
		JPSDR_V_BlurR6c_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	  }
	  else
	  {
    // SSE2 version
    for (y=0; y<6; y++)
    {
		JPSDR_V_BlurR6a_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	ptmp2 = ptmp;
    for (; y<height_6; y++)
    {
		JPSDR_V_BlurR6b_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

    for (; y<src_height; y++)
    {
		JPSDR_V_BlurR6c_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

}


// WxH min: 1x12, mul: 1x1 (write 16x1)
// (6+5+4+3)/16 + (2+1)*3/16 + (0)*6/16
static void BlurR6_16(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool processH,bool processV)
{
  const int32_t src_row_size_16 = (src_row_size + 15) >> 4;
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc;
  ptmp2 = ptmp;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processH)
  {
  		const int32_t offsetw1=src_row_size-16-12,offsetw2=src_row_size-16;
		int32_t src_row_size_16w = (src_row_size-24 + 15) >> 4;
		const bool testw=(24+(src_row_size_16w << 4))>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w--;

	  if (aWarpSharp_Enable_AVX)
	  {
		for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR6a_16_AVX(psrc2,ptmp2);
			JPSDR_H_BlurR6_16_AVX(psrc2+12,ptmp2+12,src_row_size_16w);
			if (testw) JPSDR_H_BlurR6b_16_AVX(psrc2+offsetw1,ptmp2+offsetw1);
			JPSDR_H_BlurR6c_16_AVX(psrc2+offsetw2,ptmp2+offsetw2);

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	  else
	  {
		// SSE2 version
		for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR6a_16_SSE2(psrc2,ptmp2);
			JPSDR_H_BlurR6_16_SSE2(psrc2+12,ptmp2+12,src_row_size_16w);
			if (testw) JPSDR_H_BlurR6b_16_SSE2(psrc2+offsetw1,ptmp2+offsetw1);
			JPSDR_H_BlurR6c_16_SSE2(psrc2+offsetw2,ptmp2+offsetw2);
			
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

  // Vertical Blur
  // WxH min: 1x12, mul: 1x1 (write 16x1)
  psrc2 = psrc;
  ptmp2 = ptmp;

  if (processV)
  {
    int32_t y;
	const int32_t height_6=src_height-6;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (y=0; y<6; y++)
    {
		JPSDR_V_BlurR6a_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	ptmp2 = ptmp;
    for (; y<height_6; y++)
    {
		JPSDR_V_BlurR6b_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

    for (; y<src_height; y++)
    {
		JPSDR_V_BlurR6c_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }
	  }
	  else
	  {
    // SSE2 version
    for (y=0; y<6; y++)
    {
		JPSDR_V_BlurR6a_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	ptmp2 = ptmp;
    for (; y<height_6; y++)
    {
		JPSDR_V_BlurR6b_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

    for (; y<src_height; y++)
    {
		JPSDR_V_BlurR6c_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
		psrc2 += src_pitch;
		ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


static void BlurR6_8_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+ymin*src_pitch;
  ptmp2 = ptmp+ymin*tmp_pitch;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
	  if (aWarpSharp_Enable_AVX)
	  {
	    for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR6_8_AVX(psrc2,ptmp2,src_row_size,dq0toF);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	else
	{
		const int32_t left=min(6,src_row_size);
		const int32_t src_row_size_16w=max(0,src_row_size-12)>>4;
		const int32_t right=left+(src_row_size_16w<<4);

		for (int32_t y=ymin; y<ymax; y++)
		{
			for (int32_t x=0; x<left; x++)
				ptmp2[x]=BlurR6_Pixel_8(psrc2,x,src_row_size);

			if (src_row_size_16w>0)
				JPSDR_H_BlurR6_8_SSE2(psrc2+6,ptmp2+6,src_row_size_16w);

			for (int32_t x=right; x<src_row_size; x++)
				ptmp2[x]=BlurR6_Pixel_8(psrc2,x,src_row_size);

			psrc2+=src_pitch;
			ptmp2+=tmp_pitch;
		}
	}
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


static void BlurR6_16_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+ymin*src_pitch;
  ptmp2 = ptmp+ymin*tmp_pitch;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
  		const int32_t offsetw1=src_row_size-16-12,offsetw2=src_row_size-16;
		int32_t src_row_size_16w = (src_row_size-24 + 15) >> 4;
		const bool testw=(24+(src_row_size_16w << 4))>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w--;

	  if (aWarpSharp_Enable_AVX)
	  {
		for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR6a_16_AVX(psrc2,ptmp2);
			JPSDR_H_BlurR6_16_AVX(psrc2+12,ptmp2+12,src_row_size_16w);
			if (testw) JPSDR_H_BlurR6b_16_AVX(psrc2+offsetw1,ptmp2+offsetw1);
			JPSDR_H_BlurR6c_16_AVX(psrc2+offsetw2,ptmp2+offsetw2);

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	  else
	  {
		// SSE2 version
		for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR6a_16_SSE2(psrc2,ptmp2);
			JPSDR_H_BlurR6_16_SSE2(psrc2+12,ptmp2+12,src_row_size_16w);
			if (testw) JPSDR_H_BlurR6b_16_SSE2(psrc2+offsetw1,ptmp2+offsetw1);
			JPSDR_H_BlurR6c_16_SSE2(psrc2+offsetw2,ptmp2+offsetw2);

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


static void BlurR6_8_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  const int32_t src_row_size_16 = (src_row_size + 15) >> 4;
  unsigned char *psrc2,*ptmp2;
   
  // Vertical Blur
  // WxH min: 1x12, mul: 1x1 (write 16x1)
  psrc2 = psrc+ymin*src_pitch;

  if (process)
  {
    int32_t y;
	const int32_t height_6=src_height-6;

	  if (aWarpSharp_Enable_AVX)
	  {
	if (ymin<6)
	{
		const int32_t ymax0=min(6,ymax);

		ptmp2 = ptmp+ymin*tmp_pitch;

	    for (y=ymin; y<ymax0; y++)
		{
			JPSDR_V_BlurR6a_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	}
	else y=ymin;

	if (ymax>6)
	{
		const int32_t ymax0=min(height_6,ymax);

		ptmp2 = ptmp+(y-6)*tmp_pitch;

		if (y<height_6)
		{
			for (; y<ymax0; y++)
			{
				JPSDR_V_BlurR6b_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}

		if (ymax>height_6)
		{
			for (; y<ymax; y++)
			{
				JPSDR_V_BlurR6c_8_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}
	}
	  }
	  else
	  {
    // SSE2 version
	if (ymin<6)
	{
		const int32_t ymax0=min(6,ymax);

		ptmp2 = ptmp+ymin*tmp_pitch;

	    for (y=ymin; y<ymax0; y++)
		{
			JPSDR_V_BlurR6a_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	}
	else y=ymin;

	if (ymax>6)
	{
		const int32_t ymax0=min(height_6,ymax);

		ptmp2 = ptmp+(y-6)*tmp_pitch;

		if (y<height_6)
		{
			for (; y<ymax0; y++)
			{
				JPSDR_V_BlurR6b_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}

		if (ymax>height_6)
		{
			for (; y<ymax; y++)
			{
				JPSDR_V_BlurR6c_8_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}
	}

	  }
  }
  else
  {
	  ptmp2 = ptmp+ymin*tmp_pitch;

	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

}


static void BlurR6_16_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  const int32_t src_row_size_16 = (src_row_size + 15) >> 4;
  unsigned char *psrc2,*ptmp2;
   
  // Vertical Blur
  // WxH min: 1x12, mul: 1x1 (write 16x1)
  psrc2 = psrc+ymin*src_pitch;

  if (process)
  {
    int32_t y;
	const int32_t height_6=src_height-6;

	  if (aWarpSharp_Enable_AVX)
	  {
	if (ymin<6)
	{
		const int32_t ymax0=min(6,ymax);

		ptmp2 = ptmp+ymin*tmp_pitch;

	    for (y=ymin; y<ymax0; y++)
		{
			JPSDR_V_BlurR6a_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	}
	else y=ymin;

	if (ymax>6)
	{
		const int32_t ymax0=min(height_6,ymax);

		ptmp2 = ptmp+(y-6)*tmp_pitch;

		if (y<height_6)
		{
			for (; y<ymax0; y++)
			{
				JPSDR_V_BlurR6b_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}

		if (ymax>height_6)
		{
			for (; y<ymax; y++)
			{
				JPSDR_V_BlurR6c_16_AVX(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}
	}
	  }
	  else
	  {
    // SSE2 version
	if (ymin<6)
	{
		const int32_t ymax0=min(6,ymax);

		ptmp2 = ptmp+ymin*tmp_pitch;

	    for (y=ymin; y<ymax0; y++)
		{
			JPSDR_V_BlurR6a_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	}
	else y=ymin;

	if (ymax>6)
	{
		const int32_t ymax0=min(height_6,ymax);

		ptmp2 = ptmp+(y-6)*tmp_pitch;

		if (y<height_6)
		{
			for (; y<ymax0; y++)
			{
				JPSDR_V_BlurR6b_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}

		if (ymax>height_6)
		{
			for (; y<ymax; y++)
			{
				JPSDR_V_BlurR6c_16_SSE2(psrc2,ptmp2,tmp_pitch,src_row_size_16);
				psrc2 += src_pitch;
				ptmp2 += tmp_pitch;
			}
		}
	}

	  }
  }
  else
  {
	  ptmp2 = ptmp+ymin*tmp_pitch;

	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_8(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool processH,bool processV)
{
  const int32_t src_row_size_16 = (src_row_size+0xF) & ~0xF;
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc;
  ptmp2 = ptmp;
  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processH)
  {
	  if (aWarpSharp_Enable_AVX)
	  {
	    for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR2_8_AVX(psrc2,ptmp2,src_row_size,dq0toF);

	      psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
		}
	  }
	else
	{
		// SSE2 version
		const int32_t offsetw=src_row_size-16-2;
		int32_t src_row_size_16w = ((src_row_size-4 + 15) >> 4) << 4;
		const bool testw=(4+src_row_size_16w)>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w-=16;
		const int32_t wm1=src_row_size-1,wm2=src_row_size-2,wm3=src_row_size-3,wm4=src_row_size-4;

		for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR2_8_SSE2(psrc2+2,ptmp2+2,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_8_SSE2(psrc2+offsetw,ptmp2+offsetw);

			uint16_t avg,avg1,avg2;

			avg1=(psrc2[0]+psrc2[1]+1) >> 1;
			avg2=(psrc2[0]+psrc2[2]+1) >> 1;
			avg=(avg2+psrc2[0]+1) >> 1;
			avg=(avg+psrc2[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[0]=(unsigned char)avg;

			avg1=(psrc2[0]+psrc2[2]+1) >> 1;
			avg2=(psrc2[0]+psrc2[3]+1) >> 1;
			avg=(avg2+psrc2[1]+1) >> 1;
			avg=(avg+psrc2[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[1]=(unsigned char)avg;

			avg1=(psrc2[wm3]+psrc2[wm1]+1) >> 1;
			avg2=(psrc2[wm4]+psrc2[wm1]+1) >> 1;
			avg=(avg2+psrc2[wm2]+1) >> 1;
			avg=(avg+psrc2[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[wm2]=(unsigned char)avg;

			avg1=(psrc2[wm2]+psrc2[wm1]+1) >> 1;
			avg2=(psrc2[wm3]+psrc2[wm1]+1) >> 1;
			avg=(avg2+psrc2[wm1]+1) >> 1;
			avg=(avg+psrc2[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[wm1]=(unsigned char)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}

	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

  psrc2 = psrc;
  ptmp2 = ptmp;
  // Vertical Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processV)
  {
	const int32_t height_1=src_height-1,height_2=src_height-2;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (int32_t y=0; y<src_height; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_8_AVX(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }
	  }
	  else
	  {
	 // SSE2 version
    for (int32_t y=0; y<src_height; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_8_SSE2(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_16(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool processH,bool processV)
{
  const int32_t src_row_size_16 = (src_row_size+0xF) & ~0xF;
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc;
  ptmp2 = ptmp;
  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processH)
  {
		const int32_t offsetw=src_row_size-16-4;
		int32_t src_row_size_16w = ((src_row_size-8 + 15) >> 4) << 4;
		const bool testw=(8+src_row_size_16w)>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w-=16;
		const int32_t width=src_row_size >> 1;
		const int32_t wm1=width-1,wm2=width-2,wm3=width-3,wm4=width-4;

	  if (aWarpSharp_Enable_AVX)
	  {
		for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR2_16_AVX(psrc2+4,ptmp2+4,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_16_AVX(psrc2+offsetw,ptmp2+offsetw);

			const uint16_t *src=(const uint16_t *)psrc2;
			uint16_t *dst=(uint16_t *)ptmp2;

			uint32_t avg,avg1,avg2;

			avg1=(src[0]+src[1]+1) >> 1;
			avg2=(src[0]+src[2]+1) >> 1;
			avg=(avg2+src[0]+1) >> 1;
			avg=(avg+src[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[0]=(uint16_t)avg;

			avg1=(src[0]+src[2]+1) >> 1;
			avg2=(src[0]+src[3]+1) >> 1;
			avg=(avg2+src[1]+1) >> 1;
			avg=(avg+src[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[1]=(uint16_t)avg;

			avg1=(src[wm3]+src[wm1]+1) >> 1;
			avg2=(src[wm4]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm2]+1) >> 1;
			avg=(avg+src[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm2]=(uint16_t)avg;

			avg1=(src[wm2]+src[wm1]+1) >> 1;
			avg2=(src[wm3]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm1]+1) >> 1;
			avg=(avg+src[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm1]=(uint16_t)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	  else
	  {
		// SSE2 version
		for (int32_t y=0; y<src_height; y++)
		{
			JPSDR_H_BlurR2_16_SSE2(psrc2+4,ptmp2+4,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_16_SSE2(psrc2+offsetw,ptmp2+offsetw);

			const uint16_t *src=(const uint16_t *)psrc2;
			uint16_t *dst=(uint16_t *)ptmp2;

			uint32_t avg,avg1,avg2;

			avg1=(src[0]+src[1]+1) >> 1;
			avg2=(src[0]+src[2]+1) >> 1;
			avg=(avg2+src[0]+1) >> 1;
			avg=(avg+src[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[0]=(uint16_t)avg;

			avg1=(src[0]+src[2]+1) >> 1;
			avg2=(src[0]+src[3]+1) >> 1;
			avg=(avg2+src[1]+1) >> 1;
			avg=(avg+src[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[1]=(uint16_t)avg;

			avg1=(src[wm3]+src[wm1]+1) >> 1;
			avg2=(src[wm4]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm2]+1) >> 1;
			avg=(avg+src[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm2]=(uint16_t)avg;

			avg1=(src[wm2]+src[wm1]+1) >> 1;
			avg2=(src[wm3]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm1]+1) >> 1;
			avg=(avg+src[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm1]=(uint16_t)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }

  psrc2 = psrc;
  ptmp2 = ptmp;
  // Vertical Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (processV)
  {
	const int32_t height_1=src_height-1,height_2=src_height-2;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (int32_t y=0; y<src_height; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_16_AVX(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }
	  }
	  else
	  {
	 // SSE2 version
    for (int32_t y=0; y<src_height; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_16_SSE2(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=0; y<src_height; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_8_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+src_pitch*ymin;
  ptmp2 = ptmp+tmp_pitch*ymin;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
	  if (aWarpSharp_Enable_AVX)
	  {
	    for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR2_8_AVX(psrc2,ptmp2,src_row_size,dq0toF);
			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	else
	{
		// SSE2 version
		const int32_t offsetw=src_row_size-16-2;
		int32_t src_row_size_16w = ((src_row_size-4 + 15) >> 4) << 4;
		const bool testw=(4+src_row_size_16w)>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w-=16;
		const int32_t wm1=src_row_size-1,wm2=src_row_size-2,wm3=src_row_size-3,wm4=src_row_size-4;

		for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR2_8_SSE2(psrc2+2,ptmp2+2,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_8_SSE2(psrc2+offsetw,ptmp2+offsetw);

			uint16_t avg,avg1,avg2;

			avg1=(psrc2[0]+psrc2[1]+1) >> 1;
			avg2=(psrc2[0]+psrc2[2]+1) >> 1;
			avg=(avg2+psrc2[0]+1) >> 1;
			avg=(avg+psrc2[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[0]=(unsigned char)avg;

			avg1=(psrc2[0]+psrc2[2]+1) >> 1;
			avg2=(psrc2[0]+psrc2[3]+1) >> 1;
			avg=(avg2+psrc2[1]+1) >> 1;
			avg=(avg+psrc2[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[1]=(unsigned char)avg;

			avg1=(psrc2[wm3]+psrc2[wm1]+1) >> 1;
			avg2=(psrc2[wm4]+psrc2[wm1]+1) >> 1;
			avg=(avg2+psrc2[wm2]+1) >> 1;
			avg=(avg+psrc2[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[wm2]=(unsigned char)avg;

			avg1=(psrc2[wm2]+psrc2[wm1]+1) >> 1;
			avg2=(psrc2[wm3]+psrc2[wm1]+1) >> 1;
			avg=(avg2+psrc2[wm1]+1) >> 1;
			avg=(avg+psrc2[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			ptmp2[wm1]=(unsigned char)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_16_MT_H(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+src_pitch*ymin;
  ptmp2 = ptmp+tmp_pitch*ymin;

  // Horizontal Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
		const int32_t offsetw=src_row_size-16-4;
		int32_t src_row_size_16w = ((src_row_size-8 + 15) >> 4) << 4;
		const bool testw=(8+src_row_size_16w)>abs(src_pitch)?true:false;
		if (testw) src_row_size_16w-=16;
		const int32_t width=src_row_size >> 1;
		const int32_t wm1=width-1,wm2=width-2,wm3=width-3,wm4=width-4;

	  if (aWarpSharp_Enable_AVX)
	  {
		for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR2_16_AVX(psrc2+4,ptmp2+4,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_16_AVX(psrc2+offsetw,ptmp2+offsetw);

			const uint16_t *src=(const uint16_t *)psrc2;
			uint16_t *dst=(uint16_t *)ptmp2;

			uint32_t avg,avg1,avg2;

			avg1=(src[0]+src[1]+1) >> 1;
			avg2=(src[0]+src[2]+1) >> 1;
			avg=(avg2+src[0]+1) >> 1;
			avg=(avg+src[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[0]=(uint16_t)avg;

			avg1=(src[0]+src[2]+1) >> 1;
			avg2=(src[0]+src[3]+1) >> 1;
			avg=(avg2+src[1]+1) >> 1;
			avg=(avg+src[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[1]=(uint16_t)avg;

			avg1=(src[wm3]+src[wm1]+1) >> 1;
			avg2=(src[wm4]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm2]+1) >> 1;
			avg=(avg+src[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm2]=(uint16_t)avg;

			avg1=(src[wm2]+src[wm1]+1) >> 1;
			avg2=(src[wm3]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm1]+1) >> 1;
			avg=(avg+src[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm1]=(uint16_t)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}
	  }
	  else
	  {
		// SSE2 version
		for (int32_t y=ymin; y<ymax; y++)
		{
			JPSDR_H_BlurR2_16_SSE2(psrc2+4,ptmp2+4,src_row_size_16w);
			if (testw) JPSDR_H_BlurR2a_16_SSE2(psrc2+offsetw,ptmp2+offsetw);

			const uint16_t *src=(const uint16_t *)psrc2;
			uint16_t *dst=(uint16_t *)ptmp2;

			uint32_t avg,avg1,avg2;

			avg1=(src[0]+src[1]+1) >> 1;
			avg2=(src[0]+src[2]+1) >> 1;
			avg=(avg2+src[0]+1) >> 1;
			avg=(avg+src[0]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[0]=(uint16_t)avg;

			avg1=(src[0]+src[2]+1) >> 1;
			avg2=(src[0]+src[3]+1) >> 1;
			avg=(avg2+src[1]+1) >> 1;
			avg=(avg+src[1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[1]=(uint16_t)avg;

			avg1=(src[wm3]+src[wm1]+1) >> 1;
			avg2=(src[wm4]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm2]+1) >> 1;
			avg=(avg+src[wm2]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm2]=(uint16_t)avg;

			avg1=(src[wm2]+src[wm1]+1) >> 1;
			avg2=(src[wm3]+src[wm1]+1) >> 1;
			avg=(avg2+src[wm1]+1) >> 1;
			avg=(avg+src[wm1]+1) >> 1;
			avg=(avg+avg1+1) >> 1;
			dst[wm1]=(uint16_t)avg;

			psrc2 += src_pitch;
			ptmp2 += tmp_pitch;
		}

	  }
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(ptmp2,psrc2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_8_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  const int32_t src_row_size_16 = (src_row_size+0xF) & ~0xF;
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+src_pitch*ymin;
  ptmp2 = ptmp+tmp_pitch*ymin;

  // Vertical Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
	const int32_t height_1=src_height-1,height_2=src_height-2;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_8_AVX(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }
	  }
	  else
	  {
	 // SSE2 version
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_8_SSE2(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


// WxH min: 1x1, mul: 1x1 (write 16x1)
// (2)/8 + (1)*4/8 + (0)*3/8
static void BlurR2_16_MT_V(unsigned char *const psrc,unsigned char *const ptmp,const int32_t src_pitch,const int32_t tmp_pitch,
	 const int32_t src_height,const int32_t src_row_size,bool process,const int32_t ymin,const int32_t ymax)
{
  const int32_t src_row_size_16 = (src_row_size+0xF) & ~0xF;
  unsigned char *psrc2,*ptmp2;

  psrc2 = psrc+src_pitch*ymin;
  ptmp2 = ptmp+tmp_pitch*ymin;

  // Vertical Blur
  // WxH min: 1x1, mul: 1x1 (write 16x1)
  if (process)
  {
	const int32_t height_1=src_height-1,height_2=src_height-2;

	  if (aWarpSharp_Enable_AVX)
	  {
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_16_AVX(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }
	  }
	  else
	  {
	 // SSE2 version
    for (int32_t y=ymin; y<ymax; y++)
    {
      int32_t tmp_pitchp1 = y ? -tmp_pitch : 0;
      int32_t tmp_pitchp2 = y > 1 ? (tmp_pitchp1<<1) : tmp_pitchp1;
      int32_t tmp_pitchn1 = y < height_1 ? tmp_pitch : 0;
      int32_t tmp_pitchn2 = y < height_2 ? (tmp_pitchn1<<1) : tmp_pitchn1;

	  JPSDR_V_BlurR2_16_SSE2(psrc2,ptmp2,src_row_size_16,tmp_pitchp1,tmp_pitchp2,tmp_pitchn1,tmp_pitchn2);

      psrc2 += src_pitch;
      ptmp2 += tmp_pitch;
    }

	  }
  }
  else
  {
	  for (int32_t y=ymin; y<ymax; y++)
	  {
		  memcpy(psrc2,ptmp2,src_row_size);
		  psrc2 += src_pitch;
		  ptmp2 += tmp_pitch;
	  }
  }
}


template<typename pixel_t>
static void GuideChroma_411_c(const pixel_t *py,pixel_t *pu, const int32_t src_pitch_y,const int32_t dst_pitch_uv,
    const int32_t dst_width_uv,const int32_t ymin, const int32_t ymax,bool cplace_mpeg2_flag)
{
    py+=src_pitch_y*ymin;
    pu+=dst_pitch_uv*ymin;

    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
        for (int32_t y=ymin; y<ymax; y++)
        {
            // Left edge
            pu[0]=static_cast<pixel_t>((10*py[0]+3*py[1]+2*py[2]+py[3]+8)>>4);

            for (int32_t x=1; x<dst_width_uv; x++)
            {
                const int32_t x_4=x<<2;

                pu[x]=static_cast<pixel_t>(
                    (py[x_4-3]+2*py[x_4-2]+3*py[x_4-1]
                    +4*py[x_4]+3*py[x_4+1]+2*py[x_4+2]
                    +py[x_4+3]+8)>>4);
            }

            py+=src_pitch_y;
            pu+=dst_pitch_uv;
        }
    }

    // MPEG-1 chroma placement
    else
    {
        for (int32_t y=ymin; y<ymax; y++)
        {
            for (int32_t x=0; x<dst_width_uv; x++)
            {
                const int32_t x_4=x<<2;

                pu[x]=static_cast<pixel_t>(
                    (py[x_4]+py[x_4+1]+py[x_4+2]
                    +py[x_4+3]+2)>>2);
            }

            py+=src_pitch_y;
            pu+=dst_pitch_uv;
        }
    }
}


static bool GuideChroma_8(const unsigned char *py,unsigned char *pu,const int32_t src_pitch_y,const int32_t dst_pitch_uv,
	const int32_t dst_height_uv,const int32_t dst_width_uv,const int32_t subspl_dst_h_l2,
	const int32_t subspl_dst_v_l2,bool cplace_mpeg2_flag)
{
  const int32_t width_uv_8 = -((dst_width_uv + 7) & ~7);
  const int32_t src_pitch_y2=src_pitch_y << 1;

  // 4:2:0
  if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
  {
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=0; y<dst_height_uv; y++)
      {
        int32_t c2 = py[0]+py[src_pitch_y];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x << 1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2]+py[src_pitch_y+x_2];
          c2 = py[x_2+1]+py[src_pitch_y+x_2+1];
          pu[x] = static_cast <unsigned char> ((c0 + (c1<<1) + c2 + 4) >> 3);
        }
        py += src_pitch_y2;
        pu += dst_pitch_uv;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=0; y<dst_height_uv; y++)
	        {
				JPSDR_GuideChroma1_8_AVX(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv;
			}
		}
		else
		{
			// SSE2 version
			for (int32_t y=0; y<dst_height_uv; y++)
			{
				JPSDR_GuideChroma1_8_SSE2(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv;
			}
		}
    }	// MPEG-1

	return(true);
  }

  // 4:2:2
  else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
  {
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=0; y<dst_height_uv; y++)
      {
        int32_t c2 = py[0];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x<<1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2];

          c2 = py[x_2+1];
          pu[x] = static_cast <unsigned char> ((c0 + (c1 << 1) + c2 + 2) >> 2);
        }
        py += src_pitch_y;
        pu += dst_pitch_uv;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=0; y<dst_height_uv; y++)
			{
				JPSDR_GuideChroma2_8_AVX(py,pu,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv;
			}
		}
		else
		{
			// SSE2 version
			for (int32_t y=0; y<dst_height_uv; y++)
			{
				JPSDR_GuideChroma2_8_SSE2(py,pu,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv;
			}
		}
    }	// MPEG-1

	return(true);
  }

  // 4:1:1
  else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
  {
    GuideChroma_411_c<uint8_t>(py,pu,src_pitch_y,
		dst_pitch_uv,dst_width_uv,0,dst_height_uv,
        cplace_mpeg2_flag);

    return(true);
  }

  // 4:4:4
  else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
  {
    for (int32_t y=0; y<dst_height_uv; y++)
    {
		memcpy(pu,py,dst_width_uv);
		pu+=dst_pitch_uv;
		py+=src_pitch_y;
    }

	return(true);
  }

  else return(false);
}


static bool GuideChroma_16(const unsigned char *py_,unsigned char *pu_,const int32_t src_pitch_y,const int32_t dst_pitch_uv,
	const int32_t dst_height_uv,const int32_t dst_width_uv,const int32_t subspl_dst_h_l2,
	const int32_t subspl_dst_v_l2,bool cplace_mpeg2_flag)
{
  const int32_t src_pitch_y2=src_pitch_y >> 1;
  const int32_t dst_pitch_uv2 = dst_pitch_uv >> 1;
  const int32_t dst_width_uv2 = dst_width_uv << 1;
  const uint16_t *py=(const uint16_t *)py_;
  uint16_t *pu=(uint16_t *)pu_;
  const int32_t width_uv_8 = -((dst_width_uv2 + 7) & ~7);

  // 4:2:0
  if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
  {
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=0; y<dst_height_uv; y++)
      {
        int32_t c2 = py[0]+py[src_pitch_y2];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x << 1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2]+py[src_pitch_y2+x_2];
          c2 = py[x_2+1]+py[src_pitch_y2+x_2+1];
          pu[x] = static_cast <uint16_t> ((c0 + (c1<<1) + c2 + 4) >> 3);
        }
        py += src_pitch_y;
        pu += dst_pitch_uv2;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=0; y<dst_height_uv; y++)
	        {
				JPSDR_GuideChroma1_16_AVX(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv2;
			}
		}
		else
		{
	        for (int32_t y=0; y<dst_height_uv; y++)
		    {
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					const int avg1=(py[x_2]+py[x_2+1]+1)>>1;
					const int avg2=(py[src_pitch_y2+x_2]+py[src_pitch_y2+x_2+1]+1)>>1;
					pu[x]= static_cast <uint16_t> ((avg1 + avg2 + 1) >> 1);
				}
		      py += src_pitch_y;
			  pu += dst_pitch_uv2;
			}
		}
    }	// MPEG-1

	return(true);
  }

  // 4:2:2
  else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
  {
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=0; y<dst_height_uv; y++)
      {
        int32_t c2 = py[0];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x<<1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2];

          c2 = py[x_2+1];
          pu[x] = static_cast <uint16_t> ((c0 + (c1 << 1) + c2 + 2) >> 2);
        }
        py += src_pitch_y2;
        pu += dst_pitch_uv2;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=0; y<dst_height_uv; y++)
			{
				JPSDR_GuideChroma2_16_AVX(py,pu,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv2;
			}
		}
		else
		{
	        for (int32_t y=0; y<dst_height_uv; y++)
		    {
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					pu[x] = static_cast <uint16_t> ((py[x_2]+py[x_2+1]+1)>>1);
				}
			py += src_pitch_y2;
			pu += dst_pitch_uv2;
			}
		}
    }	// MPEG-1

	return(true);
  }

  // 4:1:1
  else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
  {
    GuideChroma_411_c<uint16_t>(py,pu,src_pitch_y2,
		dst_pitch_uv2,dst_width_uv,0,dst_height_uv,
        cplace_mpeg2_flag);

    return(true);
  }
 
  // 4:4:4
  else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
  {
    for (int32_t y=0; y<dst_height_uv; y++)
    {
		memcpy(pu,py,dst_width_uv2);
		pu+=dst_pitch_uv2;
		py+=src_pitch_y2;
    }

	return(true);
  }

  else return(false);
}


void GuideChroma_8_MT(const unsigned char *py,unsigned char *pu,const int32_t src_pitch_y,const int32_t dst_pitch_uv,
	const int32_t dst_height_uv,const int32_t dst_width_uv,const int32_t subspl_dst_h_l2,
	const int32_t subspl_dst_v_l2,bool cplace_mpeg2_flag,const int32_t ymin,const int32_t ymax)
{
  const int32_t width_uv_8 = -((dst_width_uv + 7) & ~7);
  const int32_t src_pitch_y2=src_pitch_y << 1;
  
  // 4:2:0
  if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
  {
	  py += src_pitch_y2*ymin;
	  pu += dst_pitch_uv*ymin;
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=ymin; y<ymax; y++)
      {
        int32_t c2 = py[0]+py[src_pitch_y];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x << 1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2]+py[src_pitch_y+x_2];
          c2 = py[x_2+1]+py[src_pitch_y+x_2+1];
          pu[x] = static_cast <unsigned char> ((c0 + (c1<<1) + c2 + 4) >> 3);
        }
        py += src_pitch_y2;
        pu += dst_pitch_uv;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
		    for (int32_t y=ymin; y<ymax; y++)
			{
				JPSDR_GuideChroma1_8_AVX(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv;
			}
		}
		else
		{
	        // SSE2 version
		    for (int32_t y=ymin; y<ymax; y++)
			{
				JPSDR_GuideChroma1_8_SSE2(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv;
			}
		}
    }	// MPEG-1
  }

  // 4:2:2
  else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
  {
	  py += src_pitch_y*ymin;
	  pu += dst_pitch_uv*ymin;

    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=ymin; y<ymax; y++)
      {
        int32_t c2 = py[0];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x<<1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2];

          c2 = py[x_2+1];
          pu[x] = static_cast <unsigned char> ((c0 + (c1 << 1) + c2 + 2) >> 2);
        }
        py += src_pitch_y;
        pu += dst_pitch_uv;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=ymin; y<ymax; y++)
			{
				JPSDR_GuideChroma2_8_AVX(py,pu,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv;
			}
		}
		else
		{
			// SSE2 version
			for (int32_t y=ymin; y<ymax; y++)
			{
				JPSDR_GuideChroma2_8_SSE2(py,pu,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv;
			}
		}
    }	// MPEG-1

  }

  // 4:1:1
  else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
  {
    GuideChroma_411_c<uint8_t>(py,pu,src_pitch_y,
        dst_pitch_uv,dst_width_uv,ymin,ymax,
        cplace_mpeg2_flag);
  }

  // 4:4:4
  else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
  {
	  py += src_pitch_y*ymin;
	  pu += dst_pitch_uv*ymin;

    for (int32_t y=ymin; y<ymax; y++)
    {
		memcpy(pu,py,dst_width_uv);
		pu+=dst_pitch_uv;
		py+=src_pitch_y;
    }
  }

}


void GuideChroma_16_MT(const unsigned char *py_,unsigned char *pu_,const int32_t src_pitch_y,const int32_t dst_pitch_uv,
	const int32_t dst_height_uv,const int32_t dst_width_uv,const int32_t subspl_dst_h_l2,
	const int32_t subspl_dst_v_l2,bool cplace_mpeg2_flag,const int32_t ymin,const int32_t ymax)
{
  const int32_t src_pitch_y2=src_pitch_y >> 1;
  const int32_t dst_pitch_uv2 = dst_pitch_uv >> 1;
  const int32_t dst_width_uv2 = dst_width_uv << 1;
  const uint16_t *py=(const uint16_t *)py_;
  uint16_t *pu=(uint16_t *)pu_;
  const int32_t width_uv_8 = -((dst_width_uv2 + 7) & ~7);
  
  // 4:2:0
  if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
  {
	  py += src_pitch_y*ymin;
	  pu += dst_pitch_uv2*ymin;
    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=ymin; y<ymax; y++)
      {
        int32_t c2 = py[0]+py[src_pitch_y2];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x << 1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2]+py[src_pitch_y2+x_2];

          c2 = py[x_2+1]+py[src_pitch_y2+x_2+1];
          pu[x] = static_cast <uint16_t> ((c0 + (c1<<1) + c2 + 4) >> 3);
        }
        py += src_pitch_y;
        pu += dst_pitch_uv2;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=ymin; y<ymax; y++)
	        {
				JPSDR_GuideChroma1_16_AVX(py,pu,src_pitch_y,width_uv_8);

				py += src_pitch_y;
				pu += dst_pitch_uv2;
			}
		}
		else
		{
			for (int32_t y=ymin; y<ymax; y++)
			{
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					const int avg1=(py[x_2]+py[x_2+1]+1)>>1;
					const int avg2=(py[src_pitch_y2+x_2]+py[src_pitch_y2+x_2+1]+1)>>1;

					pu[x]= static_cast <uint16_t> ((avg1 + avg2 + 1) >> 1);
				}
				py += src_pitch_y;
				pu += dst_pitch_uv2;
			}
		}
    }	// MPEG-1
  }

  // 4:2:2
  else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
  {
	  py += src_pitch_y2*ymin;
	  pu += dst_pitch_uv2*ymin;

    // MPEG-2 chroma placement
    if (cplace_mpeg2_flag)
    {
      for (int32_t y=ymin; y<ymax; y++)
      {
        int32_t c2 = py[0];

        for (int32_t x=0; x<dst_width_uv; x++)
        {
		  const int32_t x_2=x<<1;
          const int32_t c0=c2;
          const int32_t c1=py[x_2];

          c2 = py[x_2+1];
          pu[x] = static_cast <uint16_t> ((c0 + (c1 << 1) + c2 + 2) >> 2);
        }
        py += src_pitch_y2;
        pu += dst_pitch_uv2;
      }
    }

    // MPEG-1
    else
    {
		if (aWarpSharp_Enable_AVX)
		{
			for (int32_t y=ymin; y<ymax; y++)
			{
				JPSDR_GuideChroma2_16_AVX(py,pu,width_uv_8);

				py += src_pitch_y2;
				pu += dst_pitch_uv2;
			}
		}
		else
		{
			for (int32_t y=ymin; y<ymax; y++)
			{
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;

					pu[x] = static_cast <uint16_t> ((py[x_2]+py[x_2+1]+1)>>1);
				}
				py += src_pitch_y2;
				pu += dst_pitch_uv2;
			}
		}
    }	// MPEG-1

  }

  // 4:1:1
  else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
  {
    GuideChroma_411_c<uint16_t>(py,pu,src_pitch_y2,
        dst_pitch_uv2,dst_width_uv,ymin,ymax,
        cplace_mpeg2_flag);
  }

  // 4:4:4
  else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
  {
	  py += src_pitch_y2*ymin;
	  pu += dst_pitch_uv2*ymin;

    for (int32_t y=ymin; y<ymax; y++)
    {
		memcpy(pu,py,dst_width_uv2);
		pu+=dst_pitch_uv2;
		py+=src_pitch_y2;
    }
  }

}


// Float version of GuideChroma_16_MT: same sums, scaled instead of rounded (exact divisions by a power of 2).
// py: luma mask rows, pu: chroma mask rows [ymin,ymax) of the chroma size. dst_width_uv in samples.
static void GuideChroma_32_MT(const unsigned char *py_,unsigned char *pu_,const int32_t src_pitch_y,const int32_t dst_pitch_uv,
	const int32_t dst_height_uv,const int32_t dst_width_uv,const int32_t subspl_dst_h_l2,
	const int32_t subspl_dst_v_l2,bool cplace_mpeg2_flag,const int32_t ymin,const int32_t ymax)
{
	const int32_t src_pitch_y2=src_pitch_y >> 2;
	const int32_t dst_pitch_uv2=dst_pitch_uv >> 2;
	const float *py=(const float *)py_;
	float *pu=(float *)pu_;

	// 4:2:0
	if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
	{
		py+=(ptrdiff_t)src_pitch_y2*2*ymin;
		pu+=(ptrdiff_t)dst_pitch_uv2*ymin;
		for (int32_t y=ymin; y<ymax; y++)
		{
			const float *pb=py+src_pitch_y2;

			if (cplace_mpeg2_flag)
			{
				float c2=py[0]+pb[0];

				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					const float c0=c2;
					const float c1=py[x_2]+pb[x_2];

					c2=py[x_2+1]+pb[x_2+1];
					pu[x]=(c0+c1+c1+c2)/8.0f;
				}
			}
			else
			{
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					const float avg1=(py[x_2]+py[x_2+1])*0.5f;
					const float avg2=(pb[x_2]+pb[x_2+1])*0.5f;

					pu[x]=(avg1+avg2)*0.5f;
				}
			}
			py+=(ptrdiff_t)src_pitch_y2*2;
			pu+=dst_pitch_uv2;
		}
	}
	// 4:2:2
	else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
	{
		py+=(ptrdiff_t)src_pitch_y2*ymin;
		pu+=(ptrdiff_t)dst_pitch_uv2*ymin;
		for (int32_t y=ymin; y<ymax; y++)
		{
			if (cplace_mpeg2_flag)
			{
				float c2=py[0];

				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;
					const float c0=c2;
					const float c1=py[x_2];

					c2=py[x_2+1];
					pu[x]=(c0+c1+c1+c2)/4.0f;
				}
			}
			else
			{
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_2=x << 1;

					pu[x]=(py[x_2]+py[x_2+1])*0.5f;
				}
			}
			py+=src_pitch_y2;
			pu+=dst_pitch_uv2;
		}
	}
	// 4:1:1
	else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
	{
		py+=(ptrdiff_t)src_pitch_y2*ymin;
		pu+=(ptrdiff_t)dst_pitch_uv2*ymin;
		for (int32_t y=ymin; y<ymax; y++)
		{
			if (cplace_mpeg2_flag)
			{
				if (dst_width_uv>0)
					pu[0]=(10.0f*py[0]+3.0f*py[1]+2.0f*py[2]+py[3])/16.0f;
				for (int32_t x=1; x<dst_width_uv; x++)
				{
					const int32_t x_4=x << 2;

					pu[x]=(py[x_4-3]+2.0f*py[x_4-2]+3.0f*py[x_4-1]+4.0f*py[x_4]+3.0f*py[x_4+1]+2.0f*py[x_4+2]+py[x_4+3])/16.0f;
				}
			}
			else
			{
				for (int32_t x=0; x<dst_width_uv; x++)
				{
					const int32_t x_4=x << 2;

					pu[x]=(py[x_4]+py[x_4+1]+py[x_4+2]+py[x_4+3])/4.0f;
				}
			}
			py+=src_pitch_y2;
			pu+=dst_pitch_uv2;
		}
	}
	// 4:4:4
	else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
	{
		py+=(ptrdiff_t)src_pitch_y2*ymin;
		pu+=(ptrdiff_t)dst_pitch_uv2*ymin;
		for (int32_t y=ymin; y<ymax; y++)
		{
			memcpy(pu,py,(size_t)dst_width_uv*sizeof(float));
			pu+=dst_pitch_uv2;
			py+=src_pitch_y2;
		}
	}
}


static bool GuideChroma_Test(const int32_t subspl_dst_h_l2,const int32_t subspl_dst_v_l2)
{
  // 4:2:0
  if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==1))
  {
	return(true);
  }

  // 4:2:2
  else if ((subspl_dst_h_l2==1) && (subspl_dst_v_l2==0))
  {
	return(true);
  }

  // 4:1:1
  else if ((subspl_dst_h_l2==2) && (subspl_dst_v_l2==0))
  {
    return(true);
  }

  // 4:4:4
  else if ((subspl_dst_h_l2==0) && (subspl_dst_v_l2==0))
  {
	return(true);
  }
  else return(false);
}


static void SetPlane(PVideoFrame &dst,const int plane,const uint16_t value, const VideoInfo &dst_vi)
{
  const int dst_pitch = dst->GetPitch(plane);
  unsigned char *pdst = dst->GetWritePtr(plane);
  const int dst_row_size = dst->GetRowSize(plane);
  int height = dst->GetHeight(plane);

  if (dst_pitch == dst_row_size)
    memset(pdst, value, dst_pitch*height);
  else
    for (; height--; pdst += dst_pitch)
      memset(pdst, value, dst_row_size);
}


static void SetPlane_16(PVideoFrame &dst, int plane,const uint16_t value, const VideoInfo &dst_vi)
{
  const int dst_pitch = dst->GetPitch(plane);
  unsigned char *pdst = dst->GetWritePtr(plane);
  const int width = dst->GetRowSize(plane) >> 1;
  int height = dst->GetHeight(plane);

    for (; height--; pdst += dst_pitch)
	{
		uint16_t *p=(uint16_t *)pdst;

		for(uint16_t i=0; i<width; i++)
			*p++=value;
	}
}


static void SetPlane_32(PVideoFrame &dst,const int plane,const float value,const VideoInfo &dst_vi)
{
  const int dst_pitch = dst->GetPitch(plane);
  unsigned char *pdst = dst->GetWritePtr(plane);
  const int width = dst->GetRowSize(plane) >> 2;
  int height = dst->GetHeight(plane);

    for (; height--; pdst += dst_pitch)
	{
		float *p=(float *)pdst;

		for(int i=0; i<width; i++)
			*p++=value;
	}
}


static void CopyPlane(PVideoFrame &src, PVideoFrame &dst, int plane, const VideoInfo &dst_vi)
{
  const int src_pitch = src->GetPitch(plane);
  const int dst_pitch = dst->GetPitch(plane);
  const unsigned char *psrc = src->GetReadPtr(plane);
  unsigned char *pdst = dst->GetWritePtr(plane);
  const int dst_row_size = dst->GetRowSize(plane);
  int height = dst->GetHeight(plane);

  if ((dst_pitch==src_pitch) && (dst_pitch==dst_row_size))
    memcpy(pdst, psrc, dst_pitch*height);
  else
    for (; height--; psrc += src_pitch, pdst += dst_pitch)
      memcpy(pdst, psrc, dst_row_size);
}


static uint8_t CreateMTData(MT_Data_Info_WarpSharp MT_Data[],uint8_t threads_number,uint8_t max_threads,int32_t size_x,int32_t size_y,int UV_w,int UV_h)
{
	int32_t _y_min,_dh;

	if ((max_threads<=1) || (max_threads>threads_number))
	{
		MT_Data[0].top=true;
		MT_Data[0].bottom=true;
		MT_Data[0].src_Y_h_min=0;
		MT_Data[0].dst_Y_h_min=0;
		MT_Data[0].src_Y_h_max=size_y;
		MT_Data[0].dst_Y_h_max=size_y;
		MT_Data[0].src_UV_h_min=0;
		MT_Data[0].dst_UV_h_min=0;
		if (UV_h>0)
		{
			MT_Data[0].src_UV_h_max=size_y >> UV_h;
			MT_Data[0].dst_UV_h_max=size_y >> UV_h;
		}
		else
		{
			MT_Data[0].src_UV_h_max=size_y;
			MT_Data[0].dst_UV_h_max=size_y;
		}
		MT_Data[0].src_Y_w=size_x;
		MT_Data[0].dst_Y_w=size_x;
		if (UV_w>0)
		{
			MT_Data[0].src_UV_w=size_x >> UV_w;
			MT_Data[0].dst_UV_w=size_x >> UV_w;
		}
		else
		{
			MT_Data[0].src_UV_w=size_x;
			MT_Data[0].dst_UV_w=size_x;
		}
		return(1);
	}

	int32_t src_dh_Y,dst_dh_Y;
	int32_t h_y;
	uint8_t i,vmax=1;

	dst_dh_Y=(size_y+(uint32_t)max_threads-1)/(uint32_t)max_threads;
	if (dst_dh_Y<16) dst_dh_Y=16;
	if ((dst_dh_Y & 3)!=0) dst_dh_Y=((dst_dh_Y+3) >> 2) << 2;

	src_dh_Y=dst_dh_Y;

	_y_min=size_y;
	_dh=dst_dh_Y;

	h_y=_dh;
	while (h_y<(_y_min-16))
	{
		vmax++;
		h_y+=_dh;
	}

	if (vmax==1)
	{
		MT_Data[0].top=true;
		MT_Data[0].bottom=true;
		MT_Data[0].src_Y_h_min=0;
		MT_Data[0].dst_Y_h_min=0;
		MT_Data[0].src_Y_h_max=size_y;
		MT_Data[0].dst_Y_h_max=size_y;
		MT_Data[0].src_UV_h_min=0;
		MT_Data[0].dst_UV_h_min=0;
		if (UV_h>0)
		{
			MT_Data[0].src_UV_h_max=size_y >> UV_h;
			MT_Data[0].dst_UV_h_max=size_y >> UV_h;
		}
		else
		{
			MT_Data[0].src_UV_h_max=size_y;
			MT_Data[0].dst_UV_h_max=size_y;
		}
		MT_Data[0].src_Y_w=size_x;
		MT_Data[0].dst_Y_w=size_x;
		if (UV_w>0)
		{
			MT_Data[0].src_UV_w=size_x >> UV_w;
			MT_Data[0].dst_UV_w=size_x >> UV_w;
		}
		else
		{
			MT_Data[0].src_UV_w=size_x;
			MT_Data[0].dst_UV_w=size_x;
		}
		return(1);
	}

	// Rebalance thread partitions to reduce the size difference
	// between the last partition and the others.
	int32_t tab_src_dh_Y[MAX_MT_THREADS],tab_dst_dh_Y[MAX_MT_THREADS];
	int32_t tab_src_dh_UV[MAX_MT_THREADS],tab_dst_dh_UV[MAX_MT_THREADS];
	int32_t current_dh;
	uint8_t current_i;

	for (uint8_t i=0; i<(vmax-1); i++)
	{
		tab_src_dh_Y[i]=src_dh_Y;
		tab_dst_dh_Y[i]=dst_dh_Y;		
	}
	tab_src_dh_Y[vmax-1]=size_y-(vmax-1)*src_dh_Y;
	tab_dst_dh_Y[vmax-1]=size_y-(vmax-1)*dst_dh_Y;
	
	current_i=vmax-2;
	current_dh=src_dh_Y;
	while (tab_src_dh_Y[vmax-1]>(current_dh+4))
	{
		tab_src_dh_Y[vmax-1]-=4;
		tab_src_dh_Y[current_i]+=4;
		if (current_i==0)
		{
			current_i=vmax-2;
			current_dh+=4;
		}
		else current_i--;
	}
	current_i=vmax-2;
	current_dh=dst_dh_Y;
	while (tab_dst_dh_Y[vmax-1]>(current_dh+4))
	{
		tab_dst_dh_Y[vmax-1]-=4;
		tab_dst_dh_Y[current_i]+=4;
		if (current_i==0)
		{
			current_i=vmax-2;
			current_dh+=4;
		}
		else current_i--;
	}

	if (UV_h>0)
	{
		for (uint8_t i=0; i<vmax; i++)
		{
			tab_src_dh_UV[i]=tab_src_dh_Y[i]>>UV_h;
			tab_dst_dh_UV[i]=tab_dst_dh_Y[i]>>UV_h;
		}
	}
	else
	{
		for (uint8_t i=0; i<vmax; i++)
		{
			tab_src_dh_UV[i]=tab_src_dh_Y[i];
			tab_dst_dh_UV[i]=tab_dst_dh_Y[i];
		}
	}

	MT_Data[0].top=true;
	MT_Data[0].bottom=false;
	MT_Data[0].src_Y_h_min=0;
	MT_Data[0].src_Y_h_max=tab_src_dh_Y[0];
	MT_Data[0].dst_Y_h_min=0;
	MT_Data[0].dst_Y_h_max=tab_dst_dh_Y[0];
	MT_Data[0].src_UV_h_min=0;
	MT_Data[0].src_UV_h_max=tab_src_dh_UV[0];
	MT_Data[0].dst_UV_h_min=0;
	MT_Data[0].dst_UV_h_max=tab_dst_dh_UV[0];
	
	for (uint8_t i=1; i<vmax; i++)
	{
		MT_Data[i].top=false;
		MT_Data[i].bottom=false;
		MT_Data[i].src_Y_h_min=MT_Data[i-1].src_Y_h_max;
		MT_Data[i].src_Y_h_max=MT_Data[i].src_Y_h_min+tab_src_dh_Y[i];
		MT_Data[i].dst_Y_h_min=MT_Data[i-1].dst_Y_h_max;
		MT_Data[i].dst_Y_h_max=MT_Data[i].dst_Y_h_min+tab_dst_dh_Y[i];
		MT_Data[i].src_UV_h_min=MT_Data[i-1].src_UV_h_max;
		MT_Data[i].src_UV_h_max=MT_Data[i].src_UV_h_min+tab_src_dh_UV[i];
		MT_Data[i].dst_UV_h_min=MT_Data[i-1].dst_UV_h_max;
		MT_Data[i].dst_UV_h_max=MT_Data[i].dst_UV_h_min+tab_dst_dh_UV[i];	
	}
	MT_Data[vmax-1].bottom=true;

	for (i=0; i<vmax; i++)
	{
		MT_Data[i].src_Y_w=size_x;
		MT_Data[i].dst_Y_w=size_x;
		if (UV_w>0)
		{
			MT_Data[i].src_UV_w=size_x >> UV_w;
			MT_Data[i].dst_UV_w=size_x >> UV_w;
		}
		else
		{
			MT_Data[i].src_UV_w=size_x;
			MT_Data[i].dst_UV_w=size_x;
		}
	}

	return(vmax);
}


aWarpSharp::aWarpSharp(PClip _child, int _thresh, int _blur_level, int _blur_type, int _depth, int _chroma, int _depthC,
	bool _cplace_mpeg2_flag, int _blur_levelV, int _depthV, int _depthVC, int _blur_levelC, int _blur_levelVC,
	int _threshC,bool _original,int _original_depth,bool _original_show,int _original_bm,
	int _mask,int _wmode,uint8_t _threads,bool _sleep, bool negativePrefetch,bool _avsp,IScriptEnvironment *env) :
    GenericVideoFilter(_child), thresh(_thresh), blur_level(_blur_level), blur_type(_blur_type), depth(_depth),
		chroma(_chroma), depthC(_depthC), cplace_mpeg2_flag(_cplace_mpeg2_flag), blur_levelV(_blur_levelV),
		depthV(_depthV),depthVC(_depthVC),blur_levelC(_blur_levelC),blur_levelVC(_blur_levelVC),threshC(_threshC),
		original(_original),original_show(_original_show),original_depth(_original_depth),original_bm(_original_bm),mask(_mask),wmode(_wmode),
		sleep(_sleep),threads(_threads),avsp(_avsp)
{
	grey = vi.IsY();
	isRGBPfamily = vi.IsPlanarRGB() || vi.IsPlanarRGBA();
	isAlphaChannel = vi.IsYUVA() || vi.IsPlanarRGBA();

	pixelsize = (uint8_t)vi.ComponentSize(); // AVS16
	bits_per_pixel = (uint8_t)vi.BitsPerComponent();

	UserId=0;

	if (grey) chroma = 1;

	if (!(vi.IsYUV() && vi.IsPlanar()))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: Planar YUV input is required");
	}
	if ((thresh<0) || (thresh>255))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'thresh' must be 0..255");
	}
	if ((threshC<0) || (threshC>255))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'threshC' must be 0..255");
	}
	if (blur_level<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'blur' must be >=0");
	}
	if (blur_levelV<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'blurV' must be >=0");
	}
	if (blur_levelC<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'blurC' must be >=0");
	}
	if (blur_levelVC<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'blurVC' must be >=0");
	}
	if ((wmode<0) || (wmode>1))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'wmode' must be 0,1");
	}
	if ((mask<0) || (mask>1))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'mask' must be 0,1");
	}
	if ((blur_type<0) || (blur_type>4))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'type' must be 0..4");
	}
	if ((blur_type==2) && ((blur_levelV!=blur_level) || (blur_levelVC!=blur_levelC)))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: type=2 is a single 2D filter: 'blurV' must be equal to 'blur' and 'blurVC' to 'blurC'");
	}
	if ((depth<-128) || (depth>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'depth' must be -128..127");
	}
	if ((depthC<-128) || (depthC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'depthC' must be -128..127");
	}
	if ((chroma<0) || (chroma>6))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'chroma' must be 0..6");
	}
	if ((depthV<-128) || (depthV>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'depthV' must be -128..127");
	}
	if ((depthVC<-128) || (depthVC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarpSharp: 'depthVC' must be -128..127");
	}

	StaticThreadpoolF=StaticThreadpool;

	for (uint8_t i=0; i<MAX_MT_THREADS; i++)
	{
		MT_Thread[i].pClass=this;
		MT_Thread[i].f_process=0;
		MT_Thread[i].thread_Id=(uint8_t)i;
		MT_Thread[i].pFunc=StaticThreadpoolF;
	}

	const int shift_w = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneWidthSubsampling(PLANAR_U) : 0;
	const int shift_h = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneHeightSubsampling(PLANAR_U) : 0;

	if (vi.height<32) threads_number = 1;
	else threads_number = threads;

	threads_number=CreateMTData(MT_Data,threads,threads_number,vi.width,vi.height,shift_w,shift_h);

	if (threads_number>1)
	{
		if (!poolInterface->GetUserId(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarpSharp: Error with the TheadPool while getting UserId!");
		}
		if (!poolInterface->EnableAllowSeveral(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarpSharp: Error with the TheadPool while allowing multiple request on UserId!");
		}
		if (negativePrefetch)
		{
			if (!poolInterface->DisableWaitonRequest(UserId))
			{
				poolInterface->DeAllocateAllThreads(true);
				env->ThrowError("aWarpSharp: Error with the TheadPool while disabling wait on request on UserId!");
			}
		}
	}

	has_at_least_v8=true;
	try { env->CheckVersion(8); } catch (const AvisynthError&) { has_at_least_v8=false; }
}



aWarpSharp::~aWarpSharp()
{
	if (threads_number>1) poolInterface->RemoveUserId(UserId);
	if (threads>1) poolInterface->DeAllocateAllThreads(true);
}


int __stdcall aWarpSharp::SetCacheHints(int cachehints,int frame_range)
{
  switch (cachehints)
  {
  case CACHE_GET_MTMODE :
    return MT_NICE_FILTER;
  default :
    return 0;
  }
}



void aWarpSharp::StaticThreadpool(void *ptr)
{
	Public_MT_Data_Thread *data=(Public_MT_Data_Thread *)ptr;
	aWarpSharp *ptrClass=(aWarpSharp *)data->pClass;

	MT_Data_Info_WarpSharp *mt_data_inf=((MT_Data_Info_WarpSharp *)data->pData)+data->thread_Id;
	
	switch(data->f_process)
	{
		case 1 :
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,
				mt_data_inf->row_size_Y2,ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 2 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 3 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 4 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 5 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 6 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 7 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 8 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 9 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 10 :
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 11 :
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,
				mt_data_inf->row_size_U1,ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,
				mt_data_inf->row_size_V1,ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 12 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 13 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 14 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 15 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 16 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 17 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 18 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 19 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 20 :
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 31 :
			GuideChroma_8_MT((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 32 :
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 34 :
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_8_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
			// 16 bits
		case 36 :
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y2,
				ptrClass->thresh,ptrClass->bits_per_pixel,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 37 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 38 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 39 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 40 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 41 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 42 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 43 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 44 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 45 :
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3 >> 1,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,ptrClass->bits_per_pixel,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 46 :
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 47 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 48 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 49 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 50 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 51 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 52 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 53 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 54 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 55 :
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 66 :
			GuideChroma_16_MT((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 67 :
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 69 :
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			warp0_u16_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
			// 32 bits float
		case 101 :
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y2,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 102 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 103 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 104 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 105 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 106 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 107 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 108 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 109 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_Y1,(unsigned char *const)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 110 :
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3 >> 2,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 111 :
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 112 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 113 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 114 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 115 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 116 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 117 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 118 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 119 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_U1,(unsigned char *const)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->dst_V1,(unsigned char *const)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 120 :
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 131 :
			GuideChroma_32_MT((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 132 :
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 134 :
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Warp0_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
			// MarcFD mask
		case 140 :
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y2,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 141 :
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y2,
				ptrClass->thresh,ptrClass->bits_per_pixel,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 142 :
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y2,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 143 :
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 144 :
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 145 :
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
			// MarcFD blurs (type 2 is not threaded)
		case 162 :
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 163 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 164 :
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 165 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 166 :
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 167 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 168 :
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 169 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 170 :
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 171 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 172 :
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 173 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 174 :
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 175 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 176 :
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 177 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 178 :
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 179 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 180 :
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 181 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 182 :
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 183 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 184 :
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 185 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 186 :
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 187 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 188 :
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 189 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 190 :
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 191 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 192 :
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 193 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 194 :
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 195 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 196 :
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 197 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,true,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 198 :
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 199 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 200 :
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processH,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 201 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_Y1,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->dst_Y_h,
				mt_data_inf->row_size_Y2,mt_data_inf->processV,mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 202 :
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 203 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 204 :
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 205 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,true,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 206 :
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H6_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 207 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 208 :
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_H2_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessH,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 209 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_U1,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->dst_U_h,
				mt_data_inf->row_size_U1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->dst_V1,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->dst_V_h,
				mt_data_inf->row_size_V1,mt_data_inf->cprocessV,mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
			// MarcFD warp (wmode=1)
		case 150 :
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,8,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 151 :
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 152 :
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 153 :
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 154 :
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3 >> 1,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 155 :
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 156 :
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 157 :
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 158 :
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y2,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,
				mt_data_inf->row_size_Y3 >> 2,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,
				mt_data_inf->dst_Y_h_min,mt_data_inf->dst_Y_h_max);
			break;
		case 159 :
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 160 :
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 161 :
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U2,
				mt_data_inf->row_size_U2 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			MarcWarp_32_MT((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_V2,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V2,
				mt_data_inf->row_size_V2 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		// Old original version
		case 71 :
			orig_Sobel_MT_c((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->row_size_Y1,mt_data_inf->src_Y_h,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 72 :
			orig_Sobel_MT_c((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,mt_data_inf->src_U_h,
				ptrClass->thresh,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			orig_Sobel_MT_c((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,mt_data_inf->src_V_h,
				ptrClass->thresh,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 73 :
			orig_BlurH_MT_c((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->row_size_Y2,mt_data_inf->src_Y_h,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 74 :
			orig_BlurH_MT_c((const unsigned char *)mt_data_inf->src_U2,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->row_size_U1,mt_data_inf->src_U_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			orig_BlurH_MT_c((const unsigned char *)mt_data_inf->src_V2,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->row_size_V1,mt_data_inf->src_V_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 75 :
			orig_BlurH2_MT_c((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_Y2,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y2,mt_data_inf->row_size_Y2,mt_data_inf->src_Y_h,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 76 :
			orig_BlurH2_MT_c((const unsigned char *)mt_data_inf->src_U2,(unsigned char *)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U2,mt_data_inf->row_size_U1,mt_data_inf->src_U_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			orig_BlurH2_MT_c((const unsigned char *)mt_data_inf->src_V2,(unsigned char *)mt_data_inf->dst_V2,
				mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V2,mt_data_inf->row_size_V1,mt_data_inf->src_V_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 77 :
			orig_BlurV_MT_c((const unsigned char *)mt_data_inf->src_Y3,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y3,mt_data_inf->dst_pitch_Y1,mt_data_inf->row_size_Y2,mt_data_inf->src_Y_h,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 78 :
			orig_BlurV_MT_c((const unsigned char *)mt_data_inf->src_U3,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U3,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,mt_data_inf->src_U_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			orig_BlurV_MT_c((const unsigned char *)mt_data_inf->src_V3,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V3,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,mt_data_inf->src_V_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 79 :
			orig_BlurV2_MT_c((const unsigned char *)mt_data_inf->src_Y3,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y3,mt_data_inf->dst_pitch_Y1,mt_data_inf->row_size_Y2,mt_data_inf->src_Y_h,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 80 :
			orig_BlurV2_MT_c((const unsigned char *)mt_data_inf->src_U3,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U3,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,mt_data_inf->src_U_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			orig_BlurV2_MT_c((const unsigned char *)mt_data_inf->src_V3,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V3,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,mt_data_inf->src_V_h,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 81 :
			orig_Warp_MT_c((const unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->src_Y2,
				(unsigned char *)mt_data_inf->dst_Y3,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y3,
				mt_data_inf->row_size_Y1,mt_data_inf->src_Y_h,min(ptrClass->original_depth,32767),mt_data_inf->dst_Y_h_min,
				mt_data_inf->dst_Y_h_max);
			break;
		case 82 :
			orig_Warp_MT_c((const unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->src_U2,
				(unsigned char *)mt_data_inf->dst_U3,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U3,
				mt_data_inf->row_size_U1,mt_data_inf->src_U_h,min(ptrClass->original_depth/2,32767),mt_data_inf->dst_UV_h_min,
				mt_data_inf->dst_UV_h_max);
			orig_Warp_MT_c((const unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->src_V2,
				(unsigned char *)mt_data_inf->dst_V3,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V3,
				mt_data_inf->row_size_V1,mt_data_inf->src_V_h,min(ptrClass->original_depth/2,32767),mt_data_inf->dst_UV_h_min,
				mt_data_inf->dst_UV_h_max);
			break;
		case 83 :
			orig_Guide_MT_c((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,mt_data_inf->tmp_U_h,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			orig_Guide_MT_c((const unsigned char *)mt_data_inf->src_Y2,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,mt_data_inf->tmp_V_h,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		default : break;
	}
}


PVideoFrame __stdcall aWarpSharp::GetFrame(int n, IScriptEnvironment *env)
{
	PVideoFrame src = child->GetFrame(n, env);
	PVideoFrame dst = (has_at_least_v8)?env->NewVideoFrameP(vi,&src):env->NewVideoFrame(vi,64);
	PVideoFrame tmp = env->NewVideoFrame(vi,64);

	const int32_t src_pitch_Y = src->GetPitch(PLANAR_Y);
	const int32_t dst_pitch_Y = dst->GetPitch(PLANAR_Y);
	const int32_t src_pitch_U = src->GetPitch(PLANAR_U);
	const int32_t dst_pitch_U = dst->GetPitch(PLANAR_U);
	const int32_t src_pitch_V = src->GetPitch(PLANAR_V);
	const int32_t dst_pitch_V = dst->GetPitch(PLANAR_V);

	const unsigned char *psrc_Y = src->GetReadPtr(PLANAR_Y);
	unsigned char *const wpdst_Y = dst->GetWritePtr(PLANAR_Y);
	unsigned char *pdst_Y = dst->GetWritePtr(PLANAR_Y);

	const unsigned char *psrc_U = src->GetReadPtr(PLANAR_U);
	unsigned char *const wpdst_U = dst->GetWritePtr(PLANAR_U);
	unsigned char *pdst_U = dst->GetWritePtr(PLANAR_U);

	const unsigned char *psrc_V = src->GetReadPtr(PLANAR_V);
	unsigned char *const wpdst_V = dst->GetWritePtr(PLANAR_V);
	unsigned char *pdst_V = dst->GetWritePtr(PLANAR_V);

	const int SubH_U = vi.IsY() ? 0:vi.GetPlaneHeightSubsampling(PLANAR_U);
	const int SubW_U = vi.IsY() ? 0:vi.GetPlaneWidthSubsampling(PLANAR_U);

	const int32_t src_height_Y = src->GetHeight(PLANAR_Y);
	const int32_t dst_height_Y = dst->GetHeight(PLANAR_Y);

	const int32_t src_height_U = src->GetHeight(PLANAR_U);
	const int32_t dst_height_U = dst->GetHeight(PLANAR_U);

	const int32_t src_height_V = src->GetHeight(PLANAR_V);
	const int32_t dst_height_V = dst->GetHeight(PLANAR_V);

	const int32_t src_row_size_Y = src->GetRowSize(PLANAR_Y);
	const int32_t dst_row_size_Y = dst->GetRowSize(PLANAR_Y);

	const int32_t src_row_size_U = src->GetRowSize(PLANAR_U);
	const int32_t dst_row_size_U = dst->GetRowSize(PLANAR_U);

	const int32_t src_row_size_V = src->GetRowSize(PLANAR_V);
	const int32_t dst_row_size_V = dst->GetRowSize(PLANAR_V);

	// Mask
	const int32_t tmp_pitch_Y = tmp->GetPitch(PLANAR_Y);
	const int32_t tmp_pitch_U = tmp->GetPitch(PLANAR_U);
	const int32_t tmp_pitch_V = tmp->GetPitch(PLANAR_V);

	const unsigned char *ptmp_Y = tmp->GetReadPtr(PLANAR_Y);
	unsigned char *const wptmp_Y= tmp->GetWritePtr(PLANAR_Y);
	unsigned char *dptmp_Y = tmp->GetWritePtr(PLANAR_Y);

	const unsigned char *ptmp_U = tmp->GetReadPtr(PLANAR_U);
	unsigned char *const wptmp_U = tmp->GetWritePtr(PLANAR_U);
	unsigned char *dptmp_U = tmp->GetWritePtr(PLANAR_U);

	const unsigned char *ptmp_V = tmp->GetReadPtr(PLANAR_V);
	unsigned char *const wptmp_V = tmp->GetWritePtr(PLANAR_V);
	unsigned char *dptmp_V = tmp->GetWritePtr(PLANAR_V);

	const int32_t tmp_height_Y = tmp->GetHeight(PLANAR_Y);
	const int32_t tmp_height_U = tmp->GetHeight(PLANAR_U);
	const int32_t tmp_height_V = tmp->GetHeight(PLANAR_V);

	const int32_t tmp_row_size_Y = tmp->GetRowSize(PLANAR_Y);
	const int32_t tmp_row_size_U = tmp->GetRowSize(PLANAR_U);
	const int32_t tmp_row_size_V = tmp->GetRowSize(PLANAR_V);

	const int blurL=min(blur_level,blur_levelV);
	const int blurLr=max(blur_level,blur_levelV)-blurL;
	const bool processH=blur_level>blurL,processV=blur_levelV>blurL;

	const int cblurL=min(blur_levelC,blur_levelVC);
	const int cblurLr=max(blur_levelC,blur_levelVC)-cblurL;
	const bool cprocessH=blur_levelC>cblurL,cprocessV=blur_levelVC>cblurL;

	Public_MT_Data_Thread MT_ThreadGF[MAX_MT_THREADS];
	MT_Data_Info_WarpSharp MT_DataGF[MAX_MT_THREADS];

	memcpy(MT_ThreadGF,MT_Thread,sizeof(MT_Thread));
	memcpy(MT_DataGF,MT_Data,sizeof(MT_Data));

	int8_t idxPool=-1;

	for(uint8_t i=0; i<threads_number; i++)
		MT_ThreadGF[i].pData=(void *)MT_DataGF;

	if (threads_number>1)
	{
		if ((!poolInterface->RequestThreadPool(UserId,idxPool,threads_number,MT_ThreadGF)) || (idxPool==-1))
			env->ThrowError("aWarpSharp: Error with the TheadPool while requesting threadpool!");
	}
	
	if (!original) goto NOT_ORIGINAL;

// **********************************************************************************************************
// Old Original added specific code
// **********************************************************************************************************
{	
	PVideoFrame tmp2 = env->NewVideoFrame(vi,64);

	// Scratch
	const int32_t tmp2_pitch_Y = tmp2->GetPitch(PLANAR_Y);
	const int32_t tmp2_pitch_U = tmp2->GetPitch(PLANAR_U);
	const int32_t tmp2_pitch_V = tmp2->GetPitch(PLANAR_V);

	const unsigned char *ptmp2_Y = tmp2->GetReadPtr(PLANAR_Y);
	unsigned char *const wptmp2_Y= tmp2->GetWritePtr(PLANAR_Y);
	unsigned char *dptmp2_Y = tmp2->GetWritePtr(PLANAR_Y);

	const unsigned char *ptmp2_U = tmp2->GetReadPtr(PLANAR_U);
	unsigned char *const wptmp2_U = tmp2->GetWritePtr(PLANAR_U);
	unsigned char *dptmp2_U = tmp2->GetWritePtr(PLANAR_U);

	const unsigned char *ptmp2_V = tmp2->GetReadPtr(PLANAR_V);
	unsigned char *const wptmp2_V = tmp2->GetWritePtr(PLANAR_V);
	unsigned char *dptmp2_V = tmp2->GetWritePtr(PLANAR_V);

	const int32_t tmp2_height_Y = tmp2->GetHeight(PLANAR_Y);
	const int32_t tmp2_height_U = tmp2->GetHeight(PLANAR_U);
	const int32_t tmp2_height_V = tmp2->GetHeight(PLANAR_V);

	const int32_t tmp2_row_size_Y = tmp2->GetRowSize(PLANAR_Y);
	const int32_t tmp2_row_size_U = tmp2->GetRowSize(PLANAR_U);
	const int32_t tmp2_row_size_V = tmp2->GetRowSize(PLANAR_V);
	
	CopyPlane(src,dst,PLANAR_Y,vi);
	CopyPlane(src,dst,PLANAR_U,vi);
	CopyPlane(src,dst,PLANAR_V,vi);
	SetPlane(tmp,PLANAR_Y,0,vi);
	SetPlane(tmp,PLANAR_U,0,vi);
	SetPlane(tmp,PLANAR_V,0,vi);
	SetPlane(tmp2,PLANAR_Y,0,vi);
	SetPlane(tmp2,PLANAR_U,0,vi);
	SetPlane(tmp2,PLANAR_V,0,vi);
	
	if (threads_number>1)
	{
		for(uint8_t i=0; i<threads_number; i++)
		{
			MT_DataGF[i].src_Y1=(void *)psrc_Y;
			MT_DataGF[i].src_Y2=(void *)ptmp_Y;
			MT_DataGF[i].src_Y3=(void *)ptmp2_Y;
			MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
			MT_DataGF[i].src_pitch_Y2=tmp_pitch_Y;
			MT_DataGF[i].src_pitch_Y3=tmp2_pitch_Y;
			MT_DataGF[i].row_size_Y1=src_row_size_Y;
			MT_DataGF[i].row_size_Y2=tmp_row_size_Y;
			MT_DataGF[i].row_size_Y3=dst_row_size_Y;
			MT_DataGF[i].dst_Y1=(void *)dptmp_Y;
			MT_DataGF[i].dst_Y2=(void *)dptmp2_Y;
			MT_DataGF[i].dst_Y3=(void *)pdst_Y;
			MT_DataGF[i].dst_pitch_Y1=tmp_pitch_Y;
			MT_DataGF[i].dst_pitch_Y2=tmp2_pitch_Y;
			MT_DataGF[i].dst_pitch_Y3=dst_pitch_Y;

			MT_DataGF[i].src_U1=(void *)psrc_U;
			MT_DataGF[i].src_U2=(void *)ptmp_U;
			MT_DataGF[i].src_U3=(void *)ptmp2_U;
			MT_DataGF[i].src_pitch_U1=src_pitch_U;
			MT_DataGF[i].src_pitch_U2=tmp_pitch_U;
			MT_DataGF[i].src_pitch_U3=tmp2_pitch_U;
			MT_DataGF[i].row_size_U1=tmp_row_size_U;
			MT_DataGF[i].row_size_U2=tmp2_row_size_U;
			MT_DataGF[i].row_size_U3=dst_row_size_U;
			MT_DataGF[i].dst_U1=(void *)dptmp_U;
			MT_DataGF[i].dst_U2=(void *)dptmp2_U;
			MT_DataGF[i].dst_U3=(void *)pdst_U;
			MT_DataGF[i].dst_pitch_U1=tmp_pitch_U;
			MT_DataGF[i].dst_pitch_U2=tmp2_pitch_U;
			MT_DataGF[i].dst_pitch_U3=dst_pitch_U;

			MT_DataGF[i].src_V1=(void *)psrc_V;
			MT_DataGF[i].src_V2=(void *)ptmp_V;
			MT_DataGF[i].src_V3=(void *)ptmp2_V;
			MT_DataGF[i].src_pitch_V1=src_pitch_V;
			MT_DataGF[i].src_pitch_V2=tmp_pitch_V;
			MT_DataGF[i].src_pitch_V3=tmp2_pitch_V;
			MT_DataGF[i].row_size_V1=tmp_row_size_V;
			MT_DataGF[i].row_size_V2=tmp2_row_size_V;
			MT_DataGF[i].row_size_V3=dst_row_size_V;
			MT_DataGF[i].dst_V1=(void *)dptmp_V;
			MT_DataGF[i].dst_V2=(void *)dptmp2_V;
			MT_DataGF[i].dst_V3=(void *)pdst_V;
			MT_DataGF[i].dst_pitch_V1=tmp_pitch_V;
			MT_DataGF[i].dst_pitch_V2=tmp2_pitch_V;
			MT_DataGF[i].dst_pitch_V3=dst_pitch_V;

			MT_DataGF[i].src_Y_h=src_height_Y;
			MT_DataGF[i].src_U_h=src_height_U;
			MT_DataGF[i].src_V_h=src_height_V;
			MT_DataGF[i].dst_Y_h=dst_height_Y;
			MT_DataGF[i].dst_U_h=dst_height_U;
			MT_DataGF[i].dst_V_h=dst_height_V;
			MT_DataGF[i].tmp_Y_h=tmp_height_Y;
			MT_DataGF[i].tmp_U_h=tmp_height_U;
			MT_DataGF[i].tmp_V_h=tmp_height_V;

			MT_DataGF[i].processH=processH;
			MT_DataGF[i].processV=processV;
			MT_DataGF[i].cprocessH=cprocessH;
			MT_DataGF[i].cprocessV=cprocessV;
			MT_DataGF[i].SubW_U=SubW_U;
			MT_DataGF[i].SubH_U=SubH_U;
		}
		
		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=71;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		//Blur Mask
		{
			const int passes=blur_level*((original_bm==2) ? 1 : 3);
			
			for (int i=0; i<passes; i++)
			{
				if (original_bm==0)
					orig_BlurHQ_c(wptmp_Y,dptmp_Y,tmp_pitch_Y,tmp_pitch_Y,tmp_row_size_Y,tmp_height_Y);
				else
				{
					if (original_bm==2)
					{
						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=73;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
					else
					{
						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=75;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}

					if (original_bm==2)
					{
						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=77;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
					else
					{
						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=79;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
				}
			}
		}

		if (original_show)
		{
			for(uint8_t i=0; i<threads_number; i++)
				MT_ThreadGF[i].f_process=0;

			poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);

			CopyPlane(tmp,dst,PLANAR_Y,vi);
			return(dst);
		}

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=81;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		// chroma uses the MT numbering: 2=copy, 3=independent, 4=luma guidance.
		if (chroma==2)
		{
			for(uint8_t i=0; i<threads_number; i++)
				MT_ThreadGF[i].f_process=0;

			poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);

			return(dst);
		}
		
		if (chroma==4)
		{
			for(uint8_t i=0; i<threads_number; i++)
				MT_ThreadGF[i].f_process=83;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
		}

		if (chroma==3)
		{
			for(uint8_t i=0; i<threads_number; i++)
				MT_ThreadGF[i].f_process=72;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			//Blur Mask
			{
				const int passes=(blur_level/2)*((original_bm==2) ? 1 : 3);
			
				for (int i=0; i<passes; i++)
				{
					if (original_bm==0)
					{
						orig_BlurHQ_c(wptmp_U,dptmp_U,tmp_pitch_U,tmp_pitch_U,tmp_row_size_U,tmp_height_U);
						orig_BlurHQ_c(wptmp_V,dptmp_V,tmp_pitch_V,tmp_pitch_V,tmp_row_size_V,tmp_height_V);
					}
					else
					{
						if (original_bm==2)
						{
							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=74;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=78;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
						}
						else
						{
							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=76;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=80;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
						}
					}
				}
			}
		}

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=82;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=0;

		poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
	}
	else
	{
		orig_Sobel_c(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_row_size_Y,src_height_Y,thresh);
		
		//Blur Mask
		{
			const int passes=blur_level*((original_bm==2) ? 1 : 3);
			
			for (int i=0; i<passes; i++)
			{
				if (original_bm==0)
					orig_BlurHQ_c(wptmp_Y,dptmp_Y,tmp_pitch_Y,tmp_pitch_Y,tmp_row_size_Y,tmp_height_Y);
				else
				{
					if (original_bm==2)
					{
						orig_BlurH_c(ptmp_Y,dptmp2_Y,tmp_pitch_Y,tmp2_pitch_Y,tmp_row_size_Y,tmp_height_Y);
						orig_BlurV_c(ptmp2_Y,dptmp_Y,tmp2_pitch_Y,tmp_pitch_Y,tmp_row_size_Y,tmp_height_Y);
					}
					else
					{
						orig_BlurH2_c(ptmp_Y,dptmp2_Y,tmp_pitch_Y,tmp2_pitch_Y,tmp_row_size_Y,tmp_height_Y);
						orig_BlurV2_c(ptmp2_Y,dptmp_Y,tmp2_pitch_Y,tmp_pitch_Y,tmp_row_size_Y,tmp_height_Y);
					}
				}
			}
		}
		
		if (original_show)
		{
			env->BitBlt(pdst_Y,dst_pitch_Y,ptmp_Y,tmp_pitch_Y,src_row_size_Y,src_height_Y);
			return(dst);
		}
		
		orig_Warp_c(psrc_Y,ptmp_Y,pdst_Y,src_pitch_Y,tmp_pitch_Y,dst_pitch_Y,src_row_size_Y,src_height_Y,min(original_depth,32767));
		
		// chroma uses the MT numbering: 2=copy, 3=independent, 4=luma guidance.
		if (chroma==2) return(dst);
		
		if (chroma==4)
		{
			orig_Guide_c(ptmp_Y,dptmp_U,tmp_pitch_Y,tmp_pitch_U,tmp_row_size_U,tmp_height_U);
			orig_Guide_c(ptmp_Y,dptmp_V,tmp_pitch_Y,tmp_pitch_V,tmp_row_size_V,tmp_height_V);
		}
		
		if (chroma==3)
		{
			orig_Sobel_c(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,tmp_row_size_U,tmp_height_U,thresh);
			orig_Sobel_c(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,tmp_row_size_V,tmp_height_V,thresh);
			
			//Blur Mask
			{
				const int passes=(blur_level/2)*((original_bm==2) ? 1 : 3);
			
				for (int i=0; i<passes; i++)
				{
					if (original_bm==0)
					{
						orig_BlurHQ_c(wptmp_U,dptmp_U,tmp_pitch_U,tmp_pitch_U,tmp_row_size_U,tmp_height_U);
						orig_BlurHQ_c(wptmp_V,dptmp_V,tmp_pitch_V,tmp_pitch_V,tmp_row_size_V,tmp_height_V);
					}
					else
					{
						if (original_bm==2)
						{
							orig_BlurH_c(ptmp_U,dptmp2_U,tmp_pitch_U,tmp2_pitch_U,tmp_row_size_U,tmp_height_U);
							orig_BlurV_c(ptmp2_U,dptmp_U,tmp2_pitch_U,tmp_pitch_U,tmp_row_size_U,tmp_height_U);
							orig_BlurH_c(ptmp_V,dptmp2_V,tmp_pitch_V,tmp2_pitch_V,tmp_row_size_V,tmp_height_V);
							orig_BlurV_c(ptmp2_V,dptmp_V,tmp2_pitch_V,tmp_pitch_V,tmp_row_size_V,tmp_height_V);
						}
						else
						{
							orig_BlurH2_c(ptmp_U,dptmp2_U,tmp_pitch_U,tmp2_pitch_U,tmp_row_size_U,tmp_height_U);
							orig_BlurV2_c(ptmp2_U,dptmp_U,tmp2_pitch_U,tmp_pitch_U,tmp_row_size_U,tmp_height_U);
							orig_BlurH2_c(ptmp_V,dptmp2_V,tmp_pitch_V,tmp2_pitch_V,tmp_row_size_V,tmp_height_V);
							orig_BlurV2_c(ptmp2_V,dptmp_V,tmp2_pitch_V,tmp_pitch_V,tmp_row_size_V,tmp_height_V);
						}
					}
				}
			}
		}
		
		orig_Warp_c(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,src_row_size_U,src_height_U,min(original_depth/2,32767));
		orig_Warp_c(psrc_V,ptmp_V,pdst_V,src_pitch_V,tmp_pitch_V,dst_pitch_V,src_row_size_V,src_height_V,min(original_depth/2,32767));
	}
	
	return(dst);
}
// **********************************************************************************************************
// End of old original added specific code
// **********************************************************************************************************


NOT_ORIGINAL:

	if (threads_number>1)
	{
		for(uint8_t i=0; i<threads_number; i++)
		{
			MT_DataGF[i].src_Y1=(void *)psrc_Y;
			MT_DataGF[i].src_Y2=(void *)ptmp_Y;
			MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
			MT_DataGF[i].src_pitch_Y2=tmp_pitch_Y;
			MT_DataGF[i].row_size_Y1=src_row_size_Y;
			MT_DataGF[i].row_size_Y2=tmp_row_size_Y;
			MT_DataGF[i].row_size_Y3=dst_row_size_Y;
			MT_DataGF[i].dst_Y1=(void *)dptmp_Y;
			MT_DataGF[i].dst_Y2=(void *)pdst_Y;
			MT_DataGF[i].dst_pitch_Y1=tmp_pitch_Y;
			MT_DataGF[i].dst_pitch_Y2=dst_pitch_Y;

			MT_DataGF[i].src_U1=(void *)psrc_U;
			MT_DataGF[i].src_U2=(void *)ptmp_U;
			MT_DataGF[i].src_pitch_U1=src_pitch_U;
			MT_DataGF[i].src_pitch_U2=tmp_pitch_U;
			MT_DataGF[i].row_size_U1=tmp_row_size_U;
			MT_DataGF[i].row_size_U2=dst_row_size_U;
			MT_DataGF[i].dst_U1=(void *)dptmp_U;
			MT_DataGF[i].dst_U2=(void *)pdst_U;
			MT_DataGF[i].dst_pitch_U1=tmp_pitch_U;
			MT_DataGF[i].dst_pitch_U2=dst_pitch_U;

			MT_DataGF[i].src_V1=(void *)psrc_V;
			MT_DataGF[i].src_V2=(void *)ptmp_V;
			MT_DataGF[i].src_pitch_V1=src_pitch_V;
			MT_DataGF[i].src_pitch_V2=tmp_pitch_V;
			MT_DataGF[i].row_size_V1=tmp_row_size_V;
			MT_DataGF[i].row_size_V2=dst_row_size_V;
			MT_DataGF[i].dst_V1=(void *)dptmp_V;
			MT_DataGF[i].dst_V2=(void *)pdst_V;
			MT_DataGF[i].dst_pitch_V1=tmp_pitch_V;
			MT_DataGF[i].dst_pitch_V2=dst_pitch_V;

			MT_DataGF[i].src_Y_h=src_height_Y;
			MT_DataGF[i].src_U_h=src_height_U;
			MT_DataGF[i].src_V_h=src_height_V;
			MT_DataGF[i].dst_Y_h=dst_height_Y;
			MT_DataGF[i].dst_U_h=dst_height_U;
			MT_DataGF[i].dst_V_h=dst_height_V;
			MT_DataGF[i].tmp_Y_h=tmp_height_Y;
			MT_DataGF[i].tmp_U_h=tmp_height_U;
			MT_DataGF[i].tmp_V_h=tmp_height_V;

			MT_DataGF[i].processH=processH;
			MT_DataGF[i].processV=processV;
			MT_DataGF[i].cprocessH=cprocessH;
			MT_DataGF[i].cprocessV=cprocessV;
			MT_DataGF[i].SubW_U=SubW_U;
			MT_DataGF[i].SubH_U=SubH_U;
		}

		uint8_t f_proc;

		const uint8_t offs_16b=(pixelsize==1) ? 0:((pixelsize==2) ? 35:100);

		if (chroma!=5)
		{
			f_proc=(mask==0) ? (1+offs_16b):(140+(pixelsize >> 1));

			for(uint8_t i=0; i<threads_number; i++)
				MT_ThreadGF[i].f_process=f_proc;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			if (blur_type>=2)
			{
				if (blur_type==2)
				{
					for (int i=0; i<blurL; i++)
					{
						if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
						else
						{
							if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
							else MarcBlur_HQ<float,float>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
						}
					}
				}
				else
				{
					f_proc=(uint8_t)(162+16*(pixelsize >> 1)+((blur_type==3) ? 2:0)+0);

					for (int i=0; i<blurL; i++)
					{
						for(uint8_t j=0; j<threads_number; j++)
							MT_ThreadGF[j].f_process=f_proc+0;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

						for(uint8_t j=0; j<threads_number; j++)
							MT_ThreadGF[j].f_process++;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
					for (int i=0; i<blurLr; i++)
					{
						for(uint8_t j=0; j<threads_number; j++)
							MT_ThreadGF[j].f_process=f_proc+4;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

						for(uint8_t j=0; j<threads_number; j++)
							MT_ThreadGF[j].f_process++;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
				}
			}
			else
			{
				f_proc=(blur_type==1) ? (2+offs_16b):(4+offs_16b);

				for (int i=0; i<blurL; i++)
				{
					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process=f_proc;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process++;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
				}

				f_proc=(blur_type==1) ? (6+offs_16b):(8+offs_16b);

				for (int i=0; i<blurLr; i++)
				{
					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process=f_proc;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process++;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
				}
			}

			if ((chroma!=6) && ((depth!=0) || (depthV!=0)))
			{
				f_proc=(wmode==0) ? (10+offs_16b):(150+4*(pixelsize >> 1));

				for(uint8_t i=0; i<threads_number; i++)
					MT_ThreadGF[i].f_process=f_proc;
				if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
			}
			else CopyPlane(src,dst,PLANAR_Y,vi);
		}
		else CopyPlane(src,dst,PLANAR_Y,vi);

		switch (chroma)
		{
			case 0 :
				if (pixelsize==1)
				{
					SetPlane(dst,PLANAR_U,0x80,vi);
					SetPlane(dst,PLANAR_V,0x80,vi);
				}
				else
				{
					if (pixelsize==2)
					{
						SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
						SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
					}
					else
					{
						SetPlane_32(dst,PLANAR_U,0.0f,vi);
						SetPlane_32(dst,PLANAR_V,0.0f,vi);
					}
				}
				break;
			case 1 : break;
			case 2 :
				CopyPlane(src,dst,PLANAR_U,vi);
				CopyPlane(src,dst,PLANAR_V,vi);
				break;
			case 3 :
			case 5 :
				if ((depthC!=0) || (depthVC!=0))
				{
					f_proc=(mask==0) ? (11+offs_16b):(143+(pixelsize >> 1));

					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process=f_proc;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

					if (blur_type>=2)
					{
						if (blur_type==2)
						{
							for (int i=0; i<cblurL; i++)
							{
								if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
								else
								{
									if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
									else MarcBlur_HQ<float,float>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
								}
								if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
								else
								{
									if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
									else MarcBlur_HQ<float,float>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
								}
							}
						}
						else
						{
							f_proc=(uint8_t)(162+16*(pixelsize >> 1)+((blur_type==3) ? 2:0)+8);

							for (int i=0; i<cblurL; i++)
							{
								for(uint8_t j=0; j<threads_number; j++)
									MT_ThreadGF[j].f_process=f_proc+0;
								if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

								for(uint8_t j=0; j<threads_number; j++)
									MT_ThreadGF[j].f_process++;
								if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
							}
							for (int i=0; i<cblurLr; i++)
							{
								for(uint8_t j=0; j<threads_number; j++)
									MT_ThreadGF[j].f_process=f_proc+4;
								if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

								for(uint8_t j=0; j<threads_number; j++)
									MT_ThreadGF[j].f_process++;
								if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
							}
						}
					}
					else
					{
						f_proc=(blur_type==1) ? (12+offs_16b):(14+offs_16b);

						for (int i=0; i<cblurL; i++)
						{
							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=f_proc;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process++;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
						}

						f_proc=(blur_type==1) ? (16+offs_16b):(18+offs_16b);

						for (int i=0; i<cblurLr; i++)
						{
							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process=f_proc;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

							for(uint8_t i=0; i<threads_number; i++)
								MT_ThreadGF[i].f_process++;
							if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
						}
					}

					f_proc=(wmode==0) ? (20+offs_16b):(151+4*(pixelsize >> 1));

					for(uint8_t i=0; i<threads_number; i++)
						MT_ThreadGF[i].f_process=f_proc;
					if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
				}
				else
				{
					CopyPlane(src,dst,PLANAR_U,vi);
					CopyPlane(src,dst,PLANAR_V,vi);
				}
				break;
			case 4 :
			case 6 :
				if ((depthC!=0) || (depthVC!=0))
				{
					if (!vi.Is444())
					{
						if (!GuideChroma_Test(SubW_U,SubH_U)) env->ThrowError("aWarpSharp: Unsuported colorspace");
						f_proc=31+offs_16b;

						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=f_proc;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

						f_proc=(wmode==0) ? (32+offs_16b):(152+4*(pixelsize >> 1));

						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=f_proc;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
					else
					{
						f_proc=(wmode==0) ? (34+offs_16b):(153+4*(pixelsize >> 1));

						for(uint8_t i=0; i<threads_number; i++)
							MT_ThreadGF[i].f_process=f_proc;
						if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
					}
				}
				else
				{
					CopyPlane(src,dst,PLANAR_U,vi);
					CopyPlane(src,dst,PLANAR_V,vi);
				}
				break;
			default : break;
		}

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=0;

		poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
	}
	else
	{
		if (chroma!=5)
		{
			if (mask==1)
			{
				if (pixelsize==1) Sobel_Orig_8_MT(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh,0,src_height_Y);
				else
				{
					if (pixelsize==2) Sobel_Orig_16_MT(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh,bits_per_pixel,0,src_height_Y);
					else Sobel_Orig_32_MT(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh,0,src_height_Y);
				}
			}
			else if (pixelsize==1) Sobel_8(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh);
			else
			{
				if (pixelsize==2) Sobel_16(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh,bits_per_pixel);
				else Sobel_32(psrc_Y,dptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,tmp_row_size_Y,thresh);
			}
			if (blur_type>=2)
			{
				if (blur_type==2)
				{
					for (int i=0; i<blurL; i++)
					{
						if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
						else
						{
							if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
							else MarcBlur_HQ<float,float>(wptmp_Y,tmp_pitch_Y,tmp_height_Y,tmp_row_size_Y);
						}
					}
				}
				else
				{
					for (int i=0; i<blurL; i++)
					{
						if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,true,true);
						else
						{
							if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,true,true);
							else MarcBlur_Plane<float,float>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,true,true);
						}
					}
					for (int i=0; i<blurLr; i++)
					{
						if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,processH,processV);
						else
						{
							if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,processH,processV);
							else MarcBlur_Plane<float,float>(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,blur_type,processH,processV);
						}
					}
				}
			}
			else
			{
				for (int i=0; i<blurL; i++)
				{
					if (pixelsize==1)
					{
						if (blur_type==1) BlurR2_8(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
						else BlurR6_8(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
					}
					else
					{
						if (pixelsize==2)
						{
							if (blur_type==1) BlurR2_16(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
							else BlurR6_16(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
						}
						else
						{
							if (blur_type==1) BlurR2_32(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
							else BlurR6_32(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,true,true);
						}
					}
				}
				for (int i=0; i<blurLr; i++)
				{
					if (pixelsize==1)
					{
						if (blur_type==1) BlurR2_8(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
						else BlurR6_8(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
					}
					else
					{
						if (pixelsize==2)
						{
							if (blur_type==1) BlurR2_16(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
							else BlurR6_16(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
						}
						else
						{
							if (blur_type==1) BlurR2_32(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
							else BlurR6_32(wptmp_Y,wpdst_Y,tmp_pitch_Y,dst_pitch_Y,tmp_height_Y,tmp_row_size_Y,processH,processV);
						}
					}
				}
			}
			if ((chroma!=6) && ((depth!=0) || (depthV!=0)))
			{
				if (wmode==1) MarcWarp_Plane(psrc_Y,ptmp_Y,pdst_Y,src_pitch_Y,tmp_pitch_Y,dst_pitch_Y,dst_row_size_Y,dst_height_Y,depth,depthV,pixelsize,bits_per_pixel);
				else if (pixelsize==1) Warp0_8(psrc_Y,ptmp_Y,pdst_Y,src_pitch_Y,tmp_pitch_Y,dst_pitch_Y,dst_row_size_Y,dst_height_Y,depth,depthV);
				else
				{
					if (pixelsize==2) warp0_u16(psrc_Y,ptmp_Y,pdst_Y,src_pitch_Y,tmp_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 1,dst_height_Y, depth,depthV,bits_per_pixel);
					else Warp0_32(psrc_Y,ptmp_Y,pdst_Y,src_pitch_Y,tmp_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 2,dst_height_Y, depth,depthV);
				}
			}
			else CopyPlane(src,dst,PLANAR_Y,vi);
		}
		else CopyPlane(src,dst,PLANAR_Y,vi);

		switch (chroma)
		{
			case 0 :
				if (pixelsize==1)
				{
					SetPlane(dst,PLANAR_U,0x80,vi);
					SetPlane(dst,PLANAR_V,0x80,vi);
				}
				else
				{
					if (pixelsize==2)
					{
						SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
						SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
					}
					else
					{
						SetPlane_32(dst,PLANAR_U,0.0f,vi);
						SetPlane_32(dst,PLANAR_V,0.0f,vi);
					}
				}
				break;
			case 1 : break;
			case 2 :
				CopyPlane(src,dst,PLANAR_U,vi);
				CopyPlane(src,dst,PLANAR_V,vi);
				break;
			case 3 :
			case 5 :
				if ((depthC!=0) || (depthVC!=0))
				{
					if (mask==1)
					{
						if (pixelsize==1) Sobel_Orig_8_MT(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC,0,src_height_U);
						else
						{
							if (pixelsize==2) Sobel_Orig_16_MT(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC,bits_per_pixel,0,src_height_U);
							else Sobel_Orig_32_MT(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC,0,src_height_U);
						}
					}
					else if (pixelsize==1) Sobel_8(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC);
					else
					{
						if (pixelsize==2) Sobel_16(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC,bits_per_pixel);
						else Sobel_32(psrc_U,dptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,tmp_row_size_U,threshC);
					}
					if (blur_type>=2)
					{
						if (blur_type==2)
						{
							for (int i=0; i<cblurL; i++)
							{
								if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
								else
								{
									if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
									else MarcBlur_HQ<float,float>(wptmp_U,tmp_pitch_U,tmp_height_U,tmp_row_size_U);
								}
							}
						}
						else
						{
							for (int i=0; i<cblurL; i++)
							{
								if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,true,true);
								else
								{
									if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,true,true);
									else MarcBlur_Plane<float,float>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,true,true);
								}
							}
							for (int i=0; i<cblurLr; i++)
							{
								if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,cprocessH,cprocessV);
								else
								{
									if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,cprocessH,cprocessV);
									else MarcBlur_Plane<float,float>(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,blur_type,cprocessH,cprocessV);
								}
							}
						}
					}
					else
					{
						for (int i=0; i<cblurL; i++)
						{
							if (pixelsize==1)
							{
								if (blur_type==1) BlurR2_8(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
								else BlurR6_8(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
							}
							else
							{
								if (pixelsize==2)
								{
									if (blur_type==1) BlurR2_16(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
									else BlurR6_16(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
								}
								else
								{
									if (blur_type==1) BlurR2_32(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
									else BlurR6_32(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,true,true);
								}
							}
						}
						for (int i=0; i<cblurLr; i++)
						{
							if (pixelsize==1)
							{
								if (blur_type==1) BlurR2_8(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
								else BlurR6_8(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
							}
							else
							{
								if (pixelsize==2)
								{
									if (blur_type==1) BlurR2_16(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
									else BlurR6_16(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
								}
								else
								{
									if (blur_type==1) BlurR2_32(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
									else BlurR6_32(wptmp_U,wpdst_U,tmp_pitch_U,dst_pitch_U,tmp_height_U,tmp_row_size_U,cprocessH,cprocessV);
								}
							}
						}
					}
					if (wmode==1) MarcWarp_Plane(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
					else if (pixelsize==1) Warp0_8(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
					else
					{
						if (pixelsize==2) warp0_u16(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
						else Warp0_32(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
					}

					if (mask==1)
					{
						if (pixelsize==1) Sobel_Orig_8_MT(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC,0,src_height_V);
						else
						{
							if (pixelsize==2) Sobel_Orig_16_MT(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC,bits_per_pixel,0,src_height_V);
							else Sobel_Orig_32_MT(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC,0,src_height_V);
						}
					}
					else if (pixelsize==1) Sobel_8(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC);
					else
					{
						if (pixelsize==2) Sobel_16(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC,bits_per_pixel);
						else Sobel_32(psrc_V,dptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,tmp_row_size_V,threshC);
					}
					if (blur_type>=2)
					{
						if (blur_type==2)
						{
							for (int i=0; i<cblurL; i++)
							{
								if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
								else
								{
									if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
									else MarcBlur_HQ<float,float>(wptmp_V,tmp_pitch_V,tmp_height_V,tmp_row_size_V);
								}
							}
						}
						else
						{
							for (int i=0; i<cblurL; i++)
							{
								if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,true,true);
								else
								{
									if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,true,true);
									else MarcBlur_Plane<float,float>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,true,true);
								}
							}
							for (int i=0; i<cblurLr; i++)
							{
								if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,cprocessH,cprocessV);
								else
								{
									if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,cprocessH,cprocessV);
									else MarcBlur_Plane<float,float>(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,blur_type,cprocessH,cprocessV);
								}
							}
						}
					}
					else
					{
						for (int i=0; i<cblurL; i++)
						{
							if (pixelsize==1)
							{
								if (blur_type==1) BlurR2_8(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
								else BlurR6_8(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
							}
							else
							{
								if (pixelsize==2)
								{
									if (blur_type==1) BlurR2_16(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
									else BlurR6_16(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
								}
								else
								{
									if (blur_type==1) BlurR2_32(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
									else BlurR6_32(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,true,true);
								}
							}
						}
						for (int i=0; i<cblurLr; i++)
						{
							if (pixelsize==1)
							{
								if (blur_type==1) BlurR2_8(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
								else BlurR6_8(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
							}
							else
							{
								if (pixelsize==2)
								{
									if (blur_type==1) BlurR2_16(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
									else BlurR6_16(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
								}
								else
								{
									if (blur_type==1) BlurR2_32(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
									else BlurR6_32(wptmp_V,wpdst_V,tmp_pitch_V,dst_pitch_V,tmp_height_V,tmp_row_size_V,cprocessH,cprocessV);
								}
							}
						}
					}
					if (wmode==1) MarcWarp_Plane(psrc_V,ptmp_V,pdst_V,src_pitch_V,tmp_pitch_V,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
					else if (pixelsize==1) Warp0_8(psrc_V,ptmp_V,pdst_V,src_pitch_V,tmp_pitch_V,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
					else
					{
						if (pixelsize==2) warp0_u16(psrc_V,ptmp_V,pdst_V,src_pitch_V,tmp_pitch_V,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
						else Warp0_32(psrc_V,ptmp_V,pdst_V,src_pitch_V,tmp_pitch_V,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
					}
				}
				else
				{
					CopyPlane(src,dst,PLANAR_U,vi);
					CopyPlane(src,dst,PLANAR_V,vi);
				}
				break;
			case 4 :
			case 6 :
				if ((depthC!=0) || (depthVC!=0))
				{
					if (!vi.Is444())
					{
						bool testC;

						if (pixelsize==1) testC=GuideChroma_8(ptmp_Y,dptmp_U,tmp_pitch_Y,tmp_pitch_U,tmp_height_U,tmp_row_size_U,SubW_U,
							SubH_U,cplace_mpeg2_flag);
						else
						{
							if (pixelsize==2) testC=GuideChroma_16(ptmp_Y,dptmp_U,tmp_pitch_Y,tmp_pitch_U,tmp_height_U,tmp_row_size_U >> 1,SubW_U,
								SubH_U,cplace_mpeg2_flag);
							else
							{
								testC=GuideChroma_Test(SubW_U,SubH_U);
								if (testC) GuideChroma_32_MT(ptmp_Y,dptmp_U,tmp_pitch_Y,tmp_pitch_U,tmp_height_U,tmp_row_size_U >> 2,SubW_U,
									SubH_U,cplace_mpeg2_flag,0,tmp_height_U);
							}
						}

						if (!testC) env->ThrowError("aWarpSharp: Unsuported colorspace");
						if (wmode==1)
						{
							MarcWarp_Plane(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
							MarcWarp_Plane(psrc_V,ptmp_U,pdst_V,src_pitch_V,tmp_pitch_U,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
						}
						else if (pixelsize==1)
						{
							Warp0_8(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
							Warp0_8(psrc_V,ptmp_U,pdst_V,src_pitch_V,tmp_pitch_U,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
						}
						else
						{
							if (pixelsize==2)
							{
								warp0_u16(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
								warp0_u16(psrc_V,ptmp_U,pdst_V,src_pitch_V,tmp_pitch_U,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
							}
							else
							{
								Warp0_32(psrc_U,ptmp_U,pdst_U,src_pitch_U,tmp_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
								Warp0_32(psrc_V,ptmp_U,pdst_V,src_pitch_V,tmp_pitch_U,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
							}
						}
					}
					else
					{
						if (wmode==1)
						{
							MarcWarp_Plane(psrc_U,ptmp_Y,pdst_U,src_pitch_U,tmp_pitch_Y,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
							MarcWarp_Plane(psrc_V,ptmp_Y,pdst_V,src_pitch_V,tmp_pitch_Y,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
						}
						else if (pixelsize==1)
						{
							Warp0_8(psrc_U,ptmp_Y,pdst_U,src_pitch_U,tmp_pitch_Y,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
							Warp0_8(psrc_V,ptmp_Y,pdst_V,src_pitch_V,tmp_pitch_Y,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
						}
						else
						{
							if (pixelsize==2)
							{
								warp0_u16(psrc_U,ptmp_Y,pdst_U,src_pitch_U,tmp_pitch_Y,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
								warp0_u16(psrc_V,ptmp_Y,pdst_V,src_pitch_V,tmp_pitch_Y,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
							}
							else
							{
								Warp0_32(psrc_U,ptmp_Y,pdst_U,src_pitch_U,tmp_pitch_Y,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
								Warp0_32(psrc_V,ptmp_Y,pdst_V,src_pitch_V,tmp_pitch_Y,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
							}
						}
					}
				}
				else
				{
					CopyPlane(src,dst,PLANAR_U,vi);
					CopyPlane(src,dst,PLANAR_V,vi);
				}
				break;
			default : break;
		}
	}

	return(dst);
}


aSobel::aSobel(PClip _child, int _thresh, int _chroma, int _threshC,int _mask,uint8_t _threads,bool _sleep, bool negativePrefetch,
	bool _avsp, IScriptEnvironment *env) :
    GenericVideoFilter(_child), thresh(_thresh), chroma(_chroma),threshC(_threshC),mask(_mask),sleep(_sleep),threads(_threads),avsp(_avsp)
{
	grey = vi.IsY();
	isRGBPfamily = vi.IsPlanarRGB() || vi.IsPlanarRGBA();
	isAlphaChannel = vi.IsYUVA() || vi.IsPlanarRGBA();

	pixelsize = (uint8_t)vi.ComponentSize(); // AVS16
	bits_per_pixel = (uint8_t)vi.BitsPerComponent();

	UserId=0;

    if (grey) chroma = 1;

	if (!(vi.IsYUV() && vi.IsPlanar()))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aSobel: Planar YUV input is required");
	}
	if ((thresh<0) || (thresh>255))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aSobel: 'thresh' must be 0..255");
	}
	if ((threshC<0) || (threshC>255))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aSobel: 'threshC' must be 0..255");
	}
	if ((chroma<0) || (chroma>6))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aSobel: 'chroma' must be 0..6");
	}
	if ((mask<0) || (mask>1))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aSobel: 'mask' must be 0,1");
	}

	StaticThreadpoolF=StaticThreadpool;

	for (uint8_t i=0; i<MAX_MT_THREADS; i++)
	{
		MT_Thread[i].pClass=this;
		MT_Thread[i].f_process=0;
		MT_Thread[i].thread_Id=(uint8_t)i;
		MT_Thread[i].pFunc=StaticThreadpoolF;
	}

	const int shift_w = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneWidthSubsampling(PLANAR_U) : 0;
	const int shift_h = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneHeightSubsampling(PLANAR_U) : 0;

	if (vi.height<32) threads_number=1;
	else threads_number=threads;
	
	threads_number=CreateMTData(MT_Data,threads,threads_number,vi.width,vi.height,shift_w,shift_h);

	if (threads_number>1)
	{
		if (!poolInterface->GetUserId(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aSobel: Error with the TheadPool while getting UserId!");
		}
		if (!poolInterface->EnableAllowSeveral(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aSobel: Error with the TheadPool while allowing multiple request on UserId!");
		}
		if (negativePrefetch)
		{
			if (!poolInterface->DisableWaitonRequest(UserId))
			{
				poolInterface->DeAllocateAllThreads(true);
				env->ThrowError("aSobel: Error with the TheadPool while disabling wait on request on UserId!");
			}
		}
	}

	has_at_least_v8=true;
	try { env->CheckVersion(8); } catch (const AvisynthError&) { has_at_least_v8=false; }
}



aSobel::~aSobel()
{
	if (threads_number>1) poolInterface->RemoveUserId(UserId);
	if (threads>1) poolInterface->DeAllocateAllThreads(true);
}


int __stdcall aSobel::SetCacheHints(int cachehints,int frame_range)
{
  switch (cachehints)
  {
  case CACHE_GET_MTMODE :
    return MT_NICE_FILTER;
  default :
    return 0;
  }
}


void aSobel::StaticThreadpool(void *ptr)
{
	Public_MT_Data_Thread *data=(Public_MT_Data_Thread *)ptr;
	aSobel *ptrClass=(aSobel *)data->pClass;

	MT_Data_Info_WarpSharp *mt_data_inf=((MT_Data_Info_WarpSharp *)data->pData)+data->thread_Id;
	
	switch(data->f_process)
	{
		case 1 :
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,
				mt_data_inf->row_size_Y1,ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 2 :
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,
				mt_data_inf->row_size_U1,ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			Sobel_8_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,
				mt_data_inf->row_size_V1,ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
			// 16 bits
		case 4 :
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				ptrClass->thresh,ptrClass->bits_per_pixel,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
		case 5 :
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			Sobel_16_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max,
				mt_data_inf->top,mt_data_inf->bottom);
			break;
			// 32 bits
		case 7 :
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 8 :
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Sobel_32_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// MarcFD's mask
		case 9 :
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 10 :
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				ptrClass->thresh,ptrClass->bits_per_pixel,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 11 :
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				ptrClass->thresh,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 12 :
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Sobel_Orig_8_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 13 :
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Sobel_Orig_16_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,ptrClass->bits_per_pixel,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 14 :
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Sobel_Orig_32_MT((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				ptrClass->threshC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		default : break;
	}
}


PVideoFrame __stdcall aSobel::GetFrame(int n, IScriptEnvironment *env)
{
  PVideoFrame src = child->GetFrame(n, env);
  PVideoFrame dst = (has_at_least_v8)?env->NewVideoFrameP(vi,&src):env->NewVideoFrame(vi,64);

  const int32_t src_pitch_Y = src->GetPitch(PLANAR_Y);
  const int32_t dst_pitch_Y = dst->GetPitch(PLANAR_Y);
  const int32_t src_pitch_U = src->GetPitch(PLANAR_U);
  const int32_t dst_pitch_U = dst->GetPitch(PLANAR_U);
  const int32_t src_pitch_V = src->GetPitch(PLANAR_V);
  const int32_t dst_pitch_V = dst->GetPitch(PLANAR_V);

  const unsigned char *psrc_Y = src->GetReadPtr(PLANAR_Y);
  unsigned char *pdst_Y = dst->GetWritePtr(PLANAR_Y);
  const unsigned char *psrc_U = src->GetReadPtr(PLANAR_U);
  unsigned char *pdst_U = dst->GetWritePtr(PLANAR_U);
  const unsigned char *psrc_V = src->GetReadPtr(PLANAR_V);
  unsigned char *pdst_V = dst->GetWritePtr(PLANAR_V);

  const int32_t src_height_Y = src->GetHeight(PLANAR_Y);
  const int32_t src_height_U = src->GetHeight(PLANAR_U);
  const int32_t src_height_V = src->GetHeight(PLANAR_V);

  const int32_t dst_row_size_Y = dst->GetRowSize(PLANAR_Y);
  const int32_t dst_row_size_U = dst->GetRowSize(PLANAR_U);
  const int32_t dst_row_size_V = dst->GetRowSize(PLANAR_V);

  Public_MT_Data_Thread MT_ThreadGF[MAX_MT_THREADS];
  MT_Data_Info_WarpSharp MT_DataGF[MAX_MT_THREADS];

  memcpy(MT_ThreadGF,MT_Thread,sizeof(MT_Thread));
  memcpy(MT_DataGF,MT_Data,sizeof(MT_Data));

  for(uint8_t i=0; i<threads_number; i++)
	MT_ThreadGF[i].pData=(void *)MT_DataGF;

  int8_t idxPool=-1;

  if (threads_number>1)
  {
	  if ((!poolInterface->RequestThreadPool(UserId,idxPool,threads_number,MT_ThreadGF)) || (idxPool==-1))
		  env->ThrowError("aSobel: Error with the TheadPool while requesting threadpool!");
  }

  if (threads_number>1)
  {

	for(uint8_t i=0; i<threads_number; i++)
	{
		MT_DataGF[i].src_Y1=(void *)psrc_Y;
		MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
		MT_DataGF[i].row_size_Y1=dst_row_size_Y;
		MT_DataGF[i].dst_Y1=(void *)pdst_Y;
		MT_DataGF[i].dst_pitch_Y1=dst_pitch_Y;

		MT_DataGF[i].src_U1=(void *)psrc_U;
		MT_DataGF[i].src_pitch_U1=src_pitch_U;
		MT_DataGF[i].row_size_U1=dst_row_size_U;
		MT_DataGF[i].dst_U1=(void *)pdst_U;
		MT_DataGF[i].dst_pitch_U1=dst_pitch_U;

		MT_DataGF[i].src_V1=(void *)psrc_V;
		MT_DataGF[i].src_pitch_V1=src_pitch_V;
		MT_DataGF[i].row_size_V1=dst_row_size_V;
		MT_DataGF[i].dst_V1=(void *)pdst_V;
		MT_DataGF[i].dst_pitch_V1=dst_pitch_V;

		MT_DataGF[i].src_Y_h=src_height_Y;
		MT_DataGF[i].src_U_h=src_height_U;
		MT_DataGF[i].src_V_h=src_height_V;
	}

	uint8_t f_proc;
	const uint8_t offs_16b=(pixelsize==1) ? 0:((pixelsize==2) ? 3:6);
	const uint8_t offs_orig=pixelsize >> 1; // 0: 8 bits, 1: 16 bits, 2: float

  if (chroma<5)
  {
	  f_proc=(mask==0) ? (1+offs_16b):(9+offs_orig);

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
  }
  else CopyPlane(src,dst,PLANAR_Y,vi);

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 : break;
  case 2 :
    CopyPlane(src,dst,PLANAR_U,vi);
    CopyPlane(src,dst,PLANAR_V,vi);
    break;
  default :
	  f_proc=(mask==0) ? (2+offs_16b):(12+offs_orig);

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    break;
  }

	for(uint8_t i=0; i<threads_number; i++)
		MT_ThreadGF[i].f_process=0;

    poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
  }
  else
  {

  if (chroma<5)
  {
	if (mask!=0)
	{
		if (pixelsize==1) Sobel_Orig_8_MT(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh,0,src_height_Y);
		else
		{
			if (pixelsize==2) Sobel_Orig_16_MT(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh,bits_per_pixel,0,src_height_Y);
			else Sobel_Orig_32_MT(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh,0,src_height_Y);
		}
	}
	else if (pixelsize==1) Sobel_8(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh);
	else
	{
		if (pixelsize==2) Sobel_16(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh,bits_per_pixel);
		else Sobel_32(psrc_Y,pdst_Y,src_pitch_Y,dst_pitch_Y,src_height_Y,dst_row_size_Y,thresh);
	}
  }
  else
    CopyPlane(src,dst,PLANAR_Y,vi);

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 : break;
  case 2 :
    CopyPlane(src,dst,PLANAR_U,vi);
    CopyPlane(src,dst,PLANAR_V,vi);
    break;
  default :
	  if (mask!=0)
	  {
		  if (pixelsize==1)
		  {
			  Sobel_Orig_8_MT(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC,0,src_height_U);
			  Sobel_Orig_8_MT(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC,0,src_height_V);
		  }
		  else
		  {
			  if (pixelsize==2)
			  {
				  Sobel_Orig_16_MT(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC,bits_per_pixel,0,src_height_U);
				  Sobel_Orig_16_MT(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC,bits_per_pixel,0,src_height_V);
			  }
			  else
			  {
				  Sobel_Orig_32_MT(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC,0,src_height_U);
				  Sobel_Orig_32_MT(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC,0,src_height_V);
			  }
		  }
	  }
	  else if (pixelsize==1)
	  {
		  Sobel_8(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC);
		  Sobel_8(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  Sobel_16(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC,bits_per_pixel);
			  Sobel_16(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC,bits_per_pixel);
		  }
		  else
		  {
			  Sobel_32(psrc_U,pdst_U,src_pitch_U,dst_pitch_U,src_height_U,dst_row_size_U,threshC);
			  Sobel_32(psrc_V,pdst_V,src_pitch_V,dst_pitch_V,src_height_V,dst_row_size_V,threshC);
		  }
	  }
    break;
  }

  }

  return dst;
}


aBlur::aBlur(PClip _child, int _blur_level, int _blur_type, int _chroma, int _blur_levelV,
	int _blur_levelC, int _blur_levelVC,uint8_t _threads,bool _sleep, bool negativePrefetch,
	bool _avsp, IScriptEnvironment *env) :
    GenericVideoFilter(_child), blur_level(_blur_level), blur_type(_blur_type), chroma(_chroma),blur_levelV(_blur_levelV),
		blur_levelC(_blur_levelC),blur_levelVC(_blur_levelVC),sleep(_sleep),threads(_threads),avsp(_avsp)
{
	grey = vi.IsY();
	isRGBPfamily = vi.IsPlanarRGB() || vi.IsPlanarRGBA();
	isAlphaChannel = vi.IsYUVA() || vi.IsPlanarRGBA();

	pixelsize = (uint8_t)vi.ComponentSize(); // AVS16
	bits_per_pixel = (uint8_t)vi.BitsPerComponent();

	UserId=0;

	if (grey) chroma = 1;

	if (!(vi.IsYUV() && vi.IsPlanar()))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: Planar YUV input is required");
	}
	if (blur_level<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'blur' must be >=0");
	}
	if (blur_levelV<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'blurV' must be >=0");
	}
	if (blur_levelC<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'blurC' must be >=0");
	}
	if (blur_levelVC<0)
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'blurVC' must be >=0");
	}
	if ((blur_type<0) || (blur_type>4))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'type' must be 0..4");
	}
	if ((blur_type==2) && ((blur_levelV!=blur_level) || (blur_levelVC!=blur_levelC)))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: type=2 is a single 2D filter: 'blurV' must be equal to 'blur' and 'blurVC' to 'blurC'");
	}
	if ((chroma<0) || (chroma>6))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aBlur: 'chroma' must be 0..6");
	}

	StaticThreadpoolF=StaticThreadpool;

	for (uint8_t i=0; i<MAX_MT_THREADS; i++)
	{
		MT_Thread[i].pClass=this;
		MT_Thread[i].f_process=0;
		MT_Thread[i].thread_Id=(uint8_t)i;
		MT_Thread[i].pFunc=StaticThreadpoolF;
	}

	const int shift_w = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneWidthSubsampling(PLANAR_U) : 0;
	const int shift_h = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneHeightSubsampling(PLANAR_U) : 0;

	if (vi.height<32) threads_number=1;
	else threads_number=threads;

	threads_number=CreateMTData(MT_Data,threads,threads_number,vi.width,vi.height,shift_w,shift_h);

	if (threads_number>1)
	{
		if (!poolInterface->GetUserId(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aBlur: Error with the TheadPool while getting UserId!");
		}
		if (!poolInterface->EnableAllowSeveral(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aBlur: Error with the TheadPool while allowing multiple request on UserId!");
		}
		if (negativePrefetch)
		{
			if (!poolInterface->DisableWaitonRequest(UserId))
			{
				poolInterface->DeAllocateAllThreads(true);
				env->ThrowError("aBlur: Error with the TheadPool while disabling wait on request on UserId!");
			}
		}
	}

	has_at_least_v8=true;
	try { env->CheckVersion(8); } catch (const AvisynthError&) { has_at_least_v8=false; }
}



aBlur::~aBlur()
{
	if (threads_number>1) poolInterface->RemoveUserId(UserId);
	if (threads>1) poolInterface->DeAllocateAllThreads(true);
}


int __stdcall aBlur::SetCacheHints(int cachehints,int frame_range)
{
  switch (cachehints)
  {
  case CACHE_GET_MTMODE :
    return MT_NICE_FILTER;
  default :
    return 0;
  }
}


void aBlur::StaticThreadpool(void *ptr)
{
	Public_MT_Data_Thread *data=(Public_MT_Data_Thread *)ptr;

	MT_Data_Info_WarpSharp *mt_data_inf=((MT_Data_Info_WarpSharp *)data->pData)+data->thread_Id;
	
	switch(data->f_process)
	{
		case 1 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 2 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 3 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 4 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 5 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 6 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 7 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 8 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 9 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 10 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 11 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 12 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 13 :
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_8_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 14 :
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_8_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 15 :
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_8_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 16 :
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_8_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 16 bits
		case 25 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 26 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 27 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 28 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 29 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 30 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 31 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 32 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 33 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 34 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 35 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 36 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 37 :
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_16_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 38 :
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_16_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 39 :
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_16_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 40 :
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_16_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 32 bits
		case 49 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 50 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 51 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 52 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 53 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 54 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 55 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 56 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_Y1,(unsigned char *const)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 57 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 58 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 59 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 60 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 61 :
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_32_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 62 :
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR2_32_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 63 :
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_32_MT_H((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 64 :
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_U1,(unsigned char *const)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			BlurR6_32_MT_V((unsigned char *const)mt_data_inf->src_V1,(unsigned char *const)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
				// MarcFD blurs (type 2 is not threaded), 65-88: all the steps, 89-112: the steps of the passes done in only one direction (processH/processV)
		case 65 :
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 66 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 67 :
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 68 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 69 :
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 70 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 71 :
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 72 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 73 :
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 74 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 75 :
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 76 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 77 :
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 78 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 79 :
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 80 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 81 :
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 82 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 83 :
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 84 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				true,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 85 :
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 86 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 87 :
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 88 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				true,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// Same, for the passes done in only one direction
		case 89 :
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 90 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 91 :
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 92 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 93 :
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 94 :
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 95 :
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<uint8_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 96 :
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<uint8_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 97 :
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 98 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 99 :
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 100 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 101 :
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 102 :
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 103 :
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<uint16_t,int32_t>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 104 :
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<uint16_t,int32_t>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 105 :
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 106 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 107 :
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_Y1,(unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processH,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 108 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_Y1,(const unsigned char *)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->dst_pitch_Y1,mt_data_inf->src_Y_h,mt_data_inf->row_size_Y1,
				mt_data_inf->processV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 109 :
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H6_MT<float,float>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 110 :
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V7_MT<float,float>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 111 :
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_U1,(unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_H2_MT<float,float>((const unsigned char *)mt_data_inf->src_V1,(unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessH,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 112 :
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_U1,(const unsigned char *)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_U1,mt_data_inf->dst_pitch_U1,mt_data_inf->src_U_h,mt_data_inf->row_size_U1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcBlur_V2_MT<float,float>((unsigned char *)mt_data_inf->src_V1,(const unsigned char *)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->dst_pitch_V1,mt_data_inf->src_V_h,mt_data_inf->row_size_V1,
				mt_data_inf->cprocessV,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		default : break;
	}
}


PVideoFrame __stdcall aBlur::GetFrame(int n, IScriptEnvironment *env)
{
  PVideoFrame src = child->GetFrame(n,env);
  PVideoFrame tmp = (has_at_least_v8)?env->NewVideoFrameP(vi,&src):env->NewVideoFrame(vi,64);
  env->MakeWritable(&src);

  const int32_t src_pitch_Y = src->GetPitch(PLANAR_Y);
  const int32_t tmp_pitch_Y = tmp->GetPitch(PLANAR_Y);
  const int32_t src_pitch_U = src->GetPitch(PLANAR_U);
  const int32_t tmp_pitch_U = tmp->GetPitch(PLANAR_U);
  const int32_t src_pitch_V = src->GetPitch(PLANAR_V);
  const int32_t tmp_pitch_V = tmp->GetPitch(PLANAR_V);

  unsigned char *const wpsrc_Y = src->GetWritePtr(PLANAR_Y);
  unsigned char *const wptmp_Y= tmp->GetWritePtr(PLANAR_Y);
  unsigned char *const wpsrc_U = src->GetWritePtr(PLANAR_U);
  unsigned char *const wptmp_U= tmp->GetWritePtr(PLANAR_U);
  unsigned char *const wpsrc_V = src->GetWritePtr(PLANAR_V);
  unsigned char *const wptmp_V= tmp->GetWritePtr(PLANAR_V);

  const int32_t src_height_Y = src->GetHeight(PLANAR_Y);
  const int32_t src_height_U = src->GetHeight(PLANAR_U);
  const int32_t src_height_V = src->GetHeight(PLANAR_V);

  const int32_t src_row_size_Y = src->GetRowSize(PLANAR_Y);
  const int32_t src_row_size_U = src->GetRowSize(PLANAR_U);
  const int32_t src_row_size_V = src->GetRowSize(PLANAR_V);
 
  const int blurL=min(blur_level,blur_levelV);
  const int blurLr=max(blur_level,blur_levelV)-blurL;
  const bool processH=blur_level>blurL,processV=blur_levelV>blurL;

  const int cblurL=min(blur_levelC,blur_levelVC);
  const int cblurLr=max(blur_levelC,blur_levelVC)-cblurL;
  const bool cprocessH=blur_levelC>cblurL,cprocessV=blur_levelVC>cblurL;

  Public_MT_Data_Thread MT_ThreadGF[MAX_MT_THREADS];
  MT_Data_Info_WarpSharp MT_DataGF[MAX_MT_THREADS];

  memcpy(MT_ThreadGF,MT_Thread,sizeof(MT_Thread));
  memcpy(MT_DataGF,MT_Data,sizeof(MT_Data));

  for(uint8_t i=0; i<threads_number; i++)
	MT_ThreadGF[i].pData=MT_DataGF;

  int8_t idxPool=-1;

  if (threads_number>1)
  {
	  if ((!poolInterface->RequestThreadPool(UserId,idxPool,threads_number,MT_ThreadGF)) || (idxPool==-1))
		  env->ThrowError("aBlur: Error with the TheadPool while requesting threadpool!");
  }

  if (threads_number>1)
  {

	for(uint8_t i=0; i<threads_number; i++)
	{
		MT_DataGF[i].src_Y1=(void *)wpsrc_Y;
		MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
		MT_DataGF[i].row_size_Y1=src_row_size_Y;
		MT_DataGF[i].dst_Y1=(void *)wptmp_Y;
		MT_DataGF[i].dst_pitch_Y1=tmp_pitch_Y;

		MT_DataGF[i].src_U1=(void *)wpsrc_U;
		MT_DataGF[i].src_pitch_U1=src_pitch_U;
		MT_DataGF[i].row_size_U1=src_row_size_U;
		MT_DataGF[i].dst_U1=(void *)wptmp_U;
		MT_DataGF[i].dst_pitch_U1=tmp_pitch_U;

		MT_DataGF[i].src_V1=(void *)wpsrc_V;
		MT_DataGF[i].src_pitch_V1=src_pitch_V;
		MT_DataGF[i].row_size_V1=src_row_size_V;
		MT_DataGF[i].dst_V1=(void *)wptmp_V;
		MT_DataGF[i].dst_pitch_V1=tmp_pitch_V;

		MT_DataGF[i].src_Y_h=src_height_Y;
		MT_DataGF[i].src_U_h=src_height_U;
		MT_DataGF[i].src_V_h=src_height_V;

		MT_DataGF[i].processH=processH;
		MT_DataGF[i].processV=processV;
		MT_DataGF[i].cprocessH=cprocessH;
		MT_DataGF[i].cprocessV=cprocessV;
	}

	  uint8_t f_proc;
	  const uint8_t offs_16b=(pixelsize==1) ? 0:((pixelsize==2) ? 24:48);

  if ((chroma<5) && (blur_type>=2))
  {
	  if (blur_type==2)
	  {
		for (int i=0; i<blurL; i++)
		{
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
				else MarcBlur_HQ<float,float>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
			}
		}
	  }
	  else
	  {
		const uint8_t base=(uint8_t)(65+8*(pixelsize>>1)+((blur_type==3) ? 2:0)+0);

		for (int i=0; i<blurL; i++)
		{
			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process=base;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process++;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
		}
		for (int i=0; i<blurLr; i++)
		{
			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process=base+24;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process++;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
		}
	  }
  }
  else if (chroma<5)
  {
	  f_proc=(blur_type==1) ? (1+offs_16b):(3+offs_16b);

	for (int i=0; i<blurL; i++)
	{
		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=f_proc;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process++;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	}

	  f_proc=(blur_type==1) ? (5+offs_16b):(7+offs_16b);

	for (int i=0; i<blurLr; i++)
	{
		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=f_proc;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process++;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	}
  }
  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(src,PLANAR_U,0x80,vi);
		  SetPlane(src,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(src,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(src,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(src,PLANAR_U,0.0f,vi);
			  SetPlane_32(src,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 :
  case 2 :
    break;
  default :
	if (blur_type>=2)
	{
	  if (blur_type==2)
	  {
		for (int i=0; i<cblurL; i++)
		{
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
				else MarcBlur_HQ<float,float>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
			}
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
				else MarcBlur_HQ<float,float>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
			}
		}
	  }
	  else
	  {
		const uint8_t base=(uint8_t)(65+8*(pixelsize>>1)+((blur_type==3) ? 2:0)+4);

		for (int i=0; i<cblurL; i++)
		{
			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process=base;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process++;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
		}
		for (int i=0; i<cblurLr; i++)
		{
			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process=base+24;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

			for(uint8_t j=0; j<threads_number; j++)
				MT_ThreadGF[j].f_process++;
			if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
		}
	  }
		break;
	}
	  f_proc=(blur_type==1) ? (9+offs_16b):(11+offs_16b);

	for (int i=0; i<cblurL; i++)
	{
		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=f_proc;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process++;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	}

	  f_proc=(blur_type==1) ? (13+offs_16b):(15+offs_16b);

	for (int i=0; i<cblurLr; i++)
	{
		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process=f_proc;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);

		for(uint8_t i=0; i<threads_number; i++)
			MT_ThreadGF[i].f_process++;
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	}
    break;
  }

	for(uint8_t i=0; i<threads_number; i++)
		MT_ThreadGF[i].f_process=0;

    poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
  }
  else
  {

  if ((chroma<5) && (blur_type>=2))
  {
	if (blur_type==2)
	{
		for (int i=0; i<blurL; i++)
		{
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
				else MarcBlur_HQ<float,float>(wpsrc_Y,src_pitch_Y,src_height_Y,src_row_size_Y);
			}
		}
	}
	else
	{
		for (int i=0; i<blurL; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,true,true);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,true,true);
				else MarcBlur_Plane<float,float>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,true,true);
			}
		}
		for (int i=0; i<blurLr; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,processH,processV);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,processH,processV);
				else MarcBlur_Plane<float,float>(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,blur_type,processH,processV);
			}
		}
	}
  }
  else if (chroma<5)
  {
	for (int i=0; i<blurL; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
			else BlurR6_8(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
				else BlurR6_16(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
				else BlurR6_32(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,true,true);
			}
		}
	}
	for (int i=0; i<blurLr; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
			else BlurR6_8(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
				else BlurR6_16(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
				else BlurR6_32(wpsrc_Y,wptmp_Y,src_pitch_Y,tmp_pitch_Y,src_height_Y,src_row_size_Y,processH,processV);
			}
		}
	}
  }
  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(src,PLANAR_U,0x80,vi);
		  SetPlane(src,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(src,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(src,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(src,PLANAR_U,0.0f,vi);
			  SetPlane_32(src,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 :
  case 2 :
    break;
  default :
	if (blur_type>=2)
	{
	if (blur_type==2)
	{
		for (int i=0; i<cblurL; i++)
		{
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
				else MarcBlur_HQ<float,float>(wpsrc_U,src_pitch_U,src_height_U,src_row_size_U);
			}
			if (pixelsize==1) MarcBlur_HQ<uint8_t,int32_t>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
			else
			{
				if (pixelsize==2) MarcBlur_HQ<uint16_t,int32_t>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
				else MarcBlur_HQ<float,float>(wpsrc_V,src_pitch_V,src_height_V,src_row_size_V);
			}
		}
	}
	else
	{
		for (int i=0; i<cblurL; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,true,true);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,true,true);
				else MarcBlur_Plane<float,float>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,true,true);
			}
		}
		for (int i=0; i<cblurLr; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,cprocessH,cprocessV);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,cprocessH,cprocessV);
				else MarcBlur_Plane<float,float>(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,blur_type,cprocessH,cprocessV);
			}
		}
		for (int i=0; i<cblurL; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,true,true);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,true,true);
				else MarcBlur_Plane<float,float>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,true,true);
			}
		}
		for (int i=0; i<cblurLr; i++)
		{
			if (pixelsize==1) MarcBlur_Plane<uint8_t,int32_t>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,cprocessH,cprocessV);
			else
			{
				if (pixelsize==2) MarcBlur_Plane<uint16_t,int32_t>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,cprocessH,cprocessV);
				else MarcBlur_Plane<float,float>(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,blur_type,cprocessH,cprocessV);
			}
		}
	}
		break;
	}
	for (int i=0; i<cblurL; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
			else BlurR6_8(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
				else BlurR6_16(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
				else BlurR6_32(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,true,true);
			}
		}
	}
	for (int i=0; i<cblurLr; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
			else BlurR6_8(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
				else BlurR6_16(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
				else BlurR6_32(wpsrc_U,wptmp_U,src_pitch_U,tmp_pitch_U,src_height_U,src_row_size_U,cprocessH,cprocessV);
			}
		}
	}
	for (int i=0; i<cblurL; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
			else BlurR6_8(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
				else BlurR6_16(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
				else BlurR6_32(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,true,true);
			}
		}
	}
	for (int i=0; i<cblurLr; i++)
	{
		if (pixelsize==1)
		{
			if (blur_type==1) BlurR2_8(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
			else BlurR6_8(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
		}
		else
		{
			if (pixelsize==2)
			{
				if (blur_type==1) BlurR2_16(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
				else BlurR6_16(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
			}
			else
			{
				if (blur_type==1) BlurR2_32(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
				else BlurR6_32(wpsrc_V,wptmp_V,src_pitch_V,tmp_pitch_V,src_height_V,src_row_size_V,cprocessH,cprocessV);
			}
		}
	}
    break;
  }

  }

  return src;
}


aWarp::aWarp(PClip _child, PClip _edges, int _depth, int _chroma, int _depthC, bool _cplace_mpeg2_flag,
	int _depthV, int _depthVC,int _wmode,uint8_t _threads,bool _sleep, bool negativePrefetch,
	bool _avsp, IScriptEnvironment *env) :
    GenericVideoFilter(_child), edges(_edges), depth(_depth), chroma(_chroma), depthC(_depthC), cplace_mpeg2_flag(_cplace_mpeg2_flag),
		depthV(_depthV),depthVC(_depthVC),wmode(_wmode),sleep(_sleep),threads(_threads),avsp(_avsp)
{
    const VideoInfo &vi2 = edges->GetVideoInfo();

	grey = vi.IsY();
	isRGBPfamily = vi.IsPlanarRGB() || vi.IsPlanarRGBA();
	isAlphaChannel = vi.IsYUVA() || vi.IsPlanarRGBA();

	pixelsize = (uint8_t)vi.ComponentSize(); // AVS16
	bits_per_pixel = (uint8_t)vi.BitsPerComponent();

	UserId=0;

    if (grey) chroma = 1;

	if (!(vi.IsYUV() && vi.IsPlanar() && vi2.IsYUV() && vi2.IsPlanar()))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: Planar YUV input is required");
	}
	if ((depth<-128) || (depth>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'depth' must be -128..127");
	}
	if ((depthC<-128) || (depthC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'depthC' must be -128..127");
	}
	if ((chroma<0) || (chroma>6))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'chroma' must be 0..6");
	}
	if ((depthV<-128) || (depthV>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'depthV' must be -128..127");
	}
	if ((depthVC<-128) || (depthVC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'depthVC' must be -128..127");
	}
	if ((wmode<0) || (wmode>1))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: 'wmode' must be 0,1");
	}

    if ((vi.width!=vi2.width) || (vi.height!=vi2.height))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: both sources must have the same width and height");
	}
    if (!vi.IsSameColorspace(vi2))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp: both sources must have the same colorspace");
	}

	StaticThreadpoolF=StaticThreadpool;

	for (uint8_t i=0; i<MAX_MT_THREADS; i++)
	{
		MT_Thread[i].pClass=this;
		MT_Thread[i].f_process=0;
		MT_Thread[i].thread_Id=(uint8_t)i;
		MT_Thread[i].pFunc=StaticThreadpoolF;
	}

	const int shift_w = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneWidthSubsampling(PLANAR_U) : 0;
	const int shift_h = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneHeightSubsampling(PLANAR_U) : 0;

	if (vi.height<32) threads_number=1;
	else threads_number=threads;

	threads_number=CreateMTData(MT_Data,threads,threads_number,vi.width,vi.height,shift_w,shift_h);

	if (threads_number>1)
	{
		if (!poolInterface->GetUserId(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarp: Error with the TheadPool while getting UserId!");
		}
		if (!poolInterface->EnableAllowSeveral(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarp: Error with the TheadPool while allowing multiple request on UserId!");
		}
		if (negativePrefetch)
		{
			if (!poolInterface->DisableWaitonRequest(UserId))
			{
				poolInterface->DeAllocateAllThreads(true);
				env->ThrowError("aWarp: Error with the TheadPool while disabling wait on request on UserId!");
			}
		}
	}

	has_at_least_v8=true;
	try { env->CheckVersion(8); } catch (const AvisynthError&) { has_at_least_v8=false; }
}



aWarp::~aWarp()
{
	if (threads_number>1) poolInterface->RemoveUserId(UserId);
	if (threads>1) poolInterface->DeAllocateAllThreads(true);
}


int __stdcall aWarp::SetCacheHints(int cachehints,int frame_range)
{
  switch (cachehints)
  {
  case CACHE_GET_MTMODE :
    return MT_NICE_FILTER;
  default :
    return 0;
  }
}


void aWarp::StaticThreadpool(void *ptr)
{
	Public_MT_Data_Thread *data=(Public_MT_Data_Thread *)ptr;
	aWarp *ptrClass=(aWarp *)data->pClass;

	MT_Data_Info_WarpSharp *mt_data_inf=((MT_Data_Info_WarpSharp *)data->pData)+data->thread_Id;
	
	switch(data->f_process)
	{
		case 1 :
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,mt_data_inf->row_size_Y1,
				mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 2 :
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 4 :
			GuideChroma_8_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 5 :
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 7 :
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 16 bits
		case 9 :
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 1,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,ptrClass->bits_per_pixel,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 10 :
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 12 :
			GuideChroma_16_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2 >> 1,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 13 :
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 15 :
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp0_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 32 bits float
		case 17 :
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 2,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 18 :
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 20 :
			GuideChroma_32_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2 >> 2,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 21 :
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 23 :
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp0_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// MarcFD warp (wmode=1), 8 bits, 16 bits, float
		case 25 :
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,8,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 26 :
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 27 :
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 28 :
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint8_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,8,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 29 :
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 1,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 30 :
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 31 :
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 32 :
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_MT<uint16_t>((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 33 :
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 2,mt_data_inf->dst_Y_h,ptrClass->depth*256,ptrClass->depthV*256,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 34 :
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 35 :
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 36 :
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			MarcWarp_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC*256,ptrClass->depthVC*256,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		default : break;
	}
}


PVideoFrame __stdcall aWarp::GetFrame(int n, IScriptEnvironment *env)
{
  PVideoFrame src = child->GetFrame(n, env);
  PVideoFrame edg = edges->GetFrame(n, env);
  PVideoFrame dst = (has_at_least_v8)?env->NewVideoFrameP(vi,&src):env->NewVideoFrame(vi,64);

  const int32_t src_pitch_Y = src->GetPitch(PLANAR_Y);
  const int32_t edg_pitch_Y = edg->GetPitch(PLANAR_Y);
  const int32_t dst_pitch_Y = dst->GetPitch(PLANAR_Y);
  const int32_t src_pitch_U = src->GetPitch(PLANAR_U);
  int32_t edg_pitch_U = edg->GetPitch(PLANAR_U);
  const int32_t dst_pitch_U = dst->GetPitch(PLANAR_U);
  const int32_t src_pitch_V = src->GetPitch(PLANAR_V);
  const int32_t edg_pitch_V = edg->GetPitch(PLANAR_V);
  const int32_t dst_pitch_V = dst->GetPitch(PLANAR_V);

  const unsigned char *psrc_Y = src->GetReadPtr(PLANAR_Y);
  const unsigned char *pedg_Y = edg->GetReadPtr(PLANAR_Y);
  unsigned char *pdst_Y = dst->GetWritePtr(PLANAR_Y);

  const unsigned char *psrc_U = src->GetReadPtr(PLANAR_U);
  const unsigned char *pedg_U = edg->GetReadPtr(PLANAR_U);
  unsigned char *dpedg_U = edg->GetWritePtr(PLANAR_U);
  unsigned char *pdst_U = dst->GetWritePtr(PLANAR_U);

  const unsigned char *psrc_V = src->GetReadPtr(PLANAR_V);
  const unsigned char *pedg_V = edg->GetReadPtr(PLANAR_V);
  unsigned char *pdst_V = dst->GetWritePtr(PLANAR_V);

  const int SubH_U = vi.IsY() ? 0:vi.GetPlaneHeightSubsampling(PLANAR_U);
  const int SubW_U = vi.IsY() ? 0:vi.GetPlaneWidthSubsampling(PLANAR_U);

  const int32_t dst_height_Y = dst->GetHeight(PLANAR_Y);
  const int32_t dst_height_U = dst->GetHeight(PLANAR_U);
  const int32_t dst_height_V = dst->GetHeight(PLANAR_V);
  const int32_t dst_row_size_Y = dst->GetRowSize(PLANAR_Y);
  const int32_t dst_row_size_U = dst->GetRowSize(PLANAR_U);
  const int32_t dst_row_size_V = dst->GetRowSize(PLANAR_V);

  const int32_t edg_height_UV = edg->GetHeight(PLANAR_U);
  const int32_t edg_width_UV = edg->GetRowSize(PLANAR_U);

  Public_MT_Data_Thread MT_ThreadGF[MAX_MT_THREADS];
  MT_Data_Info_WarpSharp MT_DataGF[MAX_MT_THREADS];

  memcpy(MT_ThreadGF,MT_Thread,sizeof(MT_Thread));
  memcpy(MT_DataGF,MT_Data,sizeof(MT_Data));

  for(uint8_t i=0; i<threads_number; i++)
	MT_ThreadGF[i].pData=(void *)MT_DataGF;

  int8_t idxPool=-1;

  if (threads_number>1)
  {
	  if ((!poolInterface->RequestThreadPool(UserId,idxPool,threads_number,MT_ThreadGF)) || (idxPool==-1))
		  env->ThrowError("aWarp: Error with the TheadPool while requesting threadpool!");
  }

  if (threads_number>1)
  {

	for(uint8_t i=0; i<threads_number; i++)
	{
		MT_DataGF[i].src_Y1=(void *)psrc_Y;
		MT_DataGF[i].src_Y2=(void *)pedg_Y;
		MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
		MT_DataGF[i].src_pitch_Y2=edg_pitch_Y;
		MT_DataGF[i].row_size_Y1=dst_row_size_Y;
		MT_DataGF[i].dst_Y1=(void *)pdst_Y;
		MT_DataGF[i].dst_pitch_Y1=dst_pitch_Y;

		MT_DataGF[i].src_U1=(void *)psrc_U;
		MT_DataGF[i].src_U2=(void *)pedg_U;
		MT_DataGF[i].src_pitch_U1=src_pitch_U;
		MT_DataGF[i].src_pitch_U2=edg_pitch_U;
		MT_DataGF[i].row_size_U1=dst_row_size_U;
		MT_DataGF[i].row_size_U2=edg_width_UV;
		MT_DataGF[i].dst_U1=(void *)dpedg_U;
		MT_DataGF[i].dst_U2=(void *)pdst_U;
		MT_DataGF[i].dst_pitch_U1=dst_pitch_U;

		MT_DataGF[i].src_V1=(void *)psrc_V;
		MT_DataGF[i].src_V2=(void *)pedg_V;
		MT_DataGF[i].src_pitch_V1=src_pitch_V;
		MT_DataGF[i].src_pitch_V2=edg_pitch_V;
		MT_DataGF[i].row_size_V1=dst_row_size_V;
		MT_DataGF[i].dst_V1=(void *)pdst_V;
		MT_DataGF[i].dst_pitch_V1=dst_pitch_V;

		MT_DataGF[i].src_U_h=edg_height_UV;
		MT_DataGF[i].dst_Y_h=dst_height_Y;
		MT_DataGF[i].dst_U_h=dst_height_U;
		MT_DataGF[i].dst_V_h=dst_height_V;

		MT_DataGF[i].SubW_U=SubW_U;
		MT_DataGF[i].SubH_U=SubH_U;
	}

	uint8_t f_proc;
	const uint8_t offs_16b=(pixelsize==1) ? 0:((pixelsize==2) ? 8:16);
	const uint8_t offs_wm=(pixelsize==1) ? 25:((pixelsize==2) ? 29:33);

  if ((chroma<5) && ((depth!=0) || (depthV!=0)))
  {
	  f_proc=(wmode==0) ? (1+offs_16b):(offs_wm+0);

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
  }
  else
    CopyPlane(src,dst,PLANAR_Y,vi);

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 : break;
  case 2 :
    CopyPlane(src,dst,PLANAR_U,vi);
    CopyPlane(src,dst,PLANAR_V,vi);
    break;
  case 3 :
  case 5 :
	  if ((depthC!=0) || (depthVC!=0))
	  {
		  f_proc=(wmode==0) ? (2+offs_16b):(offs_wm+1);

		  for(uint8_t i=0; i<threads_number; i++)
			  MT_ThreadGF[i].f_process=f_proc;
		  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	  }
	  else
	  {
			CopyPlane(src,dst,PLANAR_U,vi);
			CopyPlane(src,dst,PLANAR_V,vi);
	  }
    break;
  case 4 :
  case 6 :
	   if ((depthC!=0) || (depthVC!=0))
	   {
    if (!vi.Is444())
    {
	  if (!GuideChroma_Test(SubW_U,SubH_U)) env->ThrowError("aWarp: Unsuported colorspace");

      if (edg->IsWritable())
	  {
		  f_proc=4+offs_16b;

		  for(uint8_t i=0; i<threads_number; i++)
			  MT_ThreadGF[i].f_process=f_proc;
		  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	  }
      else
      {
        PVideoFrame tmp = env->NewVideoFrame(vi,64);

		unsigned char *dptmp_U = tmp->GetWritePtr(PLANAR_U);

		edg_pitch_U = tmp->GetPitch(PLANAR_U);
		pedg_U = tmp->GetReadPtr(PLANAR_U);
		
		f_proc=4+offs_16b;

		for(uint8_t i=0; i<threads_number; i++)
		{
			MT_ThreadGF[i].f_process=f_proc;

			MT_DataGF[i].dst_U1=(void *)dptmp_U;
			MT_DataGF[i].src_U2=(void *)pedg_U;
			MT_DataGF[i].src_pitch_U2=edg_pitch_U;
		}
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
      }

	  f_proc=(wmode==0) ? (5+offs_16b):(offs_wm+2);

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    }
    else
    {
	  f_proc=(wmode==0) ? (7+offs_16b):(offs_wm+3);

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    }
	   }
	   else
	   {
		    CopyPlane(src,dst,PLANAR_U,vi);
			CopyPlane(src,dst,PLANAR_V,vi);
	   }
    break;
  default : break;
  }

	for(uint8_t i=0; i<threads_number; i++)
		MT_ThreadGF[i].f_process=0;

    poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
  }
  else
  {

  if ((chroma<5) && ((depth!=0) || (depthV!=0)))
  {
	  if (wmode==1)
		  MarcWarp_Plane(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y,dst_height_Y,depth,depthV,pixelsize,bits_per_pixel);
	  else if (pixelsize==1)
		  Warp0_8(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y,dst_height_Y,depth,depthV);
	  else
	  {
		  if (pixelsize==2)
			  warp0_u16(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 1,dst_height_Y,depth,depthV,bits_per_pixel);
		  else
			  Warp0_32(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 2,dst_height_Y,depth,depthV);
	  }
  }
  else
    CopyPlane(src,dst,PLANAR_Y,vi);

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 : break;
  case 2 :
    CopyPlane(src,dst,PLANAR_U,vi);
    CopyPlane(src,dst,PLANAR_V,vi);
    break;
  case 3 :
  case 5 :
	  if ((depthC!=0) || (depthVC!=0))
	  {
		  if (wmode==1)
		  {
		  	MarcWarp_Plane(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
		  	MarcWarp_Plane(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
		  }
		  else if (pixelsize==1)
		  {
			  Warp0_8(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
			  Warp0_8(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
		  }
		  else
		  {
			  if (pixelsize==2)
			  {
				  warp0_u16(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U,
					  depthC,depthVC,bits_per_pixel);
				  warp0_u16(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V >> 1,dst_height_V,
					  depthC,depthVC,bits_per_pixel);
			  }
			  else
			  {
				  Warp0_32(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U,
					  depthC,depthVC);
				  Warp0_32(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V >> 2,dst_height_V,
					  depthC,depthVC);
			  }
		  }
	  }
	  else
	  {
			CopyPlane(src,dst,PLANAR_U,vi);
			CopyPlane(src,dst,PLANAR_V,vi);
	  }
    break;
  case 4 :
  case 6 :
	   if ((depthC!=0) || (depthVC!=0))
	   {
    if (!vi.Is444())
    {
      if (edg->IsWritable())
	  {
		  bool TestC;

		  if (pixelsize==1) TestC=GuideChroma_8(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV,SubW_U,
			  SubH_U,cplace_mpeg2_flag);
		  else
		  {
			  if (pixelsize==2) TestC=GuideChroma_16(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV >> 1,SubW_U,
				  SubH_U,cplace_mpeg2_flag);
			  else
			  {
				  TestC=GuideChroma_Test(SubW_U,SubH_U);
				  if (TestC) GuideChroma_32_MT(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV >> 2,SubW_U,
					  SubH_U,cplace_mpeg2_flag,0,edg_height_UV);
			  }
		  }

		  if (!TestC) env->ThrowError("aWarp: Unsuported colorspace");
	  }
      else
      {
        PVideoFrame tmp = env->NewVideoFrame(vi,64);

		const int32_t tmp_pitch_U = tmp->GetPitch(PLANAR_U);
		unsigned char *dptmp_U = tmp->GetWritePtr(PLANAR_U);
		const int32_t tmp_height_UV = tmp->GetHeight(PLANAR_U);
		const int32_t tmp_width_UV = tmp->GetRowSize(PLANAR_U);

		bool TestC;

		if (pixelsize==1) TestC=GuideChroma_8(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV,SubW_U,
			SubH_U,cplace_mpeg2_flag);
		else
		{
			if (pixelsize==2) TestC=GuideChroma_16(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV >> 1,SubW_U,
				SubH_U,cplace_mpeg2_flag);
			else
			{
				TestC=GuideChroma_Test(SubW_U,SubH_U);
				if (TestC) GuideChroma_32_MT(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV >> 2,SubW_U,
					SubH_U,cplace_mpeg2_flag,0,tmp_height_UV);
			}
		}

		if (!TestC) env->ThrowError("aWarp: Unsuported colorspace");

		pedg_U = tmp->GetReadPtr(PLANAR_U);
		edg_pitch_U = tmp_pitch_U;
      }
	  if (wmode==1)
	  {
	  	MarcWarp_Plane(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
	  	MarcWarp_Plane(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
	  }
	  else if (pixelsize==1)
	  {
		  Warp0_8(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
		  Warp0_8(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  warp0_u16(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U,
				  depthC,depthVC,bits_per_pixel);
			  warp0_u16(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V >> 1,dst_height_V,
				  depthC,depthVC,bits_per_pixel);
		  }
		  else
		  {
			  Warp0_32(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U,
				  depthC,depthVC);
			  Warp0_32(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V >> 2,dst_height_V,
				  depthC,depthVC);
		  }
	  }
    }
    else
    {
		if (wmode==1)
		{
			MarcWarp_Plane(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC,pixelsize,bits_per_pixel);
			MarcWarp_Plane(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC,pixelsize,bits_per_pixel);
		}
		else if (pixelsize==1)
		{
			Warp0_8(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
			Warp0_8(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
		}
		else
		{
			if (pixelsize==2)
			{
				warp0_u16(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U >> 1,dst_height_U,
				depthC,depthVC,bits_per_pixel);
				warp0_u16(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V >> 1,dst_height_V,
				depthC,depthVC,bits_per_pixel);
			}
			else
			{
				Warp0_32(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U >> 2,dst_height_U,
				depthC,depthVC);
				Warp0_32(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V >> 2,dst_height_V,
				depthC,depthVC);
			}
		}
    }
	   }
	   else
	   {
		    CopyPlane(src,dst,PLANAR_U,vi);
			CopyPlane(src,dst,PLANAR_V,vi);
	   }
    break;
  default : break;
  }

  }

  return dst;
}


aWarp4::aWarp4(PClip _child, PClip _edges, int _depth, int _chroma, int _depthC, bool _cplace_mpeg2_flag,
	int _depthV, int _depthVC,uint8_t _threads,bool _sleep, bool negativePrefetch,
	bool _avsp, IScriptEnvironment *env) :
    GenericVideoFilter(_child), edges(_edges), depth(_depth), chroma(_chroma), depthC(_depthC), cplace_mpeg2_flag(_cplace_mpeg2_flag),
		depthV(_depthV),depthVC(_depthVC),sleep(_sleep),threads(_threads),avsp(_avsp)
{
    const VideoInfo &vi2 = edges->GetVideoInfo();

	grey = vi.IsY();
	isRGBPfamily = vi.IsPlanarRGB() || vi.IsPlanarRGBA();
	isAlphaChannel = vi.IsYUVA() || vi.IsPlanarRGBA();

	pixelsize = (uint8_t)vi.ComponentSize(); // AVS16
	bits_per_pixel = (uint8_t)vi.BitsPerComponent();

	UserId=0;

    if (grey) chroma = 1;

	if (!(vi.IsYUV() && vi.IsPlanar() && vi2.IsYUV() && vi2.IsPlanar()))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: Planar YUV input is required");
	}
	if ((depth<-128) || (depth>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: 'depth' must be -128..127");
	}
	if ((depthC<-128) || (depthC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: 'depthC' must be -128..127");
	}
	if ((chroma<0) || (chroma>6))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: 'chroma' must be 0..6");
	}
	if ((depthV<-128) || (depthV>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: 'depthV' must be -128..127");
	}
	if ((depthVC<-128) || (depthVC>127))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: 'depthVC' must be -128..127");
	}

    if ((vi.width!=(vi2.width<<2)) || (vi.height!=(vi2.height<<2)))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: first source must be excatly 4 times width and height of second source");
	}

	if (!vi.IsSameColorspace(vi2))
	{
		if (threads>1) poolInterface->DeAllocateAllThreads(true);
		env->ThrowError("aWarp4: both sources must have the colorspace");
	}

    vi=vi2;

	StaticThreadpoolF=StaticThreadpool;

	for (uint8_t i=0; i<MAX_MT_THREADS; i++)
	{
		MT_Thread[i].pClass=this;
		MT_Thread[i].f_process=0;
		MT_Thread[i].thread_Id=(uint8_t)i;
		MT_Thread[i].pFunc=StaticThreadpoolF;
	}

	const int shift_w = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneWidthSubsampling(PLANAR_U) : 0;
	const int shift_h = (!grey && vi.IsPlanar() && !isRGBPfamily) ? vi.GetPlaneHeightSubsampling(PLANAR_U) : 0;

	if (vi.height<32) threads_number=1;
	else threads_number=threads;

	threads_number=CreateMTData(MT_Data,threads,threads_number,vi.width,vi.height,shift_w,shift_h);

	if (threads_number>1)
	{
		if (!poolInterface->GetUserId(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarp4: Error with the TheadPool while getting UserId!");
		}
		if (!poolInterface->EnableAllowSeveral(UserId))
		{
			poolInterface->DeAllocateAllThreads(true);
			env->ThrowError("aWarp4: Error with the TheadPool while allowing multiple request on UserId!");
		}
		if (negativePrefetch)
		{
			if (!poolInterface->DisableWaitonRequest(UserId))
			{
				poolInterface->DeAllocateAllThreads(true);
				env->ThrowError("aWarp4: Error with the TheadPool while disabling wait on request on UserId!");
			}
		}
	}

	has_at_least_v8=true;
	try { env->CheckVersion(8); } catch (const AvisynthError&) { has_at_least_v8=false; }
}


aWarp4::~aWarp4()
{
	if (threads_number>1) poolInterface->RemoveUserId(UserId);
	if (threads>1) poolInterface->DeAllocateAllThreads(true);
}


int __stdcall aWarp4::SetCacheHints(int cachehints,int frame_range)
{
  switch (cachehints)
  {
  case CACHE_GET_MTMODE :
    return MT_NICE_FILTER;
  default :
    return 0;
  }
}


void aWarp4::StaticThreadpool(void *ptr)
{
	Public_MT_Data_Thread *data=(Public_MT_Data_Thread *)ptr;
	aWarp4 *ptrClass=(aWarp4 *)data->pClass;

	MT_Data_Info_WarpSharp *mt_data_inf=((MT_Data_Info_WarpSharp *)data->pData)+data->thread_Id;
	
	switch(data->f_process)
	{
		case 1 :
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,
				mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,mt_data_inf->row_size_Y1,
				mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 2 :
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 4 :
			GuideChroma_8_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 5 :
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 7 :
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,
				mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,mt_data_inf->row_size_U1,
				mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_8_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,
				mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,mt_data_inf->row_size_V1,
				mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 16 bits
		case 9 :
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 1,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,ptrClass->bits_per_pixel,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 10 :
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 12 :
			GuideChroma_16_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2 >> 1,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 13 :
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 15 :
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 1,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			warp2_u16_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 1,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,ptrClass->bits_per_pixel,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
			// 32 bits float
		case 17 :
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_Y1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_Y1,mt_data_inf->src_pitch_Y1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_Y1,
				mt_data_inf->row_size_Y1 >> 2,mt_data_inf->dst_Y_h,ptrClass->depth,ptrClass->depthV,
				mt_data_inf->src_Y_h_min,mt_data_inf->src_Y_h_max);
			break;
		case 18 :
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_V2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_V2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 20 :
			GuideChroma_32_MT((const unsigned char*)mt_data_inf->src_Y2,(unsigned char*)mt_data_inf->dst_U1,
				mt_data_inf->src_pitch_Y2,mt_data_inf->src_pitch_U2,mt_data_inf->src_U_h,mt_data_inf->row_size_U2 >> 2,
				mt_data_inf->SubW_U,mt_data_inf->SubH_U,ptrClass->cplace_mpeg2_flag,
				mt_data_inf->dst_UV_h_min,mt_data_inf->dst_UV_h_max);
			break;
		case 21 :
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_U2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_U2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		case 23 :
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_U1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_U2,mt_data_inf->src_pitch_U1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_U1,
				mt_data_inf->row_size_U1 >> 2,mt_data_inf->dst_U_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			Warp2_32_MT((const unsigned char*)mt_data_inf->src_V1,(const unsigned char*)mt_data_inf->src_Y2,
				(unsigned char*)mt_data_inf->dst_V1,mt_data_inf->src_pitch_V1,mt_data_inf->src_pitch_Y2,mt_data_inf->dst_pitch_V1,
				mt_data_inf->row_size_V1 >> 2,mt_data_inf->dst_V_h,ptrClass->depthC,ptrClass->depthVC,
				mt_data_inf->src_UV_h_min,mt_data_inf->src_UV_h_max);
			break;
		default : break;
	}
}


PVideoFrame __stdcall aWarp4::GetFrame(int n, IScriptEnvironment *env)
{
  PVideoFrame src = child->GetFrame(n, env);
  PVideoFrame edg = edges->GetFrame(n, env);
  PVideoFrame dst = (has_at_least_v8)?env->NewVideoFrameP(vi,&src):env->NewVideoFrame(vi,64);

  const int32_t src_pitch_Y = src->GetPitch(PLANAR_Y);
  const int32_t edg_pitch_Y = edg->GetPitch(PLANAR_Y);
  const int32_t dst_pitch_Y = dst->GetPitch(PLANAR_Y);
  const int32_t src_pitch_U = src->GetPitch(PLANAR_U);
  int32_t edg_pitch_U = edg->GetPitch(PLANAR_U);
  const int32_t dst_pitch_U = dst->GetPitch(PLANAR_U);
  const int32_t src_pitch_V = src->GetPitch(PLANAR_V);
  const int32_t edg_pitch_V = edg->GetPitch(PLANAR_V);
  const int32_t dst_pitch_V = dst->GetPitch(PLANAR_V);

  const unsigned char *psrc_Y = src->GetReadPtr(PLANAR_Y);
  const unsigned char *pedg_Y = edg->GetReadPtr(PLANAR_Y);
  unsigned char *pdst_Y = dst->GetWritePtr(PLANAR_Y);

  const unsigned char *psrc_U = src->GetReadPtr(PLANAR_U);
  const unsigned char *pedg_U = edg->GetReadPtr(PLANAR_U);
  unsigned char *dpedg_U = edg->GetWritePtr(PLANAR_U);
  unsigned char *pdst_U = dst->GetWritePtr(PLANAR_U);

  const unsigned char *psrc_V = src->GetReadPtr(PLANAR_V);
  const unsigned char *pedg_V = edg->GetReadPtr(PLANAR_V);
  unsigned char *pdst_V = dst->GetWritePtr(PLANAR_V);

  const int SubH_U = vi.IsY() ? 0:vi.GetPlaneHeightSubsampling(PLANAR_U);
  const int SubW_U = vi.IsY() ? 0:vi.GetPlaneWidthSubsampling(PLANAR_U);

  const int32_t dst_height_Y = dst->GetHeight(PLANAR_Y);
  const int32_t dst_height_U = dst->GetHeight(PLANAR_U);
  const int32_t dst_height_V = dst->GetHeight(PLANAR_V);

  const int32_t dst_row_size_Y = dst->GetRowSize(PLANAR_Y);
  const int32_t dst_row_size_U = dst->GetRowSize(PLANAR_U);
  const int32_t dst_row_size_V = dst->GetRowSize(PLANAR_V);

  const int32_t edg_height_UV = edg->GetHeight(PLANAR_U);
  const int32_t edg_width_UV = edg->GetRowSize(PLANAR_U);

  Public_MT_Data_Thread MT_ThreadGF[MAX_MT_THREADS];
  MT_Data_Info_WarpSharp MT_DataGF[MAX_MT_THREADS];

  memcpy(MT_ThreadGF,MT_Thread,sizeof(MT_Thread));
  memcpy(MT_DataGF,MT_Data,sizeof(MT_Data));

  for(uint8_t i=0; i<threads_number; i++)
	MT_ThreadGF[i].pData=MT_DataGF;

  int8_t idxPool=-1;

  if (threads_number>1)
  {
	  if ((!poolInterface->RequestThreadPool(UserId,idxPool,threads_number,MT_ThreadGF)) || (idxPool==-1))
		  env->ThrowError("aWarp4: Error with the TheadPool while requesting threadpool!");
  }

  if (threads_number>1)
  {

	for(uint8_t i=0; i<threads_number; i++)
	{
		MT_DataGF[i].src_Y1=(void *)psrc_Y;
		MT_DataGF[i].src_Y2=(void *)pedg_Y;
		MT_DataGF[i].src_pitch_Y1=src_pitch_Y;
		MT_DataGF[i].src_pitch_Y2=edg_pitch_Y;
		MT_DataGF[i].row_size_Y1=dst_row_size_Y;
		MT_DataGF[i].dst_Y1=(void *)pdst_Y;
		MT_DataGF[i].dst_pitch_Y1=dst_pitch_Y;

		MT_DataGF[i].src_U1=(void *)psrc_U;
		MT_DataGF[i].src_U2=(void *)pedg_U;
		MT_DataGF[i].src_pitch_U1=src_pitch_U;
		MT_DataGF[i].src_pitch_U2=edg_pitch_U;
		MT_DataGF[i].row_size_U1=dst_row_size_U;
		MT_DataGF[i].row_size_U2=edg_width_UV;
		MT_DataGF[i].dst_U1=(void *)dpedg_U;
		MT_DataGF[i].dst_U2=(void *)pdst_U;
		MT_DataGF[i].dst_pitch_U1=dst_pitch_U;

		MT_DataGF[i].src_V1=(void *)psrc_V;
		MT_DataGF[i].src_V2=(void *)pedg_V;
		MT_DataGF[i].src_pitch_V1=src_pitch_V;
		MT_DataGF[i].src_pitch_V2=edg_pitch_V;
		MT_DataGF[i].row_size_V1=dst_row_size_V;
		MT_DataGF[i].dst_V1=(void *)pdst_V;
		MT_DataGF[i].dst_pitch_V1=dst_pitch_V;

		MT_DataGF[i].src_U_h=edg_height_UV;
		MT_DataGF[i].dst_Y_h=dst_height_Y;
		MT_DataGF[i].dst_U_h=dst_height_U;
		MT_DataGF[i].dst_V_h=dst_height_V;

		MT_DataGF[i].SubW_U=SubW_U;
		MT_DataGF[i].SubH_U=SubH_U;
	}

	uint8_t f_proc;
	const uint8_t offs_16b=(pixelsize==1) ? 0:((pixelsize==2) ? 8:16);

  if (chroma<5)
  {
	  f_proc=1+offs_16b;

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
  }

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 :
  case 2 :
    break;
  case 3 :
  case 5 :
		  f_proc=2+offs_16b;

		  for(uint8_t i=0; i<threads_number; i++)
			  MT_ThreadGF[i].f_process=f_proc;
		  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    break;
  case 4 :
  case 6 :
    if (!vi.Is444())
    {
	  if (!GuideChroma_Test(SubW_U,SubH_U)) env->ThrowError("aWarp4: Unsuported colorspace");

      if (edg->IsWritable())
	  {
		  f_proc=4+offs_16b;

		  for(uint8_t i=0; i<threads_number; i++)
			  MT_ThreadGF[i].f_process=f_proc;
		  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
	  }
      else
      {
        PVideoFrame tmp = env->NewVideoFrame(vi,64);

		unsigned char *dptmp_U = tmp->GetWritePtr(PLANAR_U);

		edg_pitch_U = tmp->GetPitch(PLANAR_U);
		pedg_U = tmp->GetReadPtr(PLANAR_U);
		
		f_proc=4+offs_16b;

		for(uint8_t i=0; i<threads_number; i++)
		{
			MT_ThreadGF[i].f_process=f_proc;

			MT_DataGF[i].dst_U1=dptmp_U;
			MT_DataGF[i].src_U2=(void *)pedg_U;
			MT_DataGF[i].src_pitch_U2=edg_pitch_U;
		}
		if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
      }

	  f_proc=5+offs_16b;

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    }
    else
    {
	  f_proc=7+offs_16b;

	  for(uint8_t i=0; i<threads_number; i++)
		  MT_ThreadGF[i].f_process=f_proc;
	  if (poolInterface->StartThreads(UserId,idxPool)) poolInterface->WaitThreadsEnd(UserId,idxPool);
    }
    break;
  default : break;
  }

	for(uint8_t i=0; i<threads_number; i++)
		MT_ThreadGF[i].f_process=0;

    poolInterface->ReleaseThreadPool(UserId,sleep,idxPool);
  }
  else
  {

  if (chroma<5)
  {
	  if (pixelsize==1)
		  Warp2_8(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y,dst_height_Y,depth,depthV);
	  else
	  {
		  if (pixelsize==2)
			  warp2_u16(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 1,dst_height_Y,
				depth,depthV,bits_per_pixel);
		  else
			  Warp2_32(psrc_Y,pedg_Y,pdst_Y,src_pitch_Y,edg_pitch_Y,dst_pitch_Y,dst_row_size_Y >> 2,dst_height_Y,depth,depthV);
	  }
  }

  switch (chroma)
  {
  case 0 :
	  if (pixelsize==1)
	  {
		  SetPlane(dst,PLANAR_U,0x80,vi);
		  SetPlane(dst,PLANAR_V,0x80,vi);
	  }
	  else
	  {
		  if (pixelsize==2)
		  {
			  SetPlane_16(dst,PLANAR_U,0x80 << (bits_per_pixel-8),vi);
			  SetPlane_16(dst,PLANAR_V,0x80 << (bits_per_pixel-8),vi);
		  }
		  else
		  {
			  SetPlane_32(dst,PLANAR_U,0.0f,vi);
			  SetPlane_32(dst,PLANAR_V,0.0f,vi);
		  }
	  }
    break;
  case 1 :
  case 2 :
    break;
  case 3 :
  case 5 :
	  if (pixelsize==1)
	  {
		  Warp2_8(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
		  Warp2_8(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
	  }
	  else
	  {
	  	if (pixelsize==2)
	  	{
	  		warp2_u16(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
	  		warp2_u16(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
	  	}
	  	else
	  	{
	  		Warp2_32(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
	  		Warp2_32(psrc_V,pedg_V,pdst_V,src_pitch_V,edg_pitch_V,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
	  	}
	  }
    break;
  case 4 :
  case 6 :
    if (!vi.Is444())
    {
      if (edg->IsWritable())
	  {
		  bool TestC;

		  if (pixelsize==1) TestC=GuideChroma_8(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV,SubW_U,
			  SubH_U,cplace_mpeg2_flag);
		  else
		  {
			  if (pixelsize==2) TestC=GuideChroma_16(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV >> 1,SubW_U,
				  SubH_U,cplace_mpeg2_flag);
			  else
			  {
				  TestC=GuideChroma_Test(SubW_U,SubH_U);
				  if (TestC) GuideChroma_32_MT(pedg_Y,dpedg_U,edg_pitch_Y,edg_pitch_U,edg_height_UV,edg_width_UV >> 2,SubW_U,
					  SubH_U,cplace_mpeg2_flag,0,edg_height_UV);
			  }
		  }

		  if (!TestC) env->ThrowError("aWarp4: Unsuported colorspace");
	  }
      else
      {
        PVideoFrame tmp = env->NewVideoFrame(vi,64);

		const int32_t tmp_pitch_U = tmp->GetPitch(PLANAR_U);
		unsigned char *dptmp_U = tmp->GetWritePtr(PLANAR_U);
		const int32_t tmp_height_UV = tmp->GetHeight(PLANAR_U);
		const int32_t tmp_width_UV = tmp->GetRowSize(PLANAR_U);

		bool TestC;

		if (pixelsize==1) TestC=GuideChroma_8(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV,SubW_U,
			SubH_U,cplace_mpeg2_flag);
		else
		{
			if (pixelsize==2) TestC=GuideChroma_16(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV >> 1,SubW_U,
				SubH_U,cplace_mpeg2_flag);
			else
			{
				TestC=GuideChroma_Test(SubW_U,SubH_U);
				if (TestC) GuideChroma_32_MT(pedg_Y,dptmp_U,edg_pitch_Y,tmp_pitch_U,tmp_height_UV,tmp_width_UV >> 2,SubW_U,
					SubH_U,cplace_mpeg2_flag,0,tmp_height_UV);
			}
		}

		if (!TestC) env->ThrowError("aWarp4: Unsuported colorspace");

		pedg_U = tmp->GetReadPtr(PLANAR_U);
		edg_pitch_U = tmp_pitch_U;
      }
	  if (pixelsize==1)
	  {
		  Warp2_8(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
		  Warp2_8(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
	  }
	  else
	  {
	  	if (pixelsize==2)
	  	{
	  		warp2_u16(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
	  		warp2_u16(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
	  	}
	  	else
	  	{
	  		Warp2_32(psrc_U,pedg_U,pdst_U,src_pitch_U,edg_pitch_U,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
	  		Warp2_32(psrc_V,pedg_U,pdst_V,src_pitch_V,edg_pitch_U,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
	  	}
	  }
    }
    else
    {
		 if (pixelsize==1)
		 {
			 Warp2_8(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U,dst_height_U,depthC,depthVC);
			 Warp2_8(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V,dst_height_V,depthC,depthVC);
		 }
		 else
		 {
		 	if (pixelsize==2)
		 	{
		 		warp2_u16(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U >> 1,dst_height_U, depthC,depthVC,bits_per_pixel);
		 		warp2_u16(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V >> 1,dst_height_V, depthC,depthVC,bits_per_pixel);
		 	}
		 	else
		 	{
		 		Warp2_32(psrc_U,pedg_Y,pdst_U,src_pitch_U,edg_pitch_Y,dst_pitch_U,dst_row_size_U >> 2,dst_height_U, depthC,depthVC);
		 		Warp2_32(psrc_V,pedg_Y,pdst_V,src_pitch_V,edg_pitch_Y,dst_pitch_V,dst_row_size_V >> 2,dst_height_V, depthC,depthVC);
		 	}
		 }
    }
    break;
  default : break;
  }

  }

  return dst;
}


static bool is_cplace_mpeg2(const AVSValue &args, int pos)
{
  const char *cplace_0=args[pos].AsString("");
  const bool cplace_mpeg2_flag=(_stricmp(cplace_0, "MPEG2")==0);
  return (cplace_mpeg2_flag);
}


AVSValue __cdecl Create_aWarpSharp(AVSValue args, void *user_data, IScriptEnvironment *env)
{
	int threads,prefetch,thread_level;
	bool LogicalCores,MaxPhysCores,SetAffinity,sleep;

	uint8_t threads_number=1;

	if (!args[0].IsClip()) env->ThrowError("aWarpSharpMT: arg 0 must be a clip!");
	VideoInfo vi = args[0].AsClip()->GetVideoInfo();

	const bool avsp=env->FunctionExists("ConvertBits");

	int thresh,blur,blurt,depth,depthC,blurV,depthV,depthVC,blurC,blurVC,threshC;

	const ThreadLevelName TabLevel[8]={NoneThreadLevel,IdleThreadLevel,LowestThreadLevel,
		BelowThreadLevel,NormalThreadLevel,AboveThreadLevel,HighestThreadLevel,CriticalThreadLevel};

	bool negativePrefetch=false;

  switch ((int)(size_t)user_data)
  {
  case 0 :
	  {
	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aWarpSharp2: SSE2 capable CPU is required");

	  threads=args[14].AsInt(0);
	  LogicalCores=args[15].AsBool(true);
	  MaxPhysCores=args[16].AsBool(true);
	  SetAffinity=args[17].AsBool(false);
	  sleep = args[18].AsBool(false);
	  prefetch=args[19].AsInt(0);
	  thread_level=args[20].AsInt(6);

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aWarpSharp2: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aWarpSharp2: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aWarpSharp2: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aWarpSharp2: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aWarpSharp2: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aWarpSharp2: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aWarpSharp2: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aWarpSharp2: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  thresh=args[1].AsInt(0x80);
	  blurt=args[3].AsInt(0);
	  args[2].Defined() ? blur=args[2].AsInt(-1) : blur=((blurt==0) ? 2:((blurt==1) ? 3:((blurt==4) ? 2:6)));
	  depth=args[4].AsInt(16);
	  args[6].Defined() ? depthC=args[6].AsInt(128) : depthC=(vi.Is444() ? depth:(depth>>1));
	  args[8].Defined() ? blurV=args[8].AsInt(-1) : blurV=blur;
	  args[9].Defined() ? depthV=args[9].AsInt(128) : depthV=depth;
	  args[10].Defined() ? depthVC=args[10].AsInt(128) : depthVC=depthC;
	  args[11].Defined() ? blurC=args[11].AsInt(-1) : blurC=(blur+1)>>1;
	  args[12].Defined() ? blurVC=args[12].AsInt(-1) : blurVC=blurC;
	  args[13].Defined() ? threshC=args[13].AsInt(-1) : threshC=thresh;

    return new aWarpSharp(args[0].AsClip(),thresh,blur,blurt,depth,args[5].AsInt(4),depthC,is_cplace_mpeg2(args,7),
		blurV,depthV,depthVC,blurC,blurVC,threshC,false,0,false,2,args[21].AsInt(0),args[22].AsInt(0),threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  case 1 :
	  {
	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aWarpSharp: SSE2 capable CPU is required");

	const bool original = args[7].AsBool(false);
	
	const double original_d = args[1].AsFloat(16.0);
	const double original_t = args[3].AsFloat(0.5);

    if (original)
	{
      if ((!vi.IsYV12()) || (vi.ComponentSize()!=1))
        env->ThrowError("aWarpSharp(original=true): 8-bit YV12 input is required");
      if ((args[5].AsInt(2)<0) || (args[5].AsInt(2)>2))
        env->ThrowError("aWarpSharp(original=true): bm must be 0..2");
      if (!((original_d>=0.0) && (original_d<=64.0)))
        env->ThrowError("aWarpSharp(original=true): depth must be 0..64");
      if (!((original_t>=0.0) && (original_t<=1.0)))
        env->ThrowError("aWarpSharp(original=true): thresh must be 0..1");
      if ((args[2].AsInt(2)<1) || (args[2].AsInt(2)>4))
        env->ThrowError("aWarpSharp(original=true): blurlevel must be 1..4");
      if ((args[4].AsInt(1)<0) || (args[4].AsInt(1)>2))
        env->ThrowError("aWarpSharp(original=true): cm must be 0..2");
    }

    const int original_depth = (original) ? int(original_d*args[2].AsInt(2)*128.0) : 0;
	blurt = (args[5].AsInt(2)!=2)?1:0;
    const int blurlevel = args[2].AsInt(2);
    const unsigned int cm = args[4].AsInt(1);
    static const char map[4] = {1,4,3,2};


	  threads=args[8].AsInt(0);
	  LogicalCores=args[9].AsBool(true);
	  MaxPhysCores=args[10].AsBool(true);
	  SetAffinity=args[11].AsBool(false);
	  sleep = args[12].AsBool(false);
	  prefetch=args[13].AsInt(0);
	  thread_level=args[14].AsInt(6);

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aWarpSharp: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aWarpSharp: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aWarpSharp: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aWarpSharp: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aWarpSharp: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aWarpSharp: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aWarpSharp: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aWarpSharp: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  thresh=int(args[3].AsFloat(0.5)*256.0);
	  if (original) thresh &= 255; // beta 1 passes the threshold as a byte
	  blur=(original) ? blurlevel : ((blurt==1)?(blurlevel*3):blurlevel);
	  depth=int(args[1].AsFloat(16.0)*blurlevel*0.5);
	  if (original) depth=min(depth,127); // full precision is in original_depth
	  depthC=vi.Is444() ? depth:(depth>>1);
	  blurV=blur;
	  depthV=depth;
	  depthVC=depthC;
	  blurC=(blur+1)>>1;
	  blurVC=blurC;
	  threshC=thresh;

    return new aWarpSharp(args[0].AsClip(),thresh,blur,blurt,depth,(original && (cm==0)) ? 2 : ((cm<4)?map[cm]:-1),depthC,false,
		blurV,depthV,depthVC,blurC,blurVC,threshC,original,original_depth,args[6].AsBool(false),args[5].AsInt(2),
		0,0,threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  case 2 :
	  {

	  threads=args[4].AsInt(0);
	  LogicalCores=args[5].AsBool(true);
	  MaxPhysCores=args[6].AsBool(true);
	  SetAffinity=args[7].AsBool(false);
	  sleep = args[8].AsBool(false);
	  prefetch=args[9].AsInt(0);
	  thread_level=args[10].AsInt(6);

	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aSobel: SSE2 capable CPU is required");

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aSobel: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aSobel: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aSobel: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aSobel: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aSobel: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aSobel: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aSobel: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aSobel: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  thresh=args[1].AsInt(0x80);
	  args[3].Defined() ? threshC=args[3].AsInt(-1) : threshC=thresh;

	return new aSobel(args[0].AsClip(),thresh,args[2].AsInt(1),threshC,args[11].AsInt(0),threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  case 3 :
	  {

	  threads=args[7].AsInt(0);
	  LogicalCores=args[8].AsBool(true);
	  MaxPhysCores=args[9].AsBool(true);
	  SetAffinity=args[10].AsBool(false);
	  sleep = args[11].AsBool(false);
	  prefetch=args[12].AsInt(0);
	  thread_level=args[13].AsInt(6);

	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aBlur: SSE2 capable CPU is required");

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aBlur: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aBlur: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aBlur: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aBlur: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aBlur: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aBlur: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aBlur: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aBlur: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  blurt=args[2].AsInt(1);
	  args[1].Defined() ? blur=args[1].AsInt(-1) : blur=((blurt==0) ? 2:((blurt==1) ? 3:((blurt==4) ? 2:6)));
	  args[4].Defined() ? blurV=args[4].AsInt(-1) : blurV=blur;
	  args[5].Defined() ? blurC=args[5].AsInt(-1) : blurC=(blur+1)>>1;
	  args[6].Defined() ? blurVC=args[6].AsInt(-1) : blurVC=blurC;

    return new aBlur(args[0].AsClip(),blur,blurt,args[3].AsInt(1),blurV,blurC,blurVC,threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  case 4 :
	  {

	  threads=args[8].AsInt(0);
	  LogicalCores=args[9].AsBool(true);
	  MaxPhysCores=args[10].AsBool(true);
	  SetAffinity=args[11].AsBool(false);
	  sleep = args[12].AsBool(false);
	  prefetch=args[13].AsInt(0);
	  thread_level=args[14].AsInt(6);

	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aWarp: SSE2 capable CPU is required");

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aWarp: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aWarp: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aWarp: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aWarp: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aWarp: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aWarp: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aWarp: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aWarp: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  depth=args[2].AsInt(3);
	  args[4].Defined() ? depthC=args[4].AsInt(128) : depthC=(vi.Is444() ? depth:(depth>>1));
	  args[6].Defined() ? depthV=args[6].AsInt(128) : depthV=depth;
	  args[7].Defined() ? depthVC=args[7].AsInt(128) : depthVC=depthC;

    return new aWarp(args[0].AsClip(),args[1].AsClip(),depth,args[3].AsInt(4),depthC,is_cplace_mpeg2(args,5),
		depthV,depthVC,args[15].AsInt(0),threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  case 5 :
	  {
	  threads=args[8].AsInt(0);
	  LogicalCores=args[9].AsBool(true);
	  MaxPhysCores=args[10].AsBool(true);
	  SetAffinity=args[11].AsBool(false);
	  sleep = args[12].AsBool(false);
	  prefetch=args[13].AsInt(0);
	  thread_level=args[14].AsInt(6);

	  if (!aWarpSharp_Enable_SSE2) env->ThrowError("aWarp4: SSE2 capable CPU is required");

	  negativePrefetch=(prefetch<0)?true:false;
	  prefetch=abs(prefetch);

	  if ((threads<0) || (threads>MAX_MT_THREADS))
		  env->ThrowError("aWarp4: [threads] must be between 0 and %ld.",MAX_MT_THREADS);
	  if (prefetch==0) prefetch=1;
	  if (prefetch>MAX_THREAD_POOL)
		  env->ThrowError("aWarp4: [prefetch] can't be higher than %d.",MAX_THREAD_POOL);
	if ((thread_level<1) || (thread_level>7))
		env->ThrowError("aWarp4: [ThreadLevel] must be between 1 and 7.");

	  if (threads!=1)
	  {
		  if (!poolInterface->CreatePool(prefetch)) env->ThrowError("aWarp4: Unable to create ThreadPool!");

		  threads_number=poolInterface->GetThreadNumber(threads,LogicalCores);

		  if (threads_number==0) env->ThrowError("aWarp4: Error with the TheadPool while getting CPU info!");

		  if (threads_number>1)
		  {
			  if (prefetch>1)
			  {
				  if (SetAffinity && (prefetch<=poolInterface->GetPhysicalCoreNumber()))
				  {
					  float delta=(float)poolInterface->GetPhysicalCoreNumber()/(float)prefetch,Offset=0.0f;

					  for(uint8_t i=0; i<prefetch; i++)
					  {
						  if (!poolInterface->AllocateThreads(threads_number,(uint8_t)ceil(Offset),0,
							  MaxPhysCores,true,true,TabLevel[thread_level],i))
						  {
							  poolInterface->DeAllocateAllThreads(true);
							  env->ThrowError("aWarp4: Error with the TheadPool while allocating threadpool!");
						  }
						  Offset+=delta;
					  }
				  }
				  else
				  {
					  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,false,true,TabLevel[thread_level],-1))
					  {
						  poolInterface->DeAllocateAllThreads(true);
						  env->ThrowError("aWarp4: Error with the TheadPool while allocating threadpool!");
					  }
				  }
			  }
			  else
			  {
				  if (!poolInterface->AllocateThreads(threads_number,0,0,MaxPhysCores,SetAffinity,true,TabLevel[thread_level],-1))
				  {
					  poolInterface->DeAllocateAllThreads(true);
					  env->ThrowError("aWarp4: Error with the TheadPool while allocating threadpool!");
				  }
			  }
		  }
	  }

	  depth=args[2].AsInt(3);
	  args[4].Defined() ? depthC=args[4].AsInt(128) : depthC=(vi.Is444() ? depth:(depth>>1));
	  args[6].Defined() ? depthV=args[6].AsInt(128) : depthV=depth;
	  args[7].Defined() ? depthVC=args[7].AsInt(128) : depthVC=depthC;

    return new aWarp4(args[0].AsClip(),args[1].AsClip(),depth,args[3].AsInt(4),depthC,is_cplace_mpeg2(args,5),
		depthV,depthVC,threads_number,sleep,negativePrefetch,avsp,env);
	break;
	  }
  default : break;
  }
  return NULL;
}

// thresh: 0..255
// blur:   0..?
// type:   0..1
// depth:  -128..127
// chroma modes:
// 0 - zero
// 1 - don't care
// 2 - copy
// 3 - process
// 4 - guide by luma - warp only
// remap from MarcFD's aWarpSharp: thresh=_thresh*256, blur=_blurlevel, type= (bm=0)->1, (bm=2)->0, depth=_depth*_blurlevel/2, chroma= 0->2, 1->4, 2->3

/* New 2.6 requirement!!! */
// Declare and initialise server pointers static storage.
const AVS_Linkage *AVS_linkage = 0;

/* New 2.6 requirement!!! */
// DLL entry point called from LoadPlugin() to setup a user plugin.
extern "C" __declspec(dllexport) const char* __stdcall
AvisynthPluginInit3(IScriptEnvironment* env, const AVS_Linkage* const vectors)
{

  /* New 2.6 requirment!!! */
  // Save the server pointers.
  AVS_linkage = vectors;

  poolInterface=ThreadPoolInterface::Init(0);

  aWarpSharp_Enable_SSE2=(env->GetCPUFlags() & CPUF_SSE2)!=0;
  aWarpSharp_Enable_SSE41=(env->GetCPUFlags() & CPUF_SSE4_1)!=0;
  aWarpSharp_Enable_AVX=(env->GetCPUFlags() & CPUF_AVX)!=0;

  env->AddFunction("aWarpSharp2", "c[thresh]i[blur]i[type]i[depth]i[chroma]i[depthC]i[cplace]s[blurV]i[depthV]i[depthVC]i" \
	  "[blurC]i[blurVC]i[threshC]i[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i[mask]i[wmode]i", Create_aWarpSharp, (void*)0);
  env->AddFunction("aWarpSharp", "c[depth]f[blurlevel]i[thresh]f[cm]i[bm]i[show]b[original]b" \
	  "[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i", Create_aWarpSharp, (void*)1);
  env->AddFunction("aSobel", "c[thresh]i[chroma]i[threshC]i" \
	  "[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i[mask]i", Create_aWarpSharp, (void*)2);
  env->AddFunction("aBlur", "c[blur]i[type]i[chroma]i[blurV]i[blurC]i[blurVC]i" \
	  "[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i", Create_aWarpSharp, (void*)3);
  env->AddFunction("aWarp", "cc[depth]i[chroma]i[depthC]i[cplace]s[depthV]i[depthVC]i" \
	  "[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i[wmode]i", Create_aWarpSharp, (void*)4);
  env->AddFunction("aWarp4", "cc[depth]i[chroma]i[depthC]i[cplace]s[depthV]i[depthVC]i" \
	  "[threads]i[logicalCores]b[MaxPhysCore]b[SetAffinity]b[sleep]b[prefetch]i[ThreadLevel]i", Create_aWarpSharp, (void*)5);

  return AWARPSHARP_VERSION;
}
