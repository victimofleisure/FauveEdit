// Copyleft 2022 Chris Korda
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or any later version.
/*
        chris korda
 
		revision history:
		rev		date	comments
        00		26nov22	initial version
		01		10jan25	add option to reuse histogram
		02		23jan25	apply hue shift to bins instead of pixels
		03		07sep26	add invert color
		04		29dec26	add luma histogram
		05		30dec26	assert on zero threads

*/

#include "stdafx.h"
#include "FauveEdit.h"
#include "FauveTiled.h"

CFauveTiled::CFauveTiled()
{
	m_nPrevHeight = 0;
	m_nCropWidth = 0;
	m_nInStride = 0;
	m_nOutStride = 0;
	m_nUpdateType = 0;
	m_nRenderStage = RST_HISTOGRAM;
}

void CFauveTiled::FauveMulti(int nUpdateType)
{
	ASSERT(!m_dibIn.IsEmpty());
	ASSERT(!m_dibOut.IsEmpty());
	ASSERT(m_rCrop.Size() == m_dibOut.GetSize());
	ASSERT(m_arrLuma[L_BLACK] < m_arrLuma[L_WHITE]);
	ASSERT(m_dibIn.GetPixelFormat() == CDibEx::PF_BPP32);	// 32-bit color depth only
	ASSERT(m_dibOut.GetPixelFormat() == CDibEx::PF_BPP32);	// 32-bit color depth only
	m_nCropWidth = m_rCrop.Width();
	m_nInStride = m_dibIn.GetStride() / sizeof(UINT);
	m_nOutStride = m_dibOut.GetStride() / sizeof(UINT);
	m_nUpdateType = nUpdateType;
	int	nTiles = theApp.m_LoopTiler.GetThreadCount();
	ASSERT(nTiles > 0);	// need at least one tile
	int	nHeight = m_rCrop.Height();
	if (nTiles != m_arrTile.GetSize() || nHeight != m_nPrevHeight) {
		m_arrTile.SetSize(nTiles);
		m_nPrevHeight = nHeight;
		int	nRowsPerTile = nHeight / nTiles;
		int	nRemainder = nHeight % nTiles;
		int	nStart = 0;
		for (int iTile = 0; iTile < nTiles; iTile++) {	// for each tile
			TILE&	tile = m_arrTile[iTile];
			int	nRows = nRowsPerTile;
			if (nRemainder > 0) {
				nRows++;
				nRemainder--;
			}
			tile.nStart = nStart;
			tile.nRows = nRows;
			nStart += nRows;
		}
	}
	UINT	*pBin, *pBinEnd;	// declare here to avoid compiler warnings
	if (nUpdateType != UT_REUSE_HISTOGRAM) {
		m_nRenderStage = RST_HISTOGRAM;
		theApp.m_LoopTiler.Run();	// compute histogram for each tile in parallel
		// sum per-tile histograms
		pBin = m_arrBin[0];
		pBinEnd = pBin + HISTOGRAM_BINS;
		while (pBin < pBinEnd) {
			*pBin++ = 0;
		}
		for (int iTile = 0; iTile < nTiles; iTile++) {	// for each tile
			UINT	*pBinIn = m_arrTile[iTile].arrBin[0];
			UINT	*pBinOut = m_arrBin[0];
			pBinEnd = pBinIn + HISTOGRAM_BINS;
			while (pBinIn < pBinEnd) {
				*pBinOut++ += *pBinIn++;
			}
		}
		BYTE	nInvertMask = m_bInvertColor ? 0xff : 0;
		for (int iChan = 0; iChan < COLOR_CHANNELS; iChan++) {	// for each color channel
			pBin = m_arrBin[iChan];
			pBinEnd = pBin + COLOR_VALUES;
			UINT	nMaxVal = 1; // avoids divide by zero if all bins are zero
			while (pBin < pBinEnd) {	// for each color value
				if (*pBin > nMaxVal)	// if sample exceeds maximum
					nMaxVal = *pBin;	// update maximum
				pBin++;
			}
			pBin = m_arrBin[iChan];
			while (pBin < pBinEnd) {	// for each color value
				*pBin = Round(double(*pBin) / nMaxVal * 0xff) ^ nInvertMask;	// normalize sample
				pBin++;	// post-increment separately to avoid undefined behavior
			}
		}
	}
	// apply hue shift to bins; assume fewer bins than output pixels
	for (int iChan = 0; iChan < COLOR_CHANNELS; iChan++) {	// for each color channel
		const UINT	*pBinFirst = m_arrBin[iChan];
		const UINT	*pBinLast = pBinFirst + COLOR_VALUES;
		const UINT	*pBinTarget = pBinFirst + m_arrHue[iChan];
		const UINT	*pBinCur = pBinTarget;
		UINT	*pIdx = m_arrIdx[iChan];
		while (pBinCur < pBinLast) {	// copy from target to last
			*pIdx++ = *pBinCur++;
		}
		pBinCur = pBinFirst;
		while (pBinCur < pBinTarget) {	// copy from first to target
			*pIdx++ = *pBinCur++;
		}
	}
	if (nUpdateType == UT_UPDATE_LUMA) {	// if updating luma
		ZeroMemory(m_arrLumaBin, sizeof(m_arrLumaBin));
		for (int iTile = 0; iTile < nTiles; iTile++) {	// for each tile
			// sum per-tile luma bins; each output bin sums three input bins,
			// except first and last are special cases and only sum two bins
			const UINT	*pBinIn = m_arrTile[iTile].arrLumaBin;
			UINT	*pBinOut = m_arrLumaBin;
			pBinOut[0] += pBinIn[0] + pBinIn[1];
			for (int iVal = 1; iVal < COLOR_VALUES - 1; iVal++) {	// exclude first and last
				int iSum = iVal * COLOR_CHANNELS;
				pBinOut[iVal] += pBinIn[iSum - 1] + pBinIn[iSum] + pBinIn[iSum + 1];
			}
			pBinOut[COLOR_VALUES - 1] += pBinIn[LUMA_SUM_MAX - 1] + pBinIn[LUMA_SUM_MAX];
		}
		CalcMaxLuma();
	}
	m_nRenderStage = RST_TRANSLATE;
	theApp.m_LoopTiler.Run();	// compute output pixels for each tile in parallel
}

