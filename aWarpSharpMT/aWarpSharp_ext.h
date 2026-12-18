// aWarpSharp extension for aWarpSharpMT
//
// - 32 bit float in all functions
// - "mode" parameter of aSobel and aWarpSharp2: 0 is SEt's edge mask, 1 is MarcFD's edge mask
// - "type" 2, 3, 4 of aBlur and aWarpSharp2: the three blurs of MarcFD (bm=0 HQ, bm=1 fast 3-pass, bm=2 fast 1-pass)
// - "wmode" parameter of aWarp and aWarpSharp2: 1 is MarcFD's warp
// - aWarpSharp(original=true) works on every planar format and runs the aWarpSharp2 path with the above
//
// This part is plain C++ and doesn't depend on AviSynth. It works on rows, and the rows are
// split between the threads of the thread pool of the filter through the Parallel interface.
//
// The formulas follow aWarpSharpMT 2.2.x (the SSE2 code path) for the existing options, and
// MarcFD's aWarpSharp for the "original" ones.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#ifndef __aWarpSharp_ext_H__
#define __aWarpSharp_ext_H__

#include <stdint.h>
#include <stddef.h>
#include <functional>

namespace awx
{

enum Kind { KindWarpSharp2=0, KindWarpSharp, KindSobel, KindBlur, KindWarp, KindWarp4 };

// Chroma modes of aWarpSharp2/aSobel/aBlur/aWarp/aWarp4
enum Chroma
{
	ChromaZero=0,       // U/V are filled with the neutral value
	ChromaIgnore=1,     // "don't care": U/V are copied (aWarp4: point sampled from the 4x clip)
	ChromaCopy=2,       // U/V are copied
	ChromaProcess=3,    // U/V are processed with their own masks
	ChromaGuide=4,      // U/V are warped along the luma mask (warp filters only, sobel/blur do like 3)
	ChromaOnly=5,       // as 3, luma is not processed
	ChromaGuideOnly=6   // as 4, luma is not processed
};

struct Params
{
	Kind kind;
	int thresh,threshC;       // 0..255 (8 bits scale)
	int blur,blurV;           // passes
	int blurC,blurVC;
	int type;                 // 0: radius 6, 1: radius 2, MarcFD's blurs: 2 HQ, 3 fast 3-pass, 4 fast 1-pass
	int depth,depthV;         // -128..127
	int depthC,depthVC;
	int chroma;
	bool mpeg2;               // cplace="MPEG2"
	int mode;                 // edge mask: 0 SEt's (aWarpSharp2), 1 MarcFD's
	int wmode;                // warp: 0 aWarpSharp2's, 1 MarcFD's
	// aWarpSharp(original=true): aWarpSharp2 with mode=1, type=2..4, wmode=1 plus the two following
	bool original;
	int origDepth;            // warp depth in MarcFD's units: depth*blurlevel*128
	bool origShow;            // return the blurred mask in the luma plane

	Params() : kind(KindWarpSharp2),thresh(128),threshC(128),blur(2),blurV(2),blurC(1),blurVC(1),type(0),
		depth(16),depthV(16),depthC(8),depthVC(8),chroma(4),mpeg2(false),mode(0),wmode(0),original(false),
		origDepth(0),origShow(false) {}
};

struct Format
{
	int width,height;     // luma size of the output (aWarp4: size of the edge mask clip)
	int bits;             // 8..16, 32 is float
	int planes;           // 1 (Y) or 3 (YUV)
	int ssw,ssh;          // chroma subsampling (log2)

	Format() : width(0),height(0),bits(8),planes(1),ssw(0),ssh(0) {}
	int PlaneWidth(int p) const { return (p!=0) ? (width >> ssw):width; }
	int PlaneHeight(int p) const { return (p!=0) ? (height >> ssh):height; }
};

struct FrameView
{
	const uint8_t *data[3];
	ptrdiff_t stride[3];    // bytes

	FrameView() { for (int i=0; i<3; i++) { data[i]=0; stride[i]=0; } }
};

struct FrameOut
{
	uint8_t *data[3];
	ptrdiff_t stride[3];    // bytes

	FrameOut() { for (int i=0; i<3; i++) { data[i]=0; stride[i]=0; } }
};

// Runs task(y0,y1) on bands of the rows [0,rows) and returns when all the bands are done.
// The bands are independent of each other.
class Parallel
{
public:
	virtual ~Parallel() {}
	virtual void Run(int rows,const std::function<void(int,int)> &task)=0;
};

class Engine
{
public:
	// Throws std::runtime_error (message for the user) on invalid parameters or formats.
	Engine(const Params &p,const Format &f);

	// src: the clip (aWarp4: 4 times the size of Format), edge: the mask clip of aWarp/aWarp4 (not used otherwise).
	// par can be 0, everything is done in the calling thread then.
	void Process(const FrameView &src,const FrameView &edge,const FrameOut &out,Parallel *par) const;

private:
	template<typename T> void Run(const FrameView &src,const FrameView &edge,const FrameOut &out,Parallel *par) const;

	Params p_;
	Format fmt_;
};

}

#endif // __aWarpSharp_ext_H__
