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
		02		07sep26	fix missing header guard
		03		29dec26	add luma histogram

*/

#pragma once

#include "Fauve.h"
#include "ArrayEx.h"

class CFauveTiled : public CFauve {
public:
// Construction
	CFauveTiled();

// Constants
	enum {	// update types
		UT_NORMAL,			// rebuild color histograms, but not luma
		UT_UPDATE_LUMA,		// rebuild both color and luma histograms
		UT_REUSE_HISTOGRAM,	// reuse histograms; output mapping only
		UPDATE_TYPES
	};

// Operations
	void	FauveMulti(int nUpdateType);
	void	FauveCallback(int iThread);
	void	CalcLumaOnly(const CRect& rCrop);

// Public data
	UINT	m_arrLumaBin[COLOR_VALUES];	// luma histogram
	UINT	m_nLumaMax;	// maximum luma value

protected:
// Types
	struct TILE {
		int		nStart;
		int		nRows;
		const UINT	*pInRow;
		UINT	arrBin[COLOR_CHANNELS][COLOR_VALUES];	// histogram of each color channel
		UINT	arrLumaBin[HISTOGRAM_BINS];	// array of luma sums
	};

// Constants
	enum {	// render stages
		RST_HISTOGRAM,	// build histograms
		RST_TRANSLATE,	// map input to output
		RENDER_STAGES
	};
	enum {
		LUMA_SUM_MAX = (COLOR_VALUES - 1) * COLOR_CHANNELS,
	};

// Member data
	CArrayEx<TILE, TILE&>	m_arrTile;	// array of tiles
	int		m_nPrevHeight;		// previous tile height, for change detection
	int		m_nCropWidth;		// width of cropping rect in pixels
	UINT	m_nInStride;		// input bitmap's stride in pixels
	UINT	m_nOutStride;		// output bitmap's stride in pixels
	int		m_nUpdateType;		// update type; see enum above
	bool	m_nRenderStage;		// render stage; see enum above

// Helpers
	template<bool bUpdateLuma> void CalcHistogram(TILE& tile, int nCols, int nInStride);
	void	CalcMaxLuma();
};