void CFauveTiled::FauveCallback(int iTile)
{
	TILE&	tile = m_arrTile[iTile];
	int	nCols = m_nCropWidth;
	int	nInStride = m_nInStride;
	const UINT	*pInRow = static_cast<UINT *>(m_dibIn.GetBits());
	pInRow += (m_dibIn.GetSize().cy - m_rCrop.bottom + tile.nStart) * nInStride;	// bottom-up
	tile.pInRow = pInRow;	// save for second pass
	if (m_nRenderStage == RST_HISTOGRAM) {	// if render stage is histogram
		UINT	*pBin = tile.arrBin[0];
		UINT	*pBinEnd = pBin + HISTOGRAM_BINS;
		while (pBin < pBinEnd) {
			*pBin++ = 0;
		}
		// template avoids repeatedly testing update luma flag in innermost loop
		if (m_nUpdateType == UT_UPDATE_LUMA) {	// if updating luma
			ZeroMemory(tile.arrLumaBin, sizeof(tile.arrLumaBin));	// zero luma bins
			CalcHistogram<true>(tile, nCols, nInStride);	// per-color and luma bins
		} else {	// ignore luma
			CalcHistogram<false>(tile, nCols, nInStride);	// per-color bins only
		}
	} else {	// render stage is translate
		pInRow = tile.pInRow;	// saved in first pass
		UINT	*pOutPixel = static_cast<UINT *>(m_dibOut.GetBits()) + tile.nStart * m_nOutStride;
		for (int y = 0; y < tile.nRows; y++) {	// for each output row
			const UINT	*pInPixel = pInRow + m_rCrop.left;
			const UINT	*pInPixelEnd = pInPixel + nCols;
			while (pInPixel < pInPixelEnd) {	// for each input column
				UINT	clr = *pInPixel++;	// get input pixel
				BYTE	r = GET_XRGB_R(clr);
				BYTE	g = GET_XRGB_G(clr);
				BYTE	b = GET_XRGB_B(clr);
				clr = MAKE_XRGB(m_arrIdx[C_R][r], m_arrIdx[C_G][g], m_arrIdx[C_B][b]);
				*pOutPixel++ = clr;	// set output pixel
			}
			pInRow += nInStride;
		}
	}
}

