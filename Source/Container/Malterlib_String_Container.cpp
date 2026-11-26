// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

namespace NMib::NStr
{
	// Return the encoding and byte order named by the leading byte-order mark, or mc_None if none matches.
	// Check UTF-32LE before UTF-16LE because both marks start with FF FE.
	ETextSignature fg_GetTextSignature(uint8 const *_pData, umint _nBytes)
	{
		if (_nBytes >= 4 && _pData[0] == 0x00 && _pData[1] == 0x00 && _pData[2] == 0xFE && _pData[3] == 0xFF)
			return ETextSignature::mc_UTF32BigEndian;
		if (_nBytes >= 4 && _pData[0] == 0xFF && _pData[1] == 0xFE && _pData[2] == 0x00 && _pData[3] == 0x00)
			return ETextSignature::mc_UTF32LittleEndian;
		if (_nBytes >= 3 && _pData[0] == 0xEF && _pData[1] == 0xBB && _pData[2] == 0xBF)
			return ETextSignature::mc_UTF8;
		if (_nBytes >= 2 && _pData[0] == 0xFF && _pData[1] == 0xFE)
			return ETextSignature::mc_UTF16LittleEndian;
		if (_nBytes >= 2 && _pData[0] == 0xFE && _pData[1] == 0xFF)
			return ETextSignature::mc_UTF16BigEndian;

		return ETextSignature::mc_None;
	}

	CStr fg_ReadTextStream(NStream::CBinaryStream &_Stream, bool _bAssumeUTF8)
	{
		CMibFilePos Pos = _Stream.f_GetPosition();
		CMibFilePos Size = _Stream.f_GetLength() - Pos;

		uint8 Signature[4];

		_Stream.f_ConsumeBytes(Signature, fg_Min(Size, 4));
		auto TextSignature = fg_GetTextSignature(Signature, umint(fg_Min(Size, 4)));

		if (TextSignature == ETextSignature::mc_UTF32BigEndian)
		{
			// UTF-32 encoding
			_Stream.f_SetPosition(Pos + 4);

			umint StrSize = ((Size - 4) >> 2);
			CUStr NewStr;
			ch32 *pStr = NewStr.f_GetStr(StrSize + 1);
			_Stream.f_ConsumeBytes(pStr, StrSize << 2);
			pStr[StrSize] = 0; // Null terminate
			NewStr.f_SetStrLen(StrSize);

#ifdef DMibPLittleEndian
			ch32 *pStrTemp = NewStr.f_GetStrUniqueWritable();
			while (*pStrTemp)
			{
				*pStrTemp = fg_ByteSwap(*pStrTemp);
				++pStrTemp;
			}
#endif
			return NewStr;
		}
		else if (TextSignature == ETextSignature::mc_UTF32LittleEndian)
		{
			// UTF-32 encoding
			_Stream.f_SetPosition(Pos + 4);

			umint StrSize = ((Size - 4) >> 2);
			CUStr NewStr;
			ch32 *pStr = NewStr.f_GetStr(StrSize + 1);
			_Stream.f_ConsumeBytes(pStr, StrSize << 2);
			pStr[StrSize] = 0; // Null terminate
			NewStr.f_SetStrLen(StrSize);

#ifndef DMibPLittleEndian
			ch32 *pStrTemp = NewStr.f_GetStrUniqueWritable();
			while (*pStrTemp)
			{
				*pStrTemp = fg_ByteSwap(*pStrTemp);
				++pStrTemp;
			}
#endif
			return NewStr;
		}
		else if (TextSignature == ETextSignature::mc_UTF8)
		{
			// UTF-8 encoding
			_Stream.f_SetPosition(Pos + 3);
			umint StrSize = Size - 3;
			CStr NewStr;
			ch8 *pStr = NewStr.f_GetStr(StrSize + 1);
			_Stream.f_ConsumeBytes(pStr, StrSize);
			pStr[StrSize] = 0; // Null terminate
			NewStr.f_SetStrLen(StrSize);
			return NewStr;
		}
		else if (TextSignature == ETextSignature::mc_UTF16LittleEndian || TextSignature == ETextSignature::mc_UTF16BigEndian)
		{
			// UTF-16 encoding
			_Stream.f_SetPosition(Pos + 2);

			umint StrSize = ((Size - 2) >> 1);
			CWStr NewStr;
			ch16 *pStr = NewStr.f_GetStr(StrSize + 1);
			_Stream.f_ConsumeBytes(pStr, StrSize << 1);
			pStr[StrSize] = 0; // Null terminate
			NewStr.f_SetStrLen(StrSize);
			pStr = NewStr.f_GetStrUniqueWritable();

#ifdef DMibPLittleEndian
			if (TextSignature == ETextSignature::mc_UTF16BigEndian)
			{
				ch16 *pStrTemp = pStr;
				while (*pStrTemp)
				{
					*pStrTemp = fg_ByteSwap(*pStrTemp);
					++pStrTemp;
				}
			}
#else
			if (TextSignature == ETextSignature::mc_UTF16LittleEndian)
			{
				ch16 *pStrTemp = pStr;
				while (*pStrTemp)
				{
					*pStrTemp = fg_ByteSwap(*pStrTemp);
					++pStrTemp;
				}
			}
#endif
			return NewStr;
		}
		else if (_bAssumeUTF8)
		{
			_Stream.f_SetPosition(Pos);

			umint StrSize = Size;
			CStr NewStr;
			ch8 *pStr = NewStr.f_GetStr(StrSize + 1);
			_Stream.f_ConsumeBytes(pStr, StrSize);
			pStr[StrSize] = 0; // Null terminate
			NewStr.f_SetStrLen(StrSize);
			return NewStr;
		}
		else
		{
			// Ansi encoding
			_Stream.f_SetPosition(Pos);

			CAnsiStr NewStr;
			ch8 *pStr = NewStr.f_GetStr(Size + 1);
			_Stream.f_ConsumeBytes(pStr, Size);
			pStr[Size] = 0; // Null terminate
			NewStr.f_SetStrLen(Size);
			return NewStr;
		}
	}
}
