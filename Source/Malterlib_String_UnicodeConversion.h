// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NStr
{
	template <typename t_CChar>
	struct TCStrIteratorUnicode
	{
		using CUnsignedChar = NTraits::TCUnsigned<t_CChar>;

		TCStrIteratorUnicode(DMibKeepsArgument t_CChar const *_pStr, umint _StrLen);

		template <typename tf_CStrTraits>
		TCStrIteratorUnicode(DMibKeepsArgument TCStr<tf_CStrTraits> const &_String);

		TCStrIteratorUnicode &f_GetIterator();

		mark_nodebug inline_always ch32 operator * () const;
		mark_nodebug inline_always operator ch32 () const;
		inline_always TCStrIteratorUnicode &operator ++ ();
		inline_always smint operator - (TCStrIteratorUnicode const &_iOther) const;

	private:
		ch32 fp_Next();

		CUnsignedChar const *mp_pBegin;
		CUnsignedChar const *mp_pEnd;
		ch32 mp_Current;
	};

	// Character iterators preserve leading U+FEFF/U+FFFE. Stream decoders own BOM handling.
	struct CStrIteratorUTF8
	{
		CStrIteratorUTF8(DMibKeepsArgument ch8 const *_pStr, umint _StrLen);
		template <typename tf_CStrTraits>
		CStrIteratorUTF8(DMibKeepsArgument TCStr<tf_CStrTraits> const &_String);

		umint f_GetLastWholeCodePointPos() const;
		bool f_IsWholeCodePoint() const;
		bool f_IsBroken() const;

		CStrIteratorUTF8 &f_GetIterator();

		mark_nodebug inline_always ch32 operator * () const;
		mark_nodebug inline_always operator ch32 () const;
		inline_always smint operator - (CStrIteratorUTF8 const &_iOther) const;
		inline_always CStrIteratorUTF8 &operator ++ ();

	private:
		ch32 fp_Next();

		uch8 const *mp_pBegin;
		uch8 const *mp_pEnd;
		uch8 const *mp_pInitialBegin;
		uch8 const *mp_pLastValidBegin;
		ch32 mp_Current;
		bool mp_bWholeCodePoint;
		bool mp_bValidCodePoint;
	};

	// Input is already in native byte order; no signature detection or byte swapping.
	struct CStrIteratorUTF16
	{
		CStrIteratorUTF16(DMibKeepsArgument ch16 const *_pStr, umint _StrLen);
		template <typename tf_CStrTraits>
		CStrIteratorUTF16(DMibKeepsArgument TCStr<tf_CStrTraits> const &_String);

		mark_nodebug inline_always operator ch32 () const;
		mark_nodebug inline_always ch32 operator * () const;
		inline_always CStrIteratorUTF16 &operator ++ ();
		inline_always smint operator - (CStrIteratorUTF16 const &_iOther) const;

		CStrIteratorUTF16 &f_GetIterator();

	private:
		ch32 fp_Next();

		uch16 const *mp_pBegin;
		uch16 const *mp_pEnd;
		ch32 mp_Current;
	};

	template <typename tf_CChar, umint tf_Size = sizeof(tf_CChar)>
	TCEnableIf<sizeof(tf_CChar) == 1, CStrIteratorUTF8> fg_GetUnicodeIterator(DMibReturnsPart() tf_CChar const *_pStr, umint _Len);

	template <typename tf_CChar, umint tf_Size = sizeof(tf_CChar)>
	TCEnableIf<sizeof(tf_CChar) == 2, CStrIteratorUTF16> fg_GetUnicodeIterator(DMibReturnsPart() tf_CChar const *_pStr, umint _Len);

	template <typename tf_CChar, umint tf_Size = sizeof(tf_CChar)>
	TCEnableIf<sizeof(tf_CChar) == 4, TCStrIteratorUnicode<ch32>> fg_GetUnicodeIterator(DMibReturnsPart() tf_CChar const *_pStr, umint _Len);

	template <typename tf_FOutFunctor>
	bool fg_EncodeUTF8BOM(tf_FOutFunctor &&_fOutFunctor);

	template <bool tf_bCheckLength, typename tf_FOutFunctor>
	inline_always bool fg_EncodeUTF8Char(ch32 _Char, DMibRunsGivenFunctionInPlace tf_FOutFunctor &&_fOutFunctor);

	template <bool tf_bCheckLength, typename tf_FOutFunctor>
	inline_always bool fg_EncodeUTF16Char(ch32 _Char, DMibRunsGivenFunctionInPlace tf_FOutFunctor &&_fOutFunctor);
}

#include "Malterlib_String_UnicodeConversion.hpp"
