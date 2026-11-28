// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrUpperCase(tf_CData1 *_pStr)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		CData1 *pStr = (CData1 *)_pStr;

		while (*pStr)
		{
			if (*pStr >= 'a' && *pStr <= 'z')
				*pStr -= 0x20;

			if (*pStr >= 0xe0u && *pStr <= 0xfeu && *pStr != 0xf7u)
				*pStr -= 0x20;

			++pStr;
		}

		return _pStr;
	}

	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrUpperCase(tf_CData1 *_pStr, umint _MaxLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		CData1 *pStr = (CData1 *)_pStr;

		// _MaxLen bounds the count, and can be larger than the array, so no pointer is formed from it.
		for (umint iChar = 0; iChar < _MaxLen && pStr[iChar]; ++iChar)
		{
			CData1 &Char = pStr[iChar];
			if (Char >= 'a' && Char <= 'z')
				Char -= 0x20;

			if (Char >= 0xe0u && Char <= 0xfeu && Char != 0xf7u)
				Char -= 0x20;
		}
		return _pStr;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrUpperCase(tf_CData1 *_pDest, umint _MaxDestLen, tf_CData2 const *_pSource)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData1 const *pDestEnd = pDest + (_MaxDestLen - 1);
		CData2 const *pSource = (CData2 const *)_pSource;

		while (*pSource && pDest < pDestEnd)
		{
			if (*pSource >= 'a' && *pSource <= 'z')
				*(pDest++) = (tf_CData1)(*(pSource++) - 0x20);
			else if (*pSource >= 0xe0u && *pSource <= 0xfeu && *pSource != 0xf7u)
				*(pDest++) = (tf_CData1)(*(pSource++) - 0x20);
			else
				*(pDest++) = (tf_CData1)(*(pSource++));
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrUpperCase(tf_CData1 *_pDest, umint _MaxDestLen, tf_CData2 const *_pSource, umint _SourceLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData1 const *pDestEnd = pDest + (_MaxDestLen - 1);
		CData2 const *pSource = (CData2 const *)_pSource;
		CData2 const *pSourceEnd = pSource + _SourceLen;

		while (*pSource && pSource < pSourceEnd && pDest < pDestEnd)
		{
			if (*pSource >= 'a' && *pSource <= 'z')
				*(pDest++) = (tf_CData1)(*(pSource++) - 0x20);
			else if (*pSource >= 0xe0u && *pSource <= 0xfeu && *pSource != 0xf7u)
				*(pDest++) = (tf_CData1)(*(pSource++) - 0x20);
			else
				*(pDest++) = (tf_CData1)(*(pSource++));
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrUpperCase(tf_CData1 *_pDest, tf_CData2 const *_pSource, umint _SourceLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData2 const *pSource = (CData2 const *)_pSource;
		CData2 const *pSourceEnd = pSource + _SourceLen;

		while (*pSource && pSource < pSourceEnd)
		{
			if (*pSource >= 'a' && *pSource <= 'z')
				*(pDest++) = (CData1)(*(pSource++) - 0x20);
			else if (*pSource >= 0xe0u && *pSource <= 0xfeu && *pSource != 0xf7u)
				*(pDest++) = (CData1)(*(pSource++) - 0x20);
			else
				*(pDest++) = (CData1)*(pSource++);
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrLowerCase(tf_CData1 *_pStr)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;

		CData1 *pStr = (CData1 *)_pStr;

		while (*pStr)
		{
			if (*pStr >= 'A' && *pStr <= 'Z')
				*pStr += 'a' - 'A';
			if (*pStr >= 0xc0u && *pStr <= 0xdeu && *pStr != 0xd7u)
				*pStr += 0xe0u - 0xc0u;
			++pStr;
		}

		return _pStr;
	}

	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrLowerCase(tf_CData1 *_pStr, umint _MaxLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;

		CData1 *pStr = (CData1 *)_pStr;

		for (umint iChar = 0; iChar < _MaxLen && pStr[iChar]; ++iChar)
		{
			CData1 &Char = pStr[iChar];
			if (Char >= 'A' && Char <= 'Z')
				Char += 'a' - 'A';
			if (Char >= 0xc0u && Char <= 0xdeu && Char != 0xd7u)
				Char += 0xe0u - 0xc0u;
		}

		return _pStr;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrLowerCase(tf_CData1 *_pDest, umint _MaxDestLen, tf_CData2 const *_pSource)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData1 const *pDestEnd = pDest + (_MaxDestLen - 1);
		CData2 const *pSource = (CData2 const *)_pSource;

		while (*pSource && pDest < pDestEnd)
		{
			if (*pSource >= 'A' && *pSource <= 'Z')
				*(pDest++) = (tf_CData1)(*(pSource++) + ('a' - 'A'));
			else if (*pSource >= 0xc0u && *pSource <= 0xdeu && *pSource != 0xd7u)
				*(pDest++) = (tf_CData1)(*(pSource++) + (0xe0u - 0xc0u));
			else
				*(pDest++) = (tf_CData1)(*(pSource++));
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrLowerCase(tf_CData1 *_pDest, umint _MaxDestLen, tf_CData2 const *_pSource, umint _SourceLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData1 const *pDestEnd = pDest + (_MaxDestLen - 1);
		CData2 const *pSource = (CData2 const *)_pSource;
		CData2 const *pSourceEnd = pSource + _SourceLen;

		while (*pSource && pSource < pSourceEnd && pDest < pDestEnd)
		{
			if (*pSource >= 'A' && *pSource <= 'Z')
				*(pDest++) = (tf_CData1)(*(pSource++) + ('a' - 'A'));
			else if (*pSource >= 0xc0u && *pSource <= 0xdeu && *pSource != 0xd7u)
				*(pDest++) = (tf_CData1)(*(pSource++) + (0xe0u - 0xc0u));
			else
				*(pDest++) = (tf_CData1)(*(pSource++));
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_large tf_CData1 *fg_StrLowerCase(tf_CData1 *_pDest, tf_CData2 const *_pSource, umint _SourceLen)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;

		CData1 *pDest = (CData1 *)_pDest;
		CData2 const *pSource = (CData2 const *)_pSource;
		CData2 const *pSourceEnd = pSource + _SourceLen;

		while (*pSource && pSource < pSourceEnd)
		{
			if (*pSource >= 'A' && *pSource <= 'Z')
				*(pDest++) = (tf_CData1)(*(pSource++) + ('a' - 'A'));
			else if (*pSource >= 0xc0u && *pSource <= 0xdeu && *pSource != 0xd7u)
				*(pDest++) = (tf_CData1)(*(pSource++) + (0xe0u - 0xc0u));
			else
				*(pDest++) = (tf_CData1)(*(pSource++));
		}

		*pDest = 0;

		return _pDest;
	}

	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrCapitalize(tf_CData1 *_pStr)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;

		CData1 *pStr = (CData1 *)_pStr;

		if (*pStr)
		{
			if (*pStr >= 'a' && *pStr <= 'z')
				*pStr -= 0x20;

			if (*pStr >= 0xe0u && *pStr <= 0xfeu && *pStr != 0xf7u)
				*pStr -= 0x20;

			++pStr;
		}

		return _pStr;
	}

	template <typename tf_CData1>
	inline_large tf_CData1 *fg_StrCapitalize(tf_CData1 *_pStr, umint _MaxLen)
	{
		return fg_StrCapitalize(_pStr);
	}
}
