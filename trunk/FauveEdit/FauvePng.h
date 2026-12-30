// Copyleft 2026 Chris Korda
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or any later version.
/*
        chris korda
 
		revision history:
		rev		date	comments
        00		30dec26	initial version

*/

#pragma once

#include "PngReader.h"

class CFauve;

class CFauvePng {
public:
// Types
	#pragma pack(push)
	#pragma pack(1)
	struct FAUVE_DATA {	// Fauve persistent data
		struct FIXED {		// fixed-length portion of data
			UINT	nSignature;	// data signature
			UINT	nVersion;	// data version
			RECT	rCrop;		// cropping rectangle
			BYTE	nLumaMin;	// minimum luma value
			BYTE	nLumaMax;	// maximum luma value
			BYTE	nHueR;		// red hue shift
			BYTE	nHueG;		// green hue shift
			BYTE	nHueB;		// blue hue shift
			BYTE	nUnused;	// reserved, must be zero
			BYTE	nFlags;		// see fauve flags enum
			BYTE	nPad;		// reserved, must be zero
		};
		FIXED	fixed;			// fixed-length portion of Fauve data
		WCHAR	szOrigPath[1];	// Unicode path of original image file
	};
	struct FAUVE_CHUNK {	// define Fauve PNG chunk 
		UINT	nSize;		// chunk data size in bytes
		UINT	nType;		// chunk type (faUV)
		FAUVE_DATA	data;	// variable-length chunk data
	};
	#pragma pack(pop)

// Constants
	enum {
		FAUVE_DATA_SIGNATURE = 0xFAE92022,
		FAUVE_DATA_VERSION = 1,
	};
	enum {	// define fauve flags
		FF_ROTATION		= 0x03,	// bitmap rotation in clockwise quadrants
		FF_INVERT		= 0x04,	// if non-zero, invert output colors
	};
	static const UINT	FAUVE_CHUNK_TYPE;

// Operations
	static	bool	AppendToPngFile(LPCTSTR pszPngPath, const FAUVE_DATA::FIXED& dataIn, LPCTSTR pszOrigPath);
	static	bool	ReadFromPngFile(LPCTSTR pszPngPath, FAUVE_DATA::FIXED& dataOut, CString& sOrigPath);

protected:
	class CMyPngReader : public CPngReader {
	public:
		CString	m_sOrigPath;
		FAUVE_DATA::FIXED	m_dataOut;
		virtual	bool OnChunk();
	};
};
