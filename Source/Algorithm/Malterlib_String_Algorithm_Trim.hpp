// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename tf_CData1>
	inline_small tf_CData1 *fg_StrTrimLeft(tf_CData1 *_pStr1)
	{
		return fg_StrTrimLeft(_pStr1, gc_WhiteSpaceChars);
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_small tf_CData1 *fg_StrTrimRight(tf_CData1 *_pStr1, tf_CData2 const *_pCharsToTrim)
	{
		// The end is one past the last character kept, so it stops at the string's start instead of stepping before it
		tf_CData1 *pEnd = _pStr1 + fg_StrLen(_pStr1);

		while (pEnd != _pStr1)
		{
			tf_CData1 &Last = pEnd[-1];
			tf_CData2 const *pCharsToTrim = _pCharsToTrim;

			while (*pCharsToTrim)
			{
				if constexpr (sizeof(tf_CData1) > sizeof(tf_CData2))
				{
					if (Last - *pCharsToTrim == 0)
						break;
				}
				else
				{
					if (*pCharsToTrim - Last == 0)
						break;
				}
				++pCharsToTrim;
			}

			if (!(*pCharsToTrim))
				break;

			Last = 0;

			--pEnd;
		}

		return _pStr1;
	}

	template <typename tf_CData1>
	inline_small tf_CData1 *fg_StrTrimRight(tf_CData1 *_pStr1)
	{
		return fg_StrTrimRight(_pStr1, gc_WhiteSpaceChars);
	}

	template <typename tf_CData1, typename tf_CData2>
	inline_small tf_CData1 *fg_StrTrim(tf_CData1 *_pStr1, tf_CData2 const *_pCharsToTrim)
	{
		return fg_StrTrimLeft(fg_StrTrimRight(_pStr1, _pCharsToTrim), _pCharsToTrim);
	}

	template <typename tf_CData1>
	inline_small tf_CData1 *fg_StrTrim(tf_CData1 *_pStr1)
	{
		return fg_StrTrim(_pStr1, gc_WhiteSpaceChars);
	}
}
