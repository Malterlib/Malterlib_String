// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindChar(tf_CData1 const *_pStr1, tf_CData2 _Char)
	{
		// Pointer iteration generates a faster loop when this search is inlined for each member of a character set.
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);

		for (tf_CData1 const *pStr1 = _pStr1; *pStr1; ++pStr1)
		{
			if (CChar1(*pStr1) == Char)
				return pStr1 - _pStr1;
		}

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharNoCase(tf_CData1 const *_pStr1, tf_CData2 _Char)
	{
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);
		Char = fg_CharLowerCase(Char);

		for (tf_CData1 const *pStr1 = _pStr1; *pStr1; ++pStr1)
		{
			if (fg_CharLowerCase(CChar1(*pStr1)) == Char)
				return pStr1 - _pStr1;
		}

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharReverse(tf_CData1 const *_pStr1, tf_CData2 _Char)
	{
		if (fg_StrIsEmpty(_pStr1))
			return -1;

		return fg_StrFindCharReverseLengthAware<false>(_pStr1, _Char, fg_StrLen(_pStr1));
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 _Char)
	{
		if (fg_StrIsEmpty(_pStr1))
			return -1;

		return fg_StrFindCharReverseLengthAware<true>(_pStr1, _Char, fg_StrLen(_pStr1));
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharReverseLengthAware(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _Len)
	{
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		using CChar2 = NTraits::TCUnsigned<tf_CData2>;
		// auto drops const from explicitly qualified character types so the local values can be lowercased.
		auto Char = CChar2(_Char);
		if constexpr (tf_bNoCase)
			Char = fg_CharLowerCase(Char);

		// Start one past the last character so the cursor never needs to move before the start.
		for (tf_CData1 const *pStr1 = _pStr1 + _Len; pStr1 != _pStr1;)
		{
			--pStr1;
			auto StrChar = CChar1(*pStr1);
			if constexpr (tf_bNoCase)
				StrChar = fg_CharLowerCase(StrChar);

			if (StrChar == Char)
				return pStr1 - _pStr1;
		}

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindChar(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _MaxLen)
	{
		// A shared exit for the match and NUL lets the compiler vectorize searches of known-size buffers.
		// NUL ends the search even when it is the requested character.
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);

		umint iChar = 0;
		for (; iChar != _MaxLen; ++iChar)
		{
			auto StrChar = CChar1(_pStr1[iChar]);
			if (StrChar == Char || !StrChar)
				break;
		}

		if (iChar != _MaxLen && Char && CChar1(_pStr1[iChar]) == Char)
			return iChar;

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharNoCase(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _MaxLen)
	{
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);
		Char = fg_CharLowerCase(Char);

		for (umint iChar = 0; iChar != _MaxLen && _pStr1[iChar]; ++iChar)
		{
			if (fg_CharLowerCase(CChar1(_pStr1[iChar])) == Char)
				return iChar;
		}

		return -1;
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharLengthAware(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _Len)
	{
		// Convert characters by value because casting the pointer to an unsigned character pointer can prevent constant evaluation.
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);
		if constexpr (tf_bNoCase)
			Char = fg_CharLowerCase(Char);

		for (umint iChar = 0; iChar < _Len; ++iChar)
		{
			auto StrChar = CChar1(_pStr1[iChar]);
			if constexpr (tf_bNoCase)
				StrChar = fg_CharLowerCase(StrChar);

			if (StrChar == Char)
				return iChar;
		}

		return -1;
	}

	// _Char is already unsigned and lowercased when tf_bNoCase is true. Inline even in Debug because this runs for each set member.
	template <bool tf_bNoCase, typename tf_CChar, typename tf_CSetData>
	constexpr inline_always_debug bool fg_StrCharIsSetChar(tf_CChar _Char, tf_CSetData _SetChar)
	{
		auto SetChar = NTraits::TCUnsigned<tf_CSetData>(_SetChar);
		if constexpr (tf_bNoCase)
			SetChar = fg_CharLowerCase(SetChar);

		// Keep _Char on the left so the compiler can hoist its conversion out of the set loop.
		return _Char == SetChar;
	}

	// Checking membership needs no index. Pointer iteration generates a tighter loop than fg_StrFindCharLengthAware.
	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrIsCharInSet(tf_CData1 const *_pChars, umint _CharsLen, tf_CData2 _Char)
	{
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);
		if constexpr (tf_bNoCase)
			Char = fg_CharLowerCase(Char);

		// Unroll short case-sensitive sets to avoid a loop for every character searched. An end pointer lets the compiler unroll
		// longer sets. A countdown generates better code when folding case.
		if (!tf_bNoCase && _CharsLen <= 4)
		{
			return (_CharsLen > 0 && fg_StrCharIsSetChar<tf_bNoCase>(Char, _pChars[0]))
				|| (_CharsLen > 1 && fg_StrCharIsSetChar<tf_bNoCase>(Char, _pChars[1]))
				|| (_CharsLen > 2 && fg_StrCharIsSetChar<tf_bNoCase>(Char, _pChars[2]))
				|| (_CharsLen > 3 && fg_StrCharIsSetChar<tf_bNoCase>(Char, _pChars[3]))
			;
		}

		if constexpr (tf_bNoCase)
		{
			tf_CData1 const *pChar = _pChars;
			for (umint nLeft = _CharsLen; nLeft > 0; --nLeft, ++pChar)
			{
				if (fg_StrCharIsSetChar<tf_bNoCase>(Char, *pChar))
					return true;
			}
		}
		else
		{
			tf_CData1 const *pEnd = _pChars + _CharsLen;
			for (tf_CData1 const *pChar = _pChars; pChar != pEnd; ++pChar)
			{
				if (fg_StrCharIsSetChar<tf_bNoCase>(Char, *pChar))
					return true;
			}
		}

		return false;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharReverse(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _MaxLen)
	{
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		CChar1 const *pStartPos = (CChar1 const *)_pStr1;
		CChar1 const *pCurPos = pStartPos;

		while (umint(pCurPos - pStartPos) < _MaxLen && *pCurPos)
			++pCurPos;

		return fg_StrFindCharReverseLengthAware<false>(_pStr1, _Char, pCurPos - pStartPos);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 _Char, umint _MaxLen)
	{
		using CChar1 = NTraits::TCUnsigned<tf_CData1>;
		CChar1 const *pStartPos = (CChar1 const *)_pStr1;
		CChar1 const *pCurPos = pStartPos;

		while (umint(pCurPos - pStartPos) < _MaxLen && *pCurPos)
			++pCurPos;

		return fg_StrFindCharReverseLengthAware<true>(_pStr1, _Char, pCurPos - pStartPos);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindChars(tf_CData1 const *_pStr1, tf_CData2 const *_pChars)
	{
		tf_CData1 const *pChar = _pStr1;
		while (*pChar)
		{
			if (fg_StrFindChar(_pChars, *pChar) >= 0)
				return pChar - _pStr1;
			++pChar;
		}
		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindChars(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars)
	{
		tf_CData1 const *pChar = _pStr1;
		tf_CData1 const *pEnd = _pStr1 + _Len;
		while (pChar < pEnd && *pChar)
		{
			if (fg_StrFindChar(_pChars, *pChar) >= 0)
				return pChar - _pStr1;
			++pChar;
		}
		return -1;
	}

	template <bool tf_bNoCase, bool tf_bReverse, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsLengthAware(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars, umint _CharsLen)
	{
		if (_Len == 0 || _CharsLen == 0)
			return -1;

		// Mark the single-character case unlikely to keep the general set search on the fallthrough path.
		if (_CharsLen == 1) [[unlikely]]
		{
			if constexpr (tf_bReverse)
				return fg_StrFindCharReverseLengthAware<tf_bNoCase>(_pStr1, _pChars[0], _Len);
			else
				return fg_StrFindCharLengthAware<tf_bNoCase>(_pStr1, _pChars[0], _Len);
		}

		// Unsigned conversion prevents sign extension when the character widths differ. Passing by value drops volatile qualifiers.

		if constexpr (tf_bReverse)
		{
			for (umint iSource = _Len; iSource > 0; --iSource)
			{
				if (fg_StrIsCharInSet<tf_bNoCase>(_pChars, _CharsLen, _pStr1[iSource - 1]))
					return iSource - 1;
			}
		}
		else
		{
			for (umint iSource = 0; iSource < _Len; ++iSource)
			{
				if (fg_StrIsCharInSet<tf_bNoCase>(_pChars, _CharsLen, _pStr1[iSource]))
					return iSource;
			}
		}

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindChars(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars, umint _CharsLen)
	{
		return fg_StrFindCharsLengthAware<false, false>(_pStr1, _Len, _pChars, _CharsLen);
	}

	template <bool tf_bNoCase, bool tf_bReverse, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsLengthAware(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars)
	{
		if (_Len == 0)
			return -1;

		// Inline the search and its wrappers so the compiler can fold fg_StrLen when the set is a literal.
		return fg_StrFindCharsLengthAware<tf_bNoCase, tf_bReverse>(_pStr1, _Len, _pChars, fg_StrLen(_pChars));
	}

	template <bool tf_bNoCase, bool tf_bReverse, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsNullTerminatedLengthAware(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen, umint _CharsLen)
	{
		if (_CharsLen == 0)
			return -1;

		if constexpr (!tf_bReverse)
		{
			if (_CharsLen == 1) [[unlikely]]
			{
				// Keep the set unread when the limit is zero or the string is empty, as for larger sets.
				if (_MaxLen == 0 || fg_StrIsEmpty(_pStr1))
					return -1;

				if constexpr (tf_bNoCase)
					return fg_StrFindCharNoCase(_pStr1, _pChars[0], _MaxLen);
				else
					return fg_StrFindChar(_pStr1, _pChars[0], _MaxLen);
			}

			// Measure the string only for reverse searches so a forward match can return without scanning the rest.
			for (umint iChar = 0; iChar < _MaxLen && _pStr1[iChar]; ++iChar)
			{
				if (fg_StrIsCharInSet<tf_bNoCase>(_pChars, _CharsLen, _pStr1[iChar]))
					return iChar;
			}

			return -1;
		}

		return fg_StrFindCharsLengthAware<tf_bNoCase, tf_bReverse>(_pStr1, fg_StrLen(_pStr1, _MaxLen), _pChars, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindChars(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen, umint _CharsLen)
	{
		return fg_StrFindCharsNullTerminatedLengthAware<false, false>(_pStr1, _pChars, _MaxLen, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindCharsNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars)
	{
		tf_CData1 const *pChar = _pStr1;
		while (*pChar)
		{
			if (fg_StrFindCharNoCase(_pChars, *pChar) >= 0)
				return pChar - _pStr1;
			++pChar;
		}
		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsNoCase(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars, umint _CharsLen)
	{
		return fg_StrFindCharsLengthAware<true, false>(_pStr1, _Len, _pChars, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen, umint _CharsLen)
	{
		return fg_StrFindCharsNullTerminatedLengthAware<true, false>(_pStr1, _pChars, _MaxLen, _CharsLen);
	}

	// Return the index of the last string character found in the NUL-terminated set, or -1.
	// With tf_bCapped, search at most _MaxLen characters. A zero cap or an empty string leaves the set unread.
	// An empty set saves a full scan of the string.
	template <bool tf_bNoCase, bool tf_bCapped, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverseOfNullTerminatedSet(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		if ((tf_bCapped && _MaxLen == 0) || fg_StrIsEmpty(_pStr1) || fg_StrIsEmpty(_pChars))
			return -1;

		umint Len = 0;
		if constexpr (tf_bCapped)
			Len = fg_StrLen(_pStr1, _MaxLen);
		else
			Len = fg_StrLen(_pStr1);

		return fg_StrFindCharsLengthAware<tf_bNoCase, true>(_pStr1, Len, _pChars);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pChars)
	{
		return fg_StrFindCharsReverseOfNullTerminatedSet<false, false>(_pStr1, _pChars, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverse(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars, umint _CharsLen)
	{
		return fg_StrFindCharsLengthAware<false, true>(_pStr1, _Len, _pChars, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen, umint _CharsLen)
	{
		return fg_StrFindCharsNullTerminatedLengthAware<false, true>(_pStr1, _pChars, _MaxLen, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars)
	{
		return fg_StrFindCharsReverseOfNullTerminatedSet<true, false>(_pStr1, _pChars, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverseNoCase(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pChars, umint _CharsLen)
	{
		return fg_StrFindCharsLengthAware<true, true>(_pStr1, _Len, _pChars, _CharsLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen, umint _CharsLen)
	{
		return fg_StrFindCharsNullTerminatedLengthAware<true, true>(_pStr1, _pChars, _MaxLen, _CharsLen);
	}

	// Return the index of the first string character found in the NUL-terminated set, or -1.
	// Search at most _MaxLen characters and stop at NUL.
	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsOfNullTerminatedSet(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		if (_MaxLen == 0 || fg_StrIsEmpty(_pStr1))
			return -1;

		// The compiler can fold fg_StrLen when the set is a literal.
		return fg_StrFindCharsNullTerminatedLengthAware<tf_bNoCase, false>(_pStr1, _pChars, _MaxLen, fg_StrLen(_pChars));
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindChars(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		return fg_StrFindCharsOfNullTerminatedSet<false>(_pStr1, _pChars, _MaxLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		return fg_StrFindCharsOfNullTerminatedSet<true>(_pStr1, _pChars, _MaxLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		return fg_StrFindCharsReverseOfNullTerminatedSet<false, true>(_pStr1, _pChars, _MaxLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		return fg_StrFindCharsReverseOfNullTerminatedSet<true, true>(_pStr1, _pChars, _MaxLen);
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindIterator(tf_CData1 &_Str1, tf_CData2 &_Str2)
	{
		using CData1 = tf_CData1;
		using CData2 = tf_CData2;
		CData1 Str1Start = _Str1;
		CData1 Str1 = Str1Start;
		CData2 Str2 = _Str2;

		while (Str1)
		{
			CData1 Str1Current = Str1;
			CData2 Str2Current = Str2;
			while (1)
			{
				ch32 Data1 = 0;
				ch32 Data2 = 0;
				if constexpr (tf_bNoCase)
				{
					Data1 = fg_CharLowerCase(*Str1Current);
					Data2 = fg_CharLowerCase(*Str2Current);
				}
				else
				{
					Data1 = *Str1Current;
					Data2 = *Str2Current;
				}
				if (Data1 != Data2)
					break;
				++Str1Current;
				++Str2Current;
				if (!(Str2Current))
					return Str1 - Str1Start;
				if (!(Str1Current))
					return -1;
			}

			++Str1;
		}
		return -1;
	}

	template <bool tf_bNoCase, bool tf_bCheckLen, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFind(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;
		CData1 const *pStr1Start = (CData1 const *)_pStr1;
		CData1 const *pStr1 = pStr1Start;
		CData1 const *pStr1End = pStr1Start + _Len;
		CData2 const *pStr2 = (CData2 const *)_pStr2;

		while (*pStr1)
		{
			if constexpr (tf_bCheckLen)
			{
				if (pStr1 >= pStr1End)
					return -1;
			}

			CData1 const *pStr1Current = pStr1;
			CData2 const *pStr2Current = pStr2;
			while (1)
			{
				CData1 Data1;
				CData2 Data2;
				if constexpr (tf_bNoCase)
				{
					Data1 = fg_CharLowerCase(*pStr1Current);
					Data2 = fg_CharLowerCase(*pStr2Current);
				}
				else
				{
					Data1 = *pStr1Current;
					Data2 = *pStr2Current;
				}
				if (Data1 != Data2)
					break;
				++pStr1Current;
				++pStr2Current;
				if (!(*pStr2Current))
					return pStr1 - pStr1Start;
				if constexpr (tf_bCheckLen)
				{
					if (pStr1Current >= pStr1End)
						return -1;
				}
				if (!(*pStr1Current))
					return -1;
			}

			++pStr1;
		}
		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFind(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrFind<false, false>(_pStr1, _pStr2, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrFind<true, false>(_pStr1, _pStr2, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFind(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _MaxLen)
	{
		return fg_StrFind<false, true>(_pStr1, _pStr2, _MaxLen);
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindLengthAware(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pStr2, umint _FindLen)
	{
		if (_FindLen == 0)
			return -1;
		if (_FindLen > _Len)
			return -1;

		for (umint iSource = 0; iSource <= _Len - _FindLen; ++iSource)
		{
			if (fg_StrStartsWith<tf_bNoCase, true, true, true, true>(_pStr1 + iSource, _pStr2, _Len - iSource, _FindLen))
				return iSource;
		}

		return -1;
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindLengthAware(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pStr2)
	{
		umint FindLen = fg_StrLen(_pStr2);
		return fg_StrFindLengthAware<tf_bNoCase>(_pStr1, _Len, _pStr2, FindLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFind(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pStr2, umint _FindLen)
	{
		return fg_StrFindLengthAware<false>(_pStr1, _Len, _pStr2, _FindLen);
	}

	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindNullTerminatedLengthAware(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _MaxLen, umint _FindLen)
	{
		if (_FindLen == 0)
			return -1;

		for (umint iSource = 0; iSource < _MaxLen && _pStr1[iSource]; ++iSource)
		{
			umint MaxLen = _MaxLen == TCLimitsInt<umint>::mc_Max ? TCLimitsInt<umint>::mc_Max : _MaxLen - iSource;

			if (fg_StrStartsWith<tf_bNoCase, true, false, true, true>(_pStr1 + iSource, _pStr2, MaxLen, _FindLen))
				return iSource;
		}

		return -1;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFind(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _MaxLen, umint _FindLen)
	{
		return fg_StrFindNullTerminatedLengthAware<false>(_pStr1, _pStr2, _MaxLen, _FindLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _MaxLen)
	{
		return fg_StrFind<true, true>(_pStr1, _pStr2, _MaxLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindNoCase(tf_CData1 const *_pStr1, umint _Len, tf_CData2 const *_pStr2, umint _FindLen)
	{
		return fg_StrFindLengthAware<true>(_pStr1, _Len, _pStr2, _FindLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _MaxLen, umint _FindLen)
	{
		return fg_StrFindNullTerminatedLengthAware<true>(_pStr1, _pStr2, _MaxLen, _FindLen);
	}

	template <bool tf_bNoCase, bool tf_bHasLen, bool tf_bHasFindLen, typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _FindLen)
	{
		if constexpr (!tf_bHasLen)
		{
			if (!(*_pStr1))
				return -1;
		}
		if constexpr (!tf_bHasFindLen)
		{
			if (!(*_pStr2))
				return -1;
		}

		umint FindLen = 0;
		if constexpr (tf_bHasFindLen)
		{
			if (_FindLen == 0)
				return -1;
			if constexpr (tf_bHasLen)
			{
				if (_FindLen > _Len)
					return -1;
			}
			FindLen = _FindLen;
		}
		else
			FindLen = fg_StrLen(_pStr2);

		umint Len = 0;
		if constexpr (tf_bHasLen)
		{
			if (_Len == 0)
				return -1;
			Len = _Len;
		}
		else
			Len = fg_StrLen(_pStr1);

		// Check the pattern's last character first to skip candidates that share a long prefix with the pattern.
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;
		auto fLower = [](auto _Char)
			{
				if constexpr (tf_bNoCase)
					return fg_CharLowerCase(_Char);
				else
					return _Char;
			}
		;

		CData2 Last = fLower(CData2(_pStr2[FindLen - 1]));
		for (umint iEnd = Len; iEnd >= FindLen; --iEnd)
		{
			if (fLower(CData1(_pStr1[iEnd - 1])) != Last)
				continue;

			umint nMatched = 1;
			while (nMatched < FindLen && fLower(CData1(_pStr1[iEnd - 1 - nMatched])) == fLower(CData2(_pStr2[FindLen - 1 - nMatched])))
				++nMatched;

			if (nMatched == FindLen)
				return iEnd - FindLen;
		}

		return -1;
	}

	// Returns first character for searched string
	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrFindReverse<false, false, false>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrFindReverse<true, false, false>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrFindReverse<false, true, false>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrFindReverse<true, true, false>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverse(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _FindLen)
	{
		return fg_StrFindReverse<false, true, true>(_pStr1, _pStr2, _Len, _FindLen);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindReverseNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _FindLen)
	{
		return fg_StrFindReverse<true, true, true>(_pStr1, _pStr2, _Len, _FindLen);
	}

	template <bool tf_bNoCase, bool tf_bCheckLen, bool tf_bAuthoritativeLen, bool tf_bCheckLen2, bool tf_bAuthoritativeLen2, typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;
		auto *pStr1 = _pStr1;
		tf_CData1 const *pStr1End;
		if constexpr (tf_bCheckLen)
		{
			if (_Len == TCLimitsInt<umint>::mc_Max)
				pStr1End = (tf_CData1 const *)TCLimitsInt<umint>::mc_Max;
			else
				pStr1End = pStr1 + _Len;
		}

		auto *pStr2 = _pStr2;
		tf_CData2 const *pStr2End;
		if constexpr (tf_bCheckLen2)
		{
			if (_Len2 == TCLimitsInt<umint>::mc_Max)
				pStr2End = (tf_CData2 const *)TCLimitsInt<umint>::mc_Max;
			else
				pStr2End = pStr2 + _Len2;
		}

		while (true)
		{
			if constexpr (tf_bCheckLen)
			{
				if (pStr1 >= pStr1End)
					break;
			}
			if constexpr (tf_bCheckLen2)
			{
				if (pStr2 >= pStr2End)
					break;
			}

			if constexpr (!tf_bAuthoritativeLen)
			{
				if (!(*pStr1))
					break;
			}
			if constexpr (!tf_bAuthoritativeLen2)
			{
				if (!(*pStr2))
					break;
			}

			CData1 Data1 = 0;
			CData2 Data2 = 0;
			if constexpr (tf_bNoCase)
			{
				Data1 = fg_CharLowerCase(CData1(*pStr1));
				Data2 = fg_CharLowerCase(CData2(*pStr2));
			}
			else
			{
				Data1 = *pStr1;
				Data2 = *pStr2;
			}

			if (Data1 != Data2)
				break;

			++pStr1;
			++pStr2;
		}

		if constexpr (tf_bCheckLen2)
		{
			if (pStr2 >= pStr2End)
				return true;
		}

		if constexpr (tf_bAuthoritativeLen2)
			return false;

		return *pStr2 == 0;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrStartsWith<false, false, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrStartsWith<true, false, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrStartsWith<false, true, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		return fg_StrStartsWith<false, true, false, true, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, _Len2);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrStartsWith<true, true, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrStartsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		return fg_StrStartsWith<true, true, false, true, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, _Len2);
	}

	template <bool tf_bNoCase, bool tf_bCheckLen, bool tf_bAuthoritativeLen, bool tf_bCheckLen2, bool tf_bAuthoritativeLen2, typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		umint Len1 = 0;
		if constexpr (tf_bCheckLen && tf_bAuthoritativeLen)
			Len1 = _Len;
		else if constexpr (tf_bCheckLen)
			Len1 = fg_StrLen(_pStr1, _Len);
		else
			Len1 = fg_StrLen(_pStr1);

		umint Len2 = 0;
		if constexpr (tf_bCheckLen2 && tf_bAuthoritativeLen2)
			Len2 = _Len2;
		else if constexpr (tf_bCheckLen2)
			Len2 = fg_StrLen(_pStr2, _Len2);
		else
			Len2 = fg_StrLen(_pStr2);

		if (Len2 > Len1)
			return false;

		// Convert characters by value to compare as unsigned during constant evaluation.
		using CData1 = NTraits::TCUnsigned<tf_CData1>;
		using CData2 = NTraits::TCUnsigned<tf_CData2>;
		for (umint iChar = 1; iChar <= Len2; ++iChar)
		{
			CData1 Data1 = CData1(_pStr1[Len1 - iChar]);
			CData2 Data2 = CData2(_pStr2[Len2 - iChar]);
			if constexpr (tf_bNoCase)
			{
				Data1 = fg_CharLowerCase(Data1);
				Data2 = fg_CharLowerCase(Data2);
			}

			if (Data1 != Data2)
				return false;
		}

		return true;
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrEndsWith<false, false, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2)
	{
		return fg_StrEndsWith<true, false, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, 0, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrEndsWith<false, true, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWith(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		return fg_StrEndsWith<false, true, false, true, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, _Len2);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len)
	{
		return fg_StrEndsWith<true, true, false, false, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, 0);
	}

	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrEndsWithNoCase(tf_CData1 const *_pStr1, tf_CData2 const *_pStr2, umint _Len, umint _Len2)
	{
		return fg_StrEndsWith<true, true, false, true, false, tf_CData1, tf_CData2>(_pStr1, _pStr2, _Len, _Len2);
	}
}
