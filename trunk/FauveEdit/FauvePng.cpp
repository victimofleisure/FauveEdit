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

#include "stdafx.h"
#include "FauvePng.h"

const UINT CFauvePng::FAUVE_CHUNK_TYPE = CPngReader::MakeChunkType('f', 'a', 'U', 'V');

bool CFauvePng::AppendToPngFile(LPCTSTR pszPngPath, const FAUVE_DATA::FIXED& dataIn, LPCTSTR pszOrigPath)
{
	CFile	f(pszPngPath, CFile::modeReadWrite);
	static const UINT	arrEndChunkData[3] = {0, 0x444e4549, 0x826042ae};
	UINT	arrEndChunkBuf[3];
	const int END_CHUNK_SIZE = sizeof(arrEndChunkData);
	f.Seek(-END_CHUNK_SIZE, CFile::end);
	f.Read(arrEndChunkBuf, END_CHUNK_SIZE);
	if (memcmp(arrEndChunkBuf, arrEndChunkData, END_CHUNK_SIZE)) {	// if end chunk not found
		ASSERT(0);	// unexpected file format
		return false;
	}
	FAUVE_CHUNK	chunk;
	ZeroMemory(&chunk, sizeof(chunk));
	CStringW	sOutPath(pszOrigPath);	// convert path to Unicode if necessary
	LPCWSTR	pszOutPath = sOutPath;
	int	nOutPathSize = (sOutPath.GetLength() + 1) * sizeof(WCHAR);	// include null terminator
	chunk.nSize = _byteswap_ulong(sizeof(FAUVE_DATA::FIXED) + nOutPathSize);
	chunk.nType = FAUVE_CHUNK_TYPE;
	chunk.data.fixed = dataIn;
	chunk.data.fixed.nSignature = static_cast<UINT>(FAUVE_DATA_SIGNATURE);
	chunk.data.fixed.nVersion = FAUVE_DATA_VERSION;
	const BYTE	*pCRCData = reinterpret_cast<const BYTE *>(&chunk.nType);
	UINT	nCRC = 0xffffffffL;	// per PNG specification
	nCRC = CPngReader::update_crc(nCRC, pCRCData, sizeof(FAUVE_DATA::FIXED) + sizeof(UINT));
	nCRC = CPngReader::update_crc(nCRC, reinterpret_cast<const BYTE *>(pszOutPath), nOutPathSize);
	nCRC = _byteswap_ulong(nCRC ^ 0xffffffffL);	// per PNG specification
	f.Seek(-END_CHUNK_SIZE, CFile::end);
	f.Write(&chunk, offsetof(FAUVE_CHUNK, data.szOrigPath));
	f.Write(pszOutPath, nOutPathSize);
	f.Write(&nCRC, sizeof(UINT));
	f.Write(arrEndChunkData, END_CHUNK_SIZE);
	return true;
}

bool CFauvePng::CMyPngReader::OnChunk()
{
	if (m_hdr.nType == FAUVE_CHUNK_TYPE) {	// if chunk type matches
		const BYTE	*pChunkData = ReadChunk();
		if (pChunkData == NULL)	// if chunk CRC error
			return false;
		const FAUVE_DATA	*pFauve = (const FAUVE_DATA *)pChunkData;
		if (pFauve->fixed.nSignature != FAUVE_DATA_SIGNATURE)	// if invalid signature
			return false;
		m_dataOut = pFauve->fixed;	// success
		m_sOrigPath = pFauve->szOrigPath;
	} else {	// some other chunk
		SkipChunk();
	}
	return true;
}

bool CFauvePng::ReadFromPngFile(LPCTSTR pszPngPath, FAUVE_DATA::FIXED& dataOut, CString& sOrigPath)
{
	CMyPngReader	reader;
	if (!reader.Read(pszPngPath))
		return false;
	if (reader.m_sOrigPath.IsEmpty())
		return false;
	dataOut = reader.m_dataOut;
	sOrigPath = reader.m_sOrigPath;
	return true;
}