template<bool bUpdateLuma> 
void CFauveTiled::CalcHistogram(TILE& tile, int nCols, int nInStride)
{
	int	nLumaMin = m_arrLuma[L_BLACK] * 3 - 1;	// matches Round((r + g + b) / 3.0)
	int	nLumaMax = m_arrLuma[L_WHITE] * 3 + 1;
	const UINT	*pInRow = tile.pInRow;
	for (int y = 0; y < tile.nRows; y++) {	// for each input row
		const UINT	*pInPixel = pInRow + m_rCrop.left;
		const UINT	*pInPixelEnd = pInPixel + nCols;
		while (pInPixel < pInPixelEnd) {	// for each input column
			UINT	clr = *pInPixel++;	// get input pixel
			BYTE	r = GET_XRGB_R(clr);
			BYTE	g = GET_XRGB_G(clr);
			BYTE	b = GET_XRGB_B(clr);
			int	nLuma = r + g + b;	// luma range scaled to avoid divide here
			if (bUpdateLuma)	// if updating luma
				tile.arrLumaBin[nLuma]++;	// update luma bin
			if (nLuma >= nLumaMin && nLuma <= nLumaMax) {	// if luma in range
				tile.arrBin[C_R][r]++;	// update histogram bins
				tile.arrBin[C_G][g]++;
				tile.arrBin[C_B][b]++;
			}
		}
		pInRow += nInStride;
	}
}

void CFauveTiled::CalcLumaOnly(const CRect& rCrop)
{
	ASSERT(!m_dibIn.IsEmpty());
	ASSERT(rCrop.left >= 0 && rCrop.right <= m_dibIn.GetSize().cx);
	ASSERT(rCrop.top >= 0 && rCrop.bottom <= m_dibIn.GetSize().cy);
	ASSERT(m_dibIn.GetPixelFormat() == CDibEx::PF_BPP32);	// 32-bit color depth only
	ZeroMemory(m_arrLumaBin, sizeof(m_arrLumaBin));
	CSize	sz(rCrop.Size());
	const UINT	*pInRow = static_cast<UINT *>(m_dibIn.GetBits());
	UINT	nInStride = m_dibIn.GetStride() / sizeof(UINT);
	UINT	iStartPixel = (m_dibIn.GetSize().cy - rCrop.bottom) * nInStride;	// bottom-up
	pInRow += iStartPixel;
	int	y;
	for (y = 0; y < sz.cy; y++) {	// for each input row
		const UINT	*pInPixel = pInRow + rCrop.left;
		const UINT	*pInPixelEnd = pInPixel + sz.cx;
		while (pInPixel < pInPixelEnd) {	// for each input column
			UINT	clr = *pInPixel++;	// get input pixel
			BYTE	r = GET_XRGB_R(clr);
			BYTE	g = GET_XRGB_G(clr);
			BYTE	b = GET_XRGB_B(clr);
			DWORD	nLuma = Round((r + g + b) / double(COLOR_CHANNELS));
			m_arrLumaBin[nLuma]++;
		}
		pInRow += nInStride;
	}
	CalcMaxLuma();
}

void CFauveTiled::CalcMaxLuma()
{
	UINT	*pSample = m_arrLumaBin;
	UINT	nMaxVal = 0;
	for (int iVal = 0; iVal < COLOR_VALUES; iVal++) {
		if (pSample[iVal] > nMaxVal)
			nMaxVal = pSample[iVal];
	}
	m_nLumaMax = nMaxVal;	// can be zero
}

