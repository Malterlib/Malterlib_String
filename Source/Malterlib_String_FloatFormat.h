// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

#include "Malterlib_String_FloatConversion.h"

namespace NMib::NStr::NPrivate
{
	struct CStrFloatType
	{
		CStrFloatShortestTraits m_Shortest;
		int64 m_DefaultDigits = 1; // fds derives the precision from the mantissa width.
		int64 m_BigDigits = 1;     // fdb derives the precision from the storage width.
		umint m_MaxDigits = 1;     // The digit buffer must have at least this many characters.
		bool m_bFastRounding = false;
	};

	constexpr CStrFloatType fg_StrFloatType(int64 _MantissaBits, int64 _ExponentBits, int64 _StorageBits);

	template <typename t_CFloat>
	constexpr CStrFloatType gc_StrFloatType = fg_StrFloatType(t_CFloat::mc_MantissaBits, t_CFloat::mc_ExponentBits, t_CFloat::mc_StorageBits);

	constexpr int64 gc_StrFloatMaxFastRoundedDigits = 19;

	template <bool tf_bNativeProducts>
	bool fg_StrFloatRoundedDigits64(uint64 _Significand, int64 _Exponent2, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits);
	extern template bool fg_StrFloatRoundedDigits64<true>(uint64, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &);
	extern template bool fg_StrFloatRoundedDigits64<false>(uint64, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &);

	template <typename tf_CBig>
	auto fg_StrBigRoundedDigits
		(
			tf_CBig const &_Significand
			, int64 _Exponent2
			, int64 _nDigits
			, int64 _MinPosition
			, ch8 *o_pDigits
			, CStrFloatDecimalDigits &o_Digits
			, int64 _nGuardBits
			, bool *o_pDecided
		)
		-> void
	;
	extern template void fg_StrBigRoundedDigits<CStrBigUnsigned32>(CStrBigUnsigned32 const &, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &, int64, bool *);
#ifdef DMibPCanDo_uint128
	extern template void fg_StrBigRoundedDigits<CStrBigUnsigned64>(CStrBigUnsigned64 const &, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &, int64, bool *);
#endif

	void fg_StrFloatRoundedDigits(CStrFloatValue const &_Value, CStrFloatType const &_Type, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits);

	enum EStrFloatNotation : uint32
	{
		EStrFloatNotation_Fixed
		, EStrFloatNotation_Exponent
		, EStrFloatNotation_ExponentLowerCase
		, EStrFloatNotation_Shortest
		, EStrFloatNotation_ShortestLowerCase
	};

	struct CStrFloatFormat
	{
		static constexpr int64 mc_MinDigitsBig = -2;       // fdb
		static constexpr int64 mc_MinDigitsRoundTrip = -3; // fdr

		int64 m_MinDigits = -1;   // A nonnegative count or one of the two mode constants. Other negative values leave the minimum unset.
		int64 m_MaxDigits = -1;   // fm
		int64 m_MinDecimals = -1; // fe
		int64 m_MaxDecimals = -1; // fn
		uint32 m_Notation = EStrFloatNotation_Fixed;
		bool m_bSign = false;
		bool m_bShowInfinity = true;
		bool m_bShowNaN = true;
		bool m_bShowSubnormal = false;
		bool m_bFractionOnly = false;
		bool m_bRemoveTrailingZeros = true;
	};

	umint fg_StrFloatFormat(CStrFloatValue const &_Value, CStrFloatType const &_Type, CStrFloatFormat const &_Format, ch8 *o_pDigits, ch8 *o_pText, umint _Capacity, aint &o_SubStrStart);
}

#include "Malterlib_String_FloatFormat.hpp"
