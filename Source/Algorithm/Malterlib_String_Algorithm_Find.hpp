// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename tf_CData1, typename tf_CData2>
	constexpr inline_large aint fg_StrFindChar(tf_CData1 const *_pStr1, tf_CData2 _Char)
	{
		// A pointer walk that converts each character by value: an index loop compiles to a slower loop where the finds of a set inline
		// it for each character. The characters compare as unsigned, as fg_StrFindCharLengthAware compares them.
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
		// An empty string returns before it is measured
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
		// The locals are deduced from the conversions, which drop a const that an explicit character type can bring
		auto Char = CChar2(_Char);
		if constexpr (tf_bNoCase)
			Char = fg_CharLowerCase(Char);

		// From one past the last character back, so the cursor stops at the string's start instead of stepping before it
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
		// The characters compare as unsigned and convert by value, as fg_StrFindCharLengthAware compares them. The limit is checked
		// before each character is read. A match and the terminator leave the loop through one exit, which keeps long searches as fast
		// as one check per character and lets the compiler vectorize a search of a buffer it knows the size of; the terminator is never
		// found, so a search for it ends there too.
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
		// Each character converts by value, so the string's pointer isn't cast, which a constant expression only allows to its own type.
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

	// Whether the already converted _Char is _SetChar, converted as fg_StrIsCharInSet converts the characters of its set. Inlined also
	// in Debug builds, as it is called for each character of a set.
	template <bool tf_bNoCase, typename tf_CChar, typename tf_CSetData>
	constexpr inline_always_debug bool fg_StrCharIsSetChar(tf_CChar _Char, tf_CSetData _SetChar)
	{
		auto SetChar = NTraits::TCUnsigned<tf_CSetData>(_SetChar);
		if constexpr (tf_bNoCase)
			SetChar = fg_CharLowerCase(SetChar);

		// The searched character first, which lets the compiler keep its conversion out of a loop over the set
		return _Char == SetChar;
	}

	// Whether _Char is one of the _CharsLen characters at _pChars. Membership only, with a pointer, which compiles to a tighter loop
	// than the index of fg_StrFindCharLengthAware. The characters compare as it compares them.
	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_large bool fg_StrIsCharInSet(tf_CData1 const *_pChars, umint _CharsLen, tf_CData2 _Char)
	{
		auto Char = NTraits::TCUnsigned<tf_CData2>(_Char);
		if constexpr (tf_bNoCase)
			Char = fg_CharLowerCase(Char);

		// A case-sensitive set of up to four characters is compared character by character, without a loop whose handling would cost
		// at every character searched, and a larger one walks to its end pointer, one past its last character, which lets the compiler
		// unroll the loop. A no-case set counts down, as both handle its lowering worse.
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

		// A set of one character is a search for that character, which needs no loop over the set. It is the unlikely branch, so the
		// search of a larger set doesn't jump around it.
		if (_CharsLen == 1) [[unlikely]]
		{
			if constexpr (tf_bReverse)
				return fg_StrFindCharReverseLengthAware<tf_bNoCase>(_pStr1, _pChars[0], _Len);
			else
				return fg_StrFindCharLengthAware<tf_bNoCase>(_pStr1, _pChars[0], _Len);
		}

		// The characters compare as unsigned, as fg_StrFindChar compares them, so a character of a signed type matches the same one of
		// a wider type. Each is passed by value, which drops a volatile of its type.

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

		// fg_StrLen measures the set, which the compiler folds for a literal, so the search of a literal set has its length at compile
		// time. That needs the literal to reach it, so this and the finds of a null-terminated set that call it are always inlined. A
		// set passed as a string object gives its length without either.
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
				// The set is read only when there is something to search, as the search of a larger set reads it
				if (_MaxLen == 0 || fg_StrIsEmpty(_pStr1))
					return -1;

				if constexpr (tf_bNoCase)
					return fg_StrFindCharNoCase(_pStr1, _pChars[0], _MaxLen);
				else
					return fg_StrFindChar(_pStr1, _pChars[0], _MaxLen);
			}

			// One pass, which stops at the first match before it reaches the end, with the matcher of fg_StrFindCharsLengthAware.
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

	// The last character of the null-terminated _pStr1, up to _MaxLen with tf_bCapped, that is one of the null-terminated set _pChars. A
	// zero limit or an empty string returns before the set is read, and an empty set before the string is measured.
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

	// The first character of the null-terminated _pStr1, up to _MaxLen, that is one of the null-terminated set _pChars.
	template <bool tf_bNoCase, typename tf_CData1, typename tf_CData2>
	constexpr inline_small aint fg_StrFindCharsOfNullTerminatedSet(tf_CData1 const *_pStr1, tf_CData2 const *_pChars, umint _MaxLen)
	{
		if (_MaxLen == 0 || fg_StrIsEmpty(_pStr1))
			return -1;

		// As the length-aware find of a null-terminated set, the set is measured with fg_StrLen, which the compiler folds for a literal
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

		// Each end of a match, from the last character back to the first that leaves room for the pattern, which isn't empty. The
		// scan looks for the pattern's last character, and compares the rest of the pattern backwards where it finds it.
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

		// The characters convert by value, unsigned, as fg_StrStartsWith compares them.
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
