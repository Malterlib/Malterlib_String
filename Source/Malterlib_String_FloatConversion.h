// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NStr::NPrivate
{
	struct CStrProduct128
	{
		uint64 m_Low = 0;
		uint64 m_High = 0;
	};

	inline_always CStrProduct128 fg_StrMultiply128Pieces(uint64 _Left, uint64 _Right);
	inline_always CStrProduct128 fg_StrMultiply128(uint64 _Left, uint64 _Right);

	// The limbs run from least to most significant. A product of two limbs must fit in t_CDoubleLimb.
	template <typename t_CLimb, typename t_CDoubleLimb>
	struct TCStrBigUnsigned
	{
		using CLimb = t_CLimb;
		using CDoubleLimb = t_CDoubleLimb;

		TCStrBigUnsigned();
		TCStrBigUnsigned(TCStrBigUnsigned const &_Other);
		~TCStrBigUnsigned();

		TCStrBigUnsigned &operator = (TCStrBigUnsigned const &_Other);

		static aint fs_Compare(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right);
		static aint fs_CompareShifted(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right, umint _RightShift);
		static aint fs_CompareSum(TCStrBigUnsigned const &_Left0, TCStrBigUnsigned const &_Left1, TCStrBigUnsigned const &_Right);
		static void fs_Multiply(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right, TCStrBigUnsigned &o_Product);

		void f_Set(uint64 _Value);
		void f_Multiply(t_CLimb _Factor);
		void f_Add(t_CLimb _Value);
		void f_Add(TCStrBigUnsigned const &_Value);
		void f_SubtractShifted(TCStrBigUnsigned const &_Value, umint _Shift);
		void f_MultiplyPow5(uint64 _Power);
		void f_MultiplyPow10(uint64 _Power);
		void f_ShiftLeft(umint _nBits);
		void f_ShiftRight(umint _nBits);
		uint32 f_DivideSmallQuotient(TCStrBigUnsigned const &_Divisor);
		uint32 f_DivideSmall(uint32 _Divisor);
		void f_SetBit(umint _iBit);
		bool f_GetBit(umint _iBit) const;
		bool f_HasBitsBelow(umint _iBit) const;
		bool f_HasMixedBits(umint _iLow, umint _iHigh) const;
		uint64 f_GetBits64(umint _iBit) const;
		umint f_GetBitLength() const;
		bool f_IsZero() const;
		umint f_GetLimbCount() const;
		t_CLimb f_GetLimb(umint _iLimb) const;

		static constexpr umint mc_LimbBits = sizeof(t_CLimb) * 8;

	private:
		void fp_Reserve(umint _nLimbs);
		void fp_Trim();

		static constexpr umint mcp_nInlineLimbs = 192 / sizeof(t_CLimb);

		t_CLimb *mp_pLimbs;
		umint mp_nLimbs = 0;
		umint mp_Capacity = mcp_nInlineLimbs;
		t_CLimb mp_InlineLimbs[mcp_nInlineLimbs];
	};

	using CStrBigUnsigned32 = TCStrBigUnsigned<uint32, uint64>;
	extern template struct TCStrBigUnsigned<uint32, uint64>;

#ifdef DMibPCanDo_uint128
	using CStrBigUnsigned64 = TCStrBigUnsigned<uint64, uint128>;
	extern template struct TCStrBigUnsigned<uint64, uint128>;

	using CStrBigUnsigned = CStrBigUnsigned64;
#else
	using CStrBigUnsigned = CStrBigUnsigned32;
#endif

	// The stored approximation of 10^m_Power10 is m_PowerOfFive * 2^(m_Exponent2 + m_Power10).
	template <typename t_CBig>
	struct TCStrBigPowerOfTen
	{
		void f_Set(int64 _Power10, int64 _nPrecisionBits);
		int64 f_Scale(t_CBig const &_Value, int64 _Exponent2, int64 _nFractionBits, t_CBig &o_Scaled) const;

		t_CBig m_PowerOfFive;
		int64 m_Power10 = 0;
		int64 m_Exponent2 = 0;
		int64 m_nPrecisionBits = 0;
		bool m_bExact = false;
	};

	extern template struct TCStrBigPowerOfTen<CStrBigUnsigned32>;
#ifdef DMibPCanDo_uint128
	extern template struct TCStrBigPowerOfTen<CStrBigUnsigned64>;
#endif

	struct CStrFloatFormatTraits
	{
		int64 m_MantissaBits; // The count excludes the implicit leading bit.
		int64 m_ExponentBits;
	};

	template <typename t_CBig>
	struct TCStrFloatBits
	{
		t_CBig m_Mantissa;
		int64 m_Exponent = 0; // Raw exponent field. Zero encodes zero or a subnormal. All ones encodes infinity here.
	};

	struct CStrFloatFastBits
	{
		uint64 m_Mantissa = 0;
		int64 m_Exponent = 0; // Raw exponent field. Zero encodes zero or a subnormal. All ones encodes infinity here.
	};

	struct CStrFloatFastTraits
	{
		int64 m_MantissaBits = 0;
		int64 m_MinimumExponent = 0;
		int64 m_InfinitePower = 0;
		int64 m_SmallestPowerOfTen = 0;
		int64 m_LargestPowerOfTen = 0;
		int64 m_MinExponentRoundToEven = 0;
		int64 m_MaxExponentRoundToEven = 0;
		bool m_bApplies = false;
	};

	struct CStrDecimalMantissa
	{
		static constexpr int64 mc_nMaxDigits = 19; // Every prefix of this length fits in uint64.

		uint64 m_Mantissa = 0;    // The parser stores at most mc_nMaxDigits digits.
		int64 m_nSignificant = 0; // The count includes discarded digits and may include leading zeros for short inputs.
		int64 m_Exponent10 = 0;   // This exponent locates the last stored digit relative to the decimal point.
	};

	struct CStrFloatDecimalDigits
	{
		aint m_nDigits = 0;
		int64 m_Exponent10 = 0; // This exponent belongs to the first digit.
		bool m_bZero = false;
	};

	struct CStrFloatShortestDecimal
	{
		uint64 m_Digits = 0;
		int64 m_Exponent10 = 0; // This exponent belongs to the last digit.
	};

	struct CStrFloatShortestTraits
	{
		int64 m_MantissaBits = 0;
		int64 m_MinExponent2 = 0; // This is the exponent of the least significant bit of a subnormal.
		int64 m_SmallestPowerOfTen = 0;
		int64 m_LargestPowerOfTen = 0;
		uint64 m_Margin = 0;      // The margin measures uncertainty in units of 2^-64.
		bool m_bApplies = false;
	};

	enum EStrFloatClass : uint8
	{
		EStrFloatClass_Zero
		, EStrFloatClass_Finite
		, EStrFloatClass_Infinity
		, EStrFloatClass_QuietNaN
		, EStrFloatClass_SignalingNaN
	};

	// The formatter uses the integer significand times 2^m_Exponent2 as the magnitude of a finite nonzero value. For exponent fields
	// wider than 63 bits, the unbiased exponent is clamped to ±2^62 before subtracting the mantissa width.
	struct CStrFloatValue
	{
		CStrBigUnsigned const *m_pSignificand = nullptr; // The caller supplies storage for significands wider than 64 bits.
		uint64 m_Significand = 0;
		int64 m_Exponent2 = 0;
		EStrFloatClass m_Class = EStrFloatClass_Zero;
		bool m_bNegative = false;
		bool m_bSubnormal = false;
		bool m_bLowerGapHalf = false;                    // The gap below the magnitude is half the gap above it.
	};

	// For each 5^n that fits in 64 bits, store its inverse modulo 2^64 and the largest quotient of a uint64 divided by 5^n.
	struct CStrPowersOfFiveInverse64
	{
		constexpr CStrPowersOfFiveInverse64();

		static constexpr umint mc_nPowers = 28;

		uint64 m_Inverses[mc_nPowers];
		uint64 m_MaxQuotients[mc_nPowers];
	};

	struct CStrDecimalDigitPairs
	{
		constexpr CStrDecimalDigitPairs();

		ch8 m_Digits[200];
	};

	constexpr int64 gc_StrSmallestPowerOfFive = -342;
	constexpr int64 gc_StrLargestPowerOfFive = 350;

	// Each entry holds a normalized 128-bit approximation of 5^q, high word first. Add q to the binary exponent to use the same
	// significand for 10^q. See fg_GeneratePowersOfFive for the rounding of reciprocals.
	struct CStrPowersOfFive
	{
		uint64 m_Values[(gc_StrLargestPowerOfFive - gc_StrSmallestPowerOfFive + 1) * 2];
	};

	extern CStrPowersOfFive const gc_StrPowersOfFive;

	enum EStrDecimalConversion
	{
		EStrDecimalConversion_Zero
		, EStrDecimalConversion_Infinite
		, EStrDecimalConversion_Exact
		, EStrDecimalConversion_Approximate
	};

	EStrDecimalConversion fg_StrDecimalConversion(CStrFloatFormatTraits const &_Format, int64 _Magnitude10);
	int64 fg_StrDecimalSignificantDigits(CStrFloatFormatTraits const &_Format, int64 _Magnitude10);

	template <typename tf_CBig>
	bool fg_StrBigShortestDigits(tf_CBig const &_Significand, int64 _Exponent2, bool _bLowerGapHalf, ch8 *o_pDigits, umint _MaxDigits, CStrFloatDecimalDigits &o_Digits);
	template <typename tf_CBig>
	auto fg_StrBigShortestDigitsApproximate
		(
			tf_CBig const &_Significand
			, int64 _Exponent2
			, bool _bLowerGapHalf
			, ch8 *o_pDigits
			, umint _MaxDigits
			, CStrFloatDecimalDigits &o_Digits
			, int64 _nGuardBits
			, bool *o_pDecided
		)
		-> bool
	;
	template <typename tf_CBig>
	void fg_StrBigDecimalToFloat(CStrFloatFormatTraits const &_Format, tf_CBig &&_Digits, bool _bInexactDigits, int64 _nDigits, int64 _Exponent10, TCStrFloatBits<tf_CBig> &o_Bits);
	template <typename tf_CBig>
	void fg_StrBigDecimalToFloatApproximate(CStrFloatFormatTraits const &_Format, tf_CBig &&_Digits, bool _bInexactDigits, int64 _Exponent10, TCStrFloatBits<tf_CBig> &o_Bits);
	template <typename tf_CBig>
	bool fg_StrBigPowerOfFive(int64 _Power, umint _nBits, tf_CBig &o_Power, int64 &o_Exponent2);

	extern template bool fg_StrBigShortestDigits<CStrBigUnsigned32>(CStrBigUnsigned32 const &, int64, bool, ch8 *, umint, CStrFloatDecimalDigits &);
	extern template void fg_StrBigDecimalToFloat<CStrBigUnsigned32>(CStrFloatFormatTraits const &, CStrBigUnsigned32 &&, bool, int64, int64, TCStrFloatBits<CStrBigUnsigned32> &);
	extern template void fg_StrBigDecimalToFloatApproximate<CStrBigUnsigned32>(CStrFloatFormatTraits const &, CStrBigUnsigned32 &&, bool, int64, TCStrFloatBits<CStrBigUnsigned32> &);
	extern template bool fg_StrBigPowerOfFive<CStrBigUnsigned32>(int64, umint, CStrBigUnsigned32 &, int64 &);
	extern template bool fg_StrBigShortestDigitsApproximate<CStrBigUnsigned32>(CStrBigUnsigned32 const &, int64, bool, ch8 *, umint, CStrFloatDecimalDigits &, int64, bool *);
#ifdef DMibPCanDo_uint128
	extern template bool fg_StrBigShortestDigits<CStrBigUnsigned64>(CStrBigUnsigned64 const &, int64, bool, ch8 *, umint, CStrFloatDecimalDigits &);
	extern template void fg_StrBigDecimalToFloat<CStrBigUnsigned64>(CStrFloatFormatTraits const &, CStrBigUnsigned64 &&, bool, int64, int64, TCStrFloatBits<CStrBigUnsigned64> &);
	extern template void fg_StrBigDecimalToFloatApproximate<CStrBigUnsigned64>(CStrFloatFormatTraits const &, CStrBigUnsigned64 &&, bool, int64, TCStrFloatBits<CStrBigUnsigned64> &);
	extern template bool fg_StrBigPowerOfFive<CStrBigUnsigned64>(int64, umint, CStrBigUnsigned64 &, int64 &);
	extern template bool fg_StrBigShortestDigitsApproximate<CStrBigUnsigned64>(CStrBigUnsigned64 const &, int64, bool, ch8 *, umint, CStrFloatDecimalDigits &, int64, bool *);
#endif

	template <typename tf_CBig>
	void fg_StrBigTruncateBits(tf_CBig &o_Value, umint _nBits, int64 &o_Exponent2, bool &o_bInexact);
	template <typename tf_CInteger, typename tf_CBig>
	void fg_StrBigFromInteger(tf_CInteger const &_Value, tf_CBig &o_Big);
	template <typename tf_CInteger, typename tf_CBig>
	tf_CInteger fg_StrBigToInteger(tf_CBig const &_Big);
	template <typename tf_CFloat>
	tf_CFloat fg_StrFloatFromBits(bool _bNegative, int64 _Exponent, typename tf_CFloat::CUnsignedInteger const &_Mantissa);
	template <typename tf_CFloat>
	int64 fg_StrFloatUnbiasedExponent(typename tf_CFloat::CUnsignedInteger const &_Field);
	template <typename tf_CNative>
	constexpr int64 fg_StrNativeMantissaBits();
	template <typename tf_CNative>
	constexpr int64 fg_StrNativeSmallestNormalExponent();
	template <typename tf_CNative>
	constexpr uint64 fg_StrNativeBits(tf_CNative _Value, int64 _iBit, int64 _nBits);
	template <typename tf_CFloat>
	constexpr bool fg_StrFloatHasNativeLayout();

	template <typename tf_CFloat>
	inline_always CStrFloatFastBits fg_StrDecimalToFloatFast(uint64 _Mantissa, int64 _Exponent10);

	constexpr int64 fg_StrFloorLog10Pow2(int64 _Exponent2);
	int64 fg_StrFloorLog10Pow2Estimate(int64 _Exponent2);
	constexpr int64 fg_StrFloorLog10ThreeQuartersPow2(int64 _Exponent2);
	constexpr int64 fg_StrFloorLog2Pow10(int64 _Exponent10);
	constexpr CStrFloatShortestTraits fg_StrFloatShortestTraits(int64 _MantissaBits, int64 _ExponentBits);

	template <umint tf_nZeros>
	inline_always void fg_StrRemoveTrailingZerosStep(uint64 &o_Digits, int64 &o_Exponent10);
	inline_always void fg_StrRemoveTrailingZeros(uint64 _Digits, int64 _Exponent10, CStrFloatShortestDecimal &o_Decimal);
	inline_always aint fg_StrDecimalDigitCount(uint64 _Value);
	inline_always void fg_StrWriteDecimalDigits(uint64 _Value, ch8 *o_pDigitsEnd);

	template <bool tf_bNativeProducts, bool tf_bRemoveTrailingZeros = true>
	inline_always bool fg_StrFloatShortestDecimal(CStrFloatShortestTraits const &_Traits, uint64 _Significand, int64 _Exponent2, bool _bLowerGapHalf, CStrFloatShortestDecimal &o_Decimal);

	bool fg_StrFloatShortestDigits(CStrFloatValue const &_Value, CStrFloatShortestTraits const &_Traits, umint _MaxDigits, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits);

	template <typename tf_CFloat>
	void fg_StrFloatValue(tf_CFloat const &_Value, CStrBigUnsigned *o_pSignificand, CStrFloatValue &o_Value);

	template <typename t_CFloat>
	constexpr bool gc_bStrFloatBigSignificand = t_CFloat::mc_MantissaBits >= 64;
	template <typename tf_CFloat>
	bool fg_StrFloatShortestDigits(tf_CFloat const &_Value, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits);

	template <typename tf_CChar>
	inline_never CStrDecimalMantissa fg_StrDecimalMantissa(tf_CChar const *_pInteger, tf_CChar const *_pIntegerEnd, tf_CChar const *_pFraction, tf_CChar const *_pFractionEnd);
	template <typename tf_CFloat, typename tf_CChar>
	inline_never auto fg_StrDecimalDigitsToFloat
		(
			tf_CChar const *_pInteger
			, tf_CChar const *_pIntegerEnd
			, tf_CChar const *_pFraction
			, tf_CChar const *_pFractionEnd
			, int64 _Exponent10
			, bool _bNegative
		)
		-> tf_CFloat
	;
	template <typename tf_CFloat, typename tf_CChar>
	auto fg_StrDecimalMantissaToFloat
		(
			CStrDecimalMantissa const &_Mantissa
			, tf_CChar const *_pInteger
			, tf_CChar const *_pIntegerEnd
			, tf_CChar const *_pFraction
			, tf_CChar const *_pFractionEnd
			, int64 _Exponent10
			, bool _bNegative
		)
		-> tf_CFloat
	;

	inline_always bool fg_StrIsEightDecimalDigits(uint64 _Chunk);
	inline_always uint64 fg_StrEightDecimalDigitsValue(uint64 _Chunk);
	template <bool tf_bBounded, typename tf_CChar>
	inline_always void fg_StrReadDecimalDigits(tf_CChar const * &o_pDigit, tf_CChar const *_pEnd, uint64 &o_Value, int64 &o_nTaken);
	template <typename tf_CFloat, typename tf_CChar>
	inline_always auto fg_StrDecimalValueToFloat
		(
			uint64 _Value
			, tf_CChar const *_pInteger
			, tf_CChar const *_pIntegerEnd
			, tf_CChar const *_pFraction
			, tf_CChar const *_pFractionEnd
			, int64 _Exponent10
			, bool _bNegative
		)
		-> tf_CFloat
	;

	// The working exponent field must fit in int64.
	constexpr int64 gc_StrFloatMaxWorkingExponentBits = 63;

	template <typename t_CFloat>
	constexpr int64 gc_StrFloatWorkingExponentBits = t_CFloat::mc_ExponentBits < gc_StrFloatMaxWorkingExponentBits ? t_CFloat::mc_ExponentBits : gc_StrFloatMaxWorkingExponentBits;

	template <typename t_CFloat>
	constexpr CStrFloatFormatTraits gc_StrFloatFormatTraits = {t_CFloat::mc_MantissaBits, gc_StrFloatWorkingExponentBits<t_CFloat>};

	template <typename t_CFloat>
	constexpr umint gc_StrFloatMaxShortestDigits = umint(((t_CFloat::mc_MantissaBits + 1) * 30103) / 100000) + 2;

	// Exact conversion can require integers as wide as the magnitude of the binary exponent. This limit applies to the highest set
	// bit when formatting. Parsing allows extra room for all the digits of the significand.
	constexpr int64 gc_StrFloatMaxExactExponent2 = int64(1) << 19;

	// Parsing keeps this many extra bits for large exponents. Formatting starts with the same precision and can retry.
	constexpr int64 gc_StrFloatApproximateExtraBits = 192;

	constexpr int64 gc_StrFloatApproximateMaxExtraBits = gc_StrFloatApproximateExtraBits << 4;

	// The parsers stop accumulating large decimal exponents well beyond the range of a 63-bit exponent field.
	constexpr int64 gc_StrFloatMaxExponent10 = int64(1) << 62;
}

namespace NMib::NStr
{
	template <typename tf_CFloat, typename tf_CChar>
	bool fg_StrDecimalToFloat(tf_CChar const *_pStart, tf_CChar const *_pEnd, tf_CFloat &o_Value);
}

#include "Malterlib_String_FloatConversion.hpp"
