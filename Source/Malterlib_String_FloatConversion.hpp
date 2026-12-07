// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr::NPrivate
{
	inline_always CStrProduct128 fg_StrMultiply128Pieces(uint64 _Left, uint64 _Right)
	{
		uint64 LeftLow = uint32(_Left);
		uint64 LeftHigh = _Left >> 32;
		uint64 RightLow = uint32(_Right);
		uint64 RightHigh = _Right >> 32;

		uint64 LowLow = LeftLow * RightLow;
		uint64 HighLow = LeftHigh * RightLow;
		uint64 LowHigh = LeftLow * RightHigh;
		uint64 HighHigh = LeftHigh * RightHigh;

		uint64 Middle = (LowLow >> 32) + uint32(HighLow) + uint32(LowHigh);
		return {(Middle << 32) | uint32(LowLow), HighHigh + (HighLow >> 32) + (LowHigh >> 32) + (Middle >> 32)};
	}

	inline_always CStrProduct128 fg_StrMultiply128(uint64 _Left, uint64 _Right)
	{
#ifdef DMibPCanDo_uint128
		uint128 Product = uint128(_Left) * _Right;
		return {uint64(Product), uint64(Product >> 64)};
#else
		return fg_StrMultiply128Pieces(_Left, _Right);
#endif
	}

	template <typename tf_CInteger, typename tf_CBig>
	void fg_StrBigFromInteger(tf_CInteger const &_Value, tf_CBig &o_Big)
	{
		if constexpr (sizeof(tf_CInteger) <= 8)
			o_Big.f_Set(uint64(_Value));
		else
		{
			o_Big.f_Set(0);
			for (umint iPart = (sizeof(tf_CInteger) + 3) / 4; iPart-- > 0;)
			{
				o_Big.f_ShiftLeft(32);
				o_Big.f_Add(typename tf_CBig::CLimb(uint32(_Value >> uaint(32 * iPart))));
			}
		}
	}

	template <typename tf_CInteger, typename tf_CBig>
	tf_CInteger fg_StrBigToInteger(tf_CBig const &_Big)
	{
		if constexpr (sizeof(tf_CInteger) <= 8)
			return tf_CInteger(_Big.f_GetBits64(0));
		else
		{
			tf_CInteger Result{0};
			for (umint iLimb = _Big.f_GetLimbCount(); iLimb-- > 0;)
				Result = (Result << uaint(tf_CBig::mc_LimbBits)) | tf_CInteger(uint64(_Big.f_GetLimb(iLimb)));

			return Result;
		}
	}

	// The subnormal branch of Eisel–Lemire rounds a set guard bit up. Use this branch only for formats whose subnormal midpoints
	// need more significant decimal digits than the input mantissa can supply.
	constexpr CStrFloatFastTraits fg_StrFloatFastTraits(int64 _MantissaBits, int64 _ExponentBits)
	{
		CStrFloatFastTraits Traits;
		if (_MantissaBits > 52 || _ExponentBits > 11 || (int64(1) << (_ExponentBits - 1)) - 1 + _MantissaBits < 28)
			return Traits;

		// This computes floor(_Exponent * log10(2)) for |_Exponent| <= 1650.
		auto fFloorLog10Pow2 = [](int64 _Exponent) constexpr
			{
				return (_Exponent * 78913) >> 18;
			}
		;

		// This computes floor(_Exponent * log5(2)) for 0 <= _Exponent <= 64.
		auto fFloorLog5Pow2 = [](int64 _Exponent) constexpr
			{
				return (_Exponent * 430676558) / 1000000000;
			}
		;

		int64 Bias = (int64(1) << (_ExponentBits - 1)) - 1;
		Traits.m_MantissaBits = _MantissaBits;
		Traits.m_MinimumExponent = -Bias;
		Traits.m_InfinitePower = (int64(1) << _ExponentBits) - 1;
		Traits.m_SmallestPowerOfTen = fFloorLog10Pow2(-Bias - _MantissaBits - 64) + 1;
		Traits.m_LargestPowerOfTen = fFloorLog10Pow2(Bias + 1);
		Traits.m_MinExponentRoundToEven = -fFloorLog5Pow2(63 - _MantissaBits);
		Traits.m_MaxExponentRoundToEven = fFloorLog5Pow2(_MantissaBits + 2);
		Traits.m_bApplies = Traits.m_SmallestPowerOfTen >= gc_StrSmallestPowerOfFive && Traits.m_LargestPowerOfTen <= gc_StrLargestPowerOfFive;

		return Traits;
	}

	template <typename t_CFloat>
	constexpr CStrFloatFastTraits gc_StrFloatFastTraits = fg_StrFloatFastTraits(t_CFloat::mc_MantissaBits, t_CFloat::mc_ExponentBits);

	static_assert(fg_StrFloatFastTraits(52, 11).m_SmallestPowerOfTen == -342 && fg_StrFloatFastTraits(52, 11).m_LargestPowerOfTen == 308);
	static_assert(fg_StrFloatFastTraits(52, 11).m_MinExponentRoundToEven == -4 && fg_StrFloatFastTraits(52, 11).m_MaxExponentRoundToEven == 23);
	static_assert(fg_StrFloatFastTraits(23, 8).m_SmallestPowerOfTen == -64 && fg_StrFloatFastTraits(23, 8).m_LargestPowerOfTen == 38);
	static_assert(fg_StrFloatFastTraits(23, 8).m_MinExponentRoundToEven == -17 && fg_StrFloatFastTraits(23, 8).m_MaxExponentRoundToEven == 10);

	constexpr int64 fg_StrMaxExactPowerOfFive(uint64 _MaxSignificand)
	{
		uint64 Power = 1;
		int64 nPowers = 0;
		while (Power <= _MaxSignificand / 5)
		{
			Power *= 5;
			++nPowers;
		}
		return nPowers;
	}

	// The power of five supplies the significand bits. The factor of two goes in the exponent.
	template <typename t_CFloat>
	struct TCStrFloatNativePowersOfTen
	{
		using CNative = typename t_CFloat::CImplicitFloat;

		constexpr TCStrFloatNativePowersOfTen()
		{
			m_Powers[0] = CNative(1);
			for (umint iPower = 1; iPower <= umint(mc_MaxPower); ++iPower)
				m_Powers[iPower] = m_Powers[iPower - 1] * CNative(10);
		}

		static constexpr uint64 mc_MaxSignificand = t_CFloat::mc_MantissaBits + 1 < 64 ? uint64(1) << (t_CFloat::mc_MantissaBits + 1) : ~uint64(0);
		static constexpr int64 mc_MaxPower = fg_StrMaxExactPowerOfFive(mc_MaxSignificand);

		CNative m_Powers[mc_MaxPower + 1];
	};

	template <typename t_CFloat>
	constexpr TCStrFloatNativePowersOfTen<t_CFloat> gc_StrFloatNativePowersOfTen{};

	template <typename tf_CNative>
	constexpr int64 fg_StrNativeMantissaBits()
	{
		tf_CNative Epsilon = tf_CNative(1);
		int64 nBits = 0;
		while (tf_CNative(1) + Epsilon / tf_CNative(2) != tf_CNative(1))
		{
			Epsilon /= tf_CNative(2);
			++nBits;
		}
		return nBits;
	}

	// Below the smallest normal power of two, halving also loses a bit of precision.
	template <typename tf_CNative>
	constexpr int64 fg_StrNativeSmallestNormalExponent()
	{
		tf_CNative Epsilon = tf_CNative(1);
		for (int64 iBit = 0; iBit < fg_StrNativeMantissaBits<tf_CNative>(); ++iBit)
			Epsilon /= tf_CNative(2);

		tf_CNative Value = tf_CNative(1);
		int64 Exponent = 0;
		while (true)
		{
			tf_CNative Half = Value / tf_CNative(2);
			if (Half + Half * Epsilon == Half)
				return Exponent;

			Value = Half;
			--Exponent;
		}
	}

	// Read at most 64 bits starting at _iBit, counting from the least significant bit.
	template <typename tf_CNative>
	constexpr uint64 fg_StrNativeBits(tf_CNative _Value, int64 _iBit, int64 _nBits)
	{
		struct CBytes
		{
			uint8 m_Bytes[sizeof(tf_CNative)];
		};

		// Read only the requested bytes. Padding in types such as x87 long double has no value in a constant expression.
		CBytes Bytes = fg_BitCast<CBytes>(_Value);
		uint64 Bits = 0;
		for (int64 iBit = 0; iBit < _nBits; ++iBit)
		{
			umint iByte = umint((_iBit + iBit) / 8);
#ifndef DMibPLittleEndian
			iByte = sizeof(tf_CNative) - 1 - iByte;
#endif
			if ((Bytes.m_Bytes[iByte] >> ((_iBit + iBit) % 8)) & 1)
				Bits |= uint64(1) << iBit;
		}
		return Bits;
	}

	// Native arithmetic must round to the target precision and range. The field positions must also match because the float wrapper
	// reads the bits of the native result directly.
	template <typename tf_CFloat>
	constexpr bool fg_StrFloatHasNativeLayout()
	{
		if constexpr (!tf_CFloat::mc_bIsBuiltIn || tf_CFloat::mc_ExponentBits > gc_StrFloatMaxWorkingExponentBits)
			return false;
		else if constexpr (tf_CFloat::mc_SignBits != 1 || sizeof(typename tf_CFloat::CImplicitFloat) != sizeof(typename tf_CFloat::CUnsignedInteger))
			return false;
		else
		{
			using CNative = typename tf_CFloat::CImplicitFloat;

			constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;
			constexpr int64 c_ExponentBits = tf_CFloat::mc_ExponentBits;
			constexpr int64 c_Bias = (int64(1) << (c_ExponentBits - 1)) - 1;
			constexpr uint64 c_AllOnes = ~uint64(0);

			// Check the range and precision before constructing the test values below. Overflow would invalidate the constant expression.
			if (fg_StrNativeMantissaBits<CNative>() != c_MantissaBits || fg_StrNativeSmallestNormalExponent<CNative>() != 1 - c_Bias)
				return false;

			auto fHasFields = [](CNative _Value, uint64 _Sign, uint64 _Exponent, uint64 _Mantissa, uint64 _HigherMantissa)
				{
					if (fg_StrNativeBits(_Value, tf_CFloat::mc_SignBitPos, 1) != _Sign)
						return false;
					if (fg_StrNativeBits(_Value, tf_CFloat::mc_ExponentBitPos, c_ExponentBits) != _Exponent)
						return false;

					for (int64 iBit = 0; iBit < c_MantissaBits; iBit += 64)
					{
						int64 nBits = fg_Min(c_MantissaBits - iBit, int64(64));
						uint64 Mask = nBits < 64 ? (uint64(1) << nBits) - 1 : c_AllOnes;
						if (fg_StrNativeBits(_Value, tf_CFloat::mc_MantissaBitPos + iBit, nBits) != ((iBit == 0 ? _Mantissa : _HigherMantissa) & Mask))
							return false;
					}

					return true;
				}
			;

			CNative Epsilon = CNative(1);
			for (int64 iBit = 0; iBit < c_MantissaBits; ++iBit)
				Epsilon /= CNative(2);

			// The exponents of the factors sum to 1 + 2 + ... + 2^(c_ExponentBits - 2), which equals c_Bias.
			CNative LargestPowerOfTwo = CNative(1);
			CNative Square = CNative(2);
			for (int64 iSquare = 0; iSquare < c_ExponentBits - 1; ++iSquare)
			{
				LargestPowerOfTwo *= Square;
				if (iSquare + 1 < c_ExponentBits - 1)
					Square *= Square;
			}

			return fHasFields(CNative(1), 0, c_Bias, 0, 0)
				&& fHasFields(-CNative(1), 1, c_Bias, 0, 0)
				&& fHasFields(CNative(1) + Epsilon, 0, c_Bias, 1, 0)
				&& fHasFields(CNative(2), 0, c_Bias + 1, 0, 0)
				&& fHasFields(LargestPowerOfTwo * (CNative(2) - Epsilon), 0, 2 * c_Bias, c_AllOnes, c_AllOnes)
				&& fHasFields(CNative(__builtin_inf()), 0, 2 * c_Bias + 1, 0, 0)
				&& fHasFields(CNative(1) / LargestPowerOfTwo * (Epsilon * CNative(2)), 0, 0, 1, 0)
			;
		}
	}

	template <typename t_CFloat>
	constexpr bool gc_bStrFloatHasNativeLayout = fg_StrFloatHasNativeLayout<t_CFloat>();

	constexpr uint64 gc_StrPowersOfTen64[] =
		{
			1ull
			, 10ull
			, 100ull
			, 1000ull
			, 10000ull
			, 100000ull
			, 1000000ull
			, 10000000ull
			, 100000000ull
			, 1000000000ull
			, 10000000000ull
			, 100000000000ull
			, 1000000000000ull
			, 10000000000000ull
			, 100000000000000ull
			, 1000000000000000ull
			, 10000000000000000ull
			, 100000000000000000ull
			, 1000000000000000000ull
			, 10000000000000000000ull
		}
	;

	// Convert _Mantissa * 10^_Exponent10 to the nearest value, breaking ties toward the even significand. The caller supplies up to
	// 19 digits, or the next integer as an upper bound on a truncated input.
	template <typename tf_CFloat>
	inline_always CStrFloatFastBits fg_StrDecimalToFloatFast(uint64 _Mantissa, int64 _Exponent10)
	{
		constexpr CStrFloatFastTraits c_Traits = gc_StrFloatFastTraits<tf_CFloat>;
		constexpr int64 c_MantissaBits = c_Traits.m_MantissaBits;

		static_assert(c_Traits.m_bApplies);

		CStrFloatFastBits Bits;
		if (_Mantissa == 0 || _Exponent10 < c_Traits.m_SmallestPowerOfTen)
			return Bits;

		if (_Exponent10 > c_Traits.m_LargestPowerOfTen)
		{
			Bits.m_Exponent = c_Traits.m_InfinitePower;
			return Bits;
		}

		int LeadingZeros = 63 - int(fg_GetHighestBitSetNoZero(_Mantissa));
		uint64 Normalized = _Mantissa << LeadingZeros;

		umint iEntry = umint(_Exponent10 - gc_StrSmallestPowerOfFive) * 2;
		constexpr uint64 c_PrecisionMask = ~uint64(0) >> (c_MantissaBits + 3);
		CStrProduct128 Product = fg_StrMultiply128(Normalized, gc_StrPowersOfFive.m_Values[iEntry]);
		if ((Product.m_High & c_PrecisionMask) == c_PrecisionMask)
		{
			CStrProduct128 SecondProduct = fg_StrMultiply128(Normalized, gc_StrPowersOfFive.m_Values[iEntry + 1]);
			Product.m_Low += SecondProduct.m_High;
			if (SecondProduct.m_High > Product.m_Low)
				++Product.m_High;
		}

		int UpperBit = int(Product.m_High >> 63);
		int Shift = UpperBit + 64 - int(c_MantissaBits) - 3;
		uint64 Mantissa = Product.m_High >> Shift;

		// The fixed-point product gives floor(_Exponent10 * log2(10)). The remaining terms account for normalization and the bias.
		int64 Power2 = (((152170 + 65536) * _Exponent10) >> 16) + 63 + UpperBit - LeadingZeros - c_Traits.m_MinimumExponent;

		if (Power2 <= 0)
		{
			if (-Power2 + 1 >= 64)
				return Bits;

			Mantissa >>= -Power2 + 1;
			Mantissa += Mantissa & 1;
			Mantissa >>= 1;
			Bits.m_Exponent = Mantissa < (uint64(1) << c_MantissaBits) ? 0 : 1;
			Bits.m_Mantissa = Mantissa & ((uint64(1) << c_MantissaBits) - 1);
			return Bits;
		}

		// Rounding up already selects the even neighbor when the lower significand is odd.
		if
		(
			Product.m_Low <= 1
			&& _Exponent10 >= c_Traits.m_MinExponentRoundToEven
			&& _Exponent10 <= c_Traits.m_MaxExponentRoundToEven
			&& (Mantissa & 3) == 1
			&& (Mantissa << Shift) == Product.m_High
		)
		{
			Mantissa &= ~uint64(1);
		}

		Mantissa += Mantissa & 1;
		Mantissa >>= 1;
		if (Mantissa >= (uint64(2) << c_MantissaBits))
		{
			Mantissa = uint64(1) << c_MantissaBits;
			++Power2;
		}

		if (Power2 >= c_Traits.m_InfinitePower)
		{
			Bits.m_Exponent = c_Traits.m_InfinitePower;
			return Bits;
		}

		Bits.m_Mantissa = Mantissa & ~(uint64(1) << c_MantissaBits);
		Bits.m_Exponent = Power2;
		return Bits;
	}

	// _Exponent is the raw exponent field in the working format. Pass zero for a subnormal. For wider fields, adjust the bias
	// of normal values, map infinity to the target infinity, and flush working subnormals to zero.
	template <typename tf_CFloat>
	tf_CFloat fg_StrFloatFromBits(bool _bNegative, int64 _Exponent, typename tf_CFloat::CUnsignedInteger const &_Mantissa)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		tf_CFloat Result;
		if constexpr (tf_CFloat::mc_ExponentBits > gc_StrFloatMaxWorkingExponentBits)
		{
			constexpr int64 c_WorkingBias = (int64(1) << (gc_StrFloatMaxWorkingExponentBits - 1)) - 1;

			CUnsignedInteger Bias = (CUnsignedInteger(1) << umint(tf_CFloat::mc_ExponentBits - 1)) - CUnsignedInteger(1);
			CUnsignedInteger Exponent = CUnsignedInteger(0);
			CUnsignedInteger Mantissa = CUnsignedInteger(0);
			if (_Exponent == c_WorkingBias * 2 + 1)
				Exponent = Bias + Bias + CUnsignedInteger(1);
			else if (_Exponent != 0)
			{
				Exponent = CUnsignedInteger(uint64(_Exponent)) + (Bias - CUnsignedInteger(uint64(c_WorkingBias)));
				Mantissa = _Mantissa;
			}

			Result.f_SetAllBits(CUnsignedInteger(_bNegative ? 1 : 0), Exponent, Mantissa);
		}
		else
			Result.f_SetAllBits(CUnsignedInteger(_bNegative ? 1 : 0), CUnsignedInteger(uint64(_Exponent)), _Mantissa);

		return Result;
	}

	// Subnormals share the exponent of the smallest normal value. Clamp the unbiased exponent to ±2^62 for wider fields.
	template <typename tf_CFloat>
	int64 fg_StrFloatUnbiasedExponent(typename tf_CFloat::CUnsignedInteger const &_Field)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		if constexpr (tf_CFloat::mc_ExponentBits <= gc_StrFloatMaxWorkingExponentBits)
		{
			constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;

			return fg_Max(int64(uint64(_Field)), int64(1)) - c_Bias;
		}
		else
		{
			constexpr uint64 c_Limit = uint64(1) << 62;

			CUnsignedInteger Bias = (CUnsignedInteger(1) << umint(tf_CFloat::mc_ExponentBits - 1)) - CUnsignedInteger(1);
			CUnsignedInteger Field = _Field == CUnsignedInteger(0) ? CUnsignedInteger(1) : _Field;
			if (Field >= Bias)
			{
				CUnsignedInteger Difference = Field - Bias;
				return Difference >= CUnsignedInteger(c_Limit) ? int64(c_Limit) : int64(uint64(Difference));
			}

			CUnsignedInteger Difference = Bias - Field;
			return Difference >= CUnsignedInteger(c_Limit) ? -int64(c_Limit) : -int64(uint64(Difference));
		}
	}

	// This computes floor(_Exponent2 * log10(2)) for |_Exponent2| <= 5000.
	constexpr int64 fg_StrFloorLog10Pow2(int64 _Exponent2)
	{
		return (_Exponent2 * 661971961083) >> 41;
	}

	// This computes floor(log10(3/4 * 2^_Exponent2)) for |_Exponent2| <= 5000.
	constexpr int64 fg_StrFloorLog10ThreeQuartersPow2(int64 _Exponent2)
	{
		return (_Exponent2 * 661971961083 - 274743187321) >> 41;
	}

	// This computes floor(_Exponent10 * log2(10)) for |_Exponent10| <= 5000.
	constexpr int64 fg_StrFloorLog2Pow10(int64 _Exponent10)
	{
		return (_Exponent10 * 913124641741) >> 38;
	}

	// The 64-bit path needs room for the implicit bit, two bits for the midpoints and up to four more bits to scale the interval.
	constexpr CStrFloatShortestTraits fg_StrFloatShortestTraits(int64 _MantissaBits, int64 _ExponentBits)
	{
		CStrFloatShortestTraits Traits;
		if (_MantissaBits + 7 > 64 || _ExponentBits > 11)
			return Traits;

		int64 Bias = (int64(1) << (_ExponentBits - 1)) - 1;
		int64 MaxExponent2 = (int64(1) << _ExponentBits) - 2 - Bias - _MantissaBits;
		Traits.m_MantissaBits = _MantissaBits;
		Traits.m_MinExponent2 = 1 - Bias - _MantissaBits;
		Traits.m_SmallestPowerOfTen = -fg_StrFloorLog10Pow2(MaxExponent2);
		Traits.m_LargestPowerOfTen = -fg_StrFloorLog10ThreeQuartersPow2(Traits.m_MinExponent2);

		// The scaled bounds are below 2^(_MantissaBits + 7). Allow for the relative error of the table (below 2^-126) and for
		// truncating the product to 64 fractional bits.
		Traits.m_Margin = (_MantissaBits > 51 ? uint64(1) << (_MantissaBits - 51) : uint64(1)) + 2;
		Traits.m_bApplies = Traits.m_SmallestPowerOfTen >= gc_StrSmallestPowerOfFive && Traits.m_LargestPowerOfTen <= gc_StrLargestPowerOfFive;

		return Traits;
	}

	template <typename t_CFloat>
	constexpr CStrFloatShortestTraits gc_StrFloatShortestTraits = fg_StrFloatShortestTraits(t_CFloat::mc_MantissaBits, t_CFloat::mc_ExponentBits);

	static_assert(fg_StrFloatShortestTraits(52, 11).m_SmallestPowerOfTen == -292 && fg_StrFloatShortestTraits(52, 11).m_LargestPowerOfTen == 324);
	static_assert(fg_StrFloatShortestTraits(23, 8).m_SmallestPowerOfTen == -31 && fg_StrFloatShortestTraits(23, 8).m_LargestPowerOfTen == 45);
	static_assert(fg_StrFloatShortestTraits(57, 11).m_bApplies);

	constexpr CStrPowersOfFiveInverse64::CStrPowersOfFiveInverse64()
		: m_Inverses{}
		, m_MaxQuotients{}
	{
		uint64 Inverse = 1;
		uint64 Power = 1;
		for (umint iPower = 0; iPower < mc_nPowers; ++iPower)
		{
			m_Inverses[iPower] = Inverse;
			m_MaxQuotients[iPower] = ~uint64(0) / Power;
			Inverse *= 0xcccccccccccccccd;
			Power *= 5;
		}
	}

	constexpr CStrPowersOfFiveInverse64 gc_StrPowersOfFiveInverse64{};

	constexpr CStrDecimalDigitPairs::CStrDecimalDigitPairs()
		: m_Digits{}
	{
		for (umint iPair = 0; iPair < 100; ++iPair)
		{
			m_Digits[iPair * 2] = ch8('0' + iPair / 10);
			m_Digits[iPair * 2 + 1] = ch8('0' + iPair % 10);
		}
	}

	constexpr CStrDecimalDigitPairs gc_StrDecimalDigitPairs{};

	// Zero has a count of zero here. Callers that print zero must allow one digit.
	inline_always aint fg_StrDecimalDigitCount(uint64 _Value)
	{
		aint nDigits = aint(((fg_GetHighestBitSet(_Value) + 1) * 1233) >> 12);
		return nDigits + (_Value >= gc_StrPowersOfTen64[nDigits] ? 1 : 0);
	}

	// o_pDigitsEnd points just past the last digit. Zero writes one digit.
	inline_always void fg_StrWriteDecimalDigits(uint64 _Value, ch8 *o_pDigitsEnd)
	{
		ch8 *pDigit = o_pDigitsEnd;
		while (_Value >= 100)
		{
			umint Pair = umint(_Value % 100) * 2;
			_Value /= 100;
			pDigit -= 2;
			pDigit[0] = gc_StrDecimalDigitPairs.m_Digits[Pair];
			pDigit[1] = gc_StrDecimalDigitPairs.m_Digits[Pair + 1];
		}

		if (_Value >= 10)
		{
			umint Pair = umint(_Value) * 2;
			pDigit[-2] = gc_StrDecimalDigitPairs.m_Digits[Pair];
			pDigit[-1] = gc_StrDecimalDigitPairs.m_Digits[Pair + 1];
		}
		else
			pDigit[-1] = ch8('0' + _Value);
	}

	// For a multiple of 10^n, multiplication by the inverse of 5^n modulo 2^64 leaves the quotient shifted left by n bits. Rotation
	// recovers the quotient. The operation is reversible, so only multiples can map into the range of valid quotients.
	template <umint tf_nZeros>
	inline_always void fg_StrRemoveTrailingZerosStep(uint64 &o_Digits, int64 &o_Exponent10)
	{
		uint64 Product = o_Digits * gc_StrPowersOfFiveInverse64.m_Inverses[tf_nZeros];
		uint64 Quotient = (Product >> tf_nZeros) | (Product << (64 - tf_nZeros));
		if (Quotient <= (gc_StrPowersOfFiveInverse64.m_MaxQuotients[tf_nZeros] >> tf_nZeros))
		{
			o_Digits = Quotient;
			o_Exponent10 += tf_nZeros;
		}
	}

	// _Digits must be nonzero. The descending powers of two cover every possible count of trailing zeros in a uint64.
	inline_always void fg_StrRemoveTrailingZeros(uint64 _Digits, int64 _Exponent10, CStrFloatShortestDecimal &o_Decimal)
	{
		fg_StrRemoveTrailingZerosStep<16>(_Digits, _Exponent10);
		fg_StrRemoveTrailingZerosStep<8>(_Digits, _Exponent10);
		fg_StrRemoveTrailingZerosStep<4>(_Digits, _Exponent10);
		fg_StrRemoveTrailingZerosStep<2>(_Digits, _Exponent10);
		fg_StrRemoveTrailingZerosStep<1>(_Digits, _Exponent10);

		o_Decimal.m_Digits = _Digits;
		o_Decimal.m_Exponent10 = _Exponent10;
	}

	// Use the Schubfach interval to find the shortest decimal that rounds back to the nonzero magnitude. Choose the closest such
	// decimal and break ties with an even last digit. If a table product is too close to an integer to decide, check whether the
	// scaled value or endpoint is exactly an integer. Return false if that check fails. The caller may defer removing trailing
	// zeros until it writes the digits.
	template <bool tf_bNativeProducts, bool tf_bRemoveTrailingZeros>
	inline_always bool fg_StrFloatShortestDecimal(CStrFloatShortestTraits const &_Traits, uint64 _Significand, int64 _Exponent2, bool _bLowerGapHalf, CStrFloatShortestDecimal &o_Decimal)
	{
		uint64 const Margin = _Traits.m_Margin;
		int64 const Exponent2 = _Exponent2;

		// With at most 30 mantissa bits, the shifted bound is below 2^37. Omitting the low word then costs less than 2^37 units of
		// 2^-64, so the high word alone can settle comparisons outside the larger margin.
		bool const bSmallSignificand = _Traits.m_MantissaBits <= 30;
		uint64 const SmallMargin = Margin + (uint64(1) << 38);

		// Choose the largest power of ten no greater than the width of the interval.
		int64 Exponent10 = _bLowerGapHalf ? fg_StrFloorLog10ThreeQuartersPow2(Exponent2) : fg_StrFloorLog10Pow2(Exponent2);

		// The table stores a normalized approximation of 10^-Exponent10. Shifting the bound restores the binary scale and leaves 128
		// fractional bits in the product.
		int Shift = int(Exponent2 + fg_StrFloorLog2Pow10(-Exponent10) + 1);
		uint64 const *pPower = gc_StrPowersOfFive.m_Values + (-Exponent10 - gc_StrSmallestPowerOfFive) * 2;
		uint64 PowerHigh = pPower[0];
		uint64 PowerLow = pPower[1];

		auto fIsInteger = [&](uint64 _Bound) inline_never -> bool
			{
				// Every factor of two and five in the denominator must cancel. No nonzero uint64 is divisible by 5^28.
				if (Exponent2 - Exponent10 + fg_GetLowestBitSet(_Bound) < 0)
					return false;

				if (Exponent10 <= 0)
					return true;

				if (Exponent10 >= int64(CStrPowersOfFiveInverse64::mc_nPowers))
					return false;

				return _Bound * gc_StrPowersOfFiveInverse64.m_Inverses[Exponent10] <= gc_StrPowersOfFiveInverse64.m_MaxQuotients[Exponent10];
			}
		;

		// Round the scaled bound down and set its low bit if any fraction remains. This preserves comparisons with even integers,
		// including equality at the endpoints.
		auto fScale = [&](uint64 _Bound, uint64 &o_Scaled) inline_always_lambda -> bool
			{
				uint64 Shifted = _Bound << Shift;
				CStrProduct128 Low;
				CStrProduct128 High;
				if (bSmallSignificand)
				{
					if constexpr (tf_bNativeProducts)
						High = fg_StrMultiply128(Shifted, PowerHigh);
					else
						High = fg_StrMultiply128Pieces(Shifted, PowerHigh);

					if (High.m_Low >= SmallMargin && High.m_Low <= ~SmallMargin)
					{
						o_Scaled = High.m_High | 1;
						return true;
					}
				}

				if constexpr (tf_bNativeProducts)
				{
					Low = fg_StrMultiply128(Shifted, PowerLow);
					High = fg_StrMultiply128(Shifted, PowerHigh);
				}
				else
				{
					Low = fg_StrMultiply128Pieces(Shifted, PowerLow);
					High = fg_StrMultiply128Pieces(Shifted, PowerHigh);
				}

				uint64 Fraction = High.m_Low + Low.m_High;
				uint64 Integer = High.m_High + (Fraction < Low.m_High ? 1 : 0);
				if (Fraction >= Margin && Fraction <= ~Margin)
				{
					o_Scaled = Integer | 1;
					return true;
				}

				if (!fIsInteger(_Bound))
					return false;

				o_Scaled = Integer + (Fraction >> 63);
				return true;
			}
		;

		// Small significands cannot produce a digit integer with 16 trailing zeros, so skip that check.
		auto fRemoveTrailingZeros = [&](uint64 _Digits, int64 _Exponent10) inline_always_lambda
			{
				if constexpr (!tf_bRemoveTrailingZeros)
				{
					o_Decimal.m_Digits = _Digits;
					o_Decimal.m_Exponent10 = _Exponent10;
				}
				else if (bSmallSignificand)
				{
					fg_StrRemoveTrailingZerosStep<8>(_Digits, _Exponent10);
					fg_StrRemoveTrailingZerosStep<4>(_Digits, _Exponent10);
					fg_StrRemoveTrailingZerosStep<2>(_Digits, _Exponent10);
					fg_StrRemoveTrailingZerosStep<1>(_Digits, _Exponent10);
					o_Decimal.m_Digits = _Digits;
					o_Decimal.m_Exponent10 = _Exponent10;
				}
				else
					fg_StrRemoveTrailingZeros(_Digits, _Exponent10, o_Decimal);
			}
		;

		uint64 Bound = _Significand << 2;
		uint64 ScaledLower = 0;
		uint64 Scaled = 0;
		uint64 ScaledUpper = 0;
		if (!fScale(Bound - (_bLowerGapHalf ? 1 : 2), ScaledLower) || !fScale(Bound, Scaled) || !fScale(Bound + 2, ScaledUpper))
			return false;

		// A midpoint rounds to the input only when the significand is even.
		uint64 Odd = _Significand & 1;
		uint64 Lower = ScaledLower + Odd;
		uint64 Upper = ScaledUpper - Odd;

		uint64 Digits = Scaled >> 2;
		if (Digits >= 10)
		{
			// The interval is narrower than ten units, so at most one multiple of ten fits. Below ten, rounding up to ten can tie a smaller
			// candidate in digit count. Compare distances in that case.
			uint64 Shorter = Digits / 10;
			bool bShorterWithin = Lower <= Shorter * 40;
			bool bShorterAboveWithin = Shorter * 40 + 40 <= Upper;
			if (bShorterWithin != bShorterAboveWithin)
			{
				fRemoveTrailingZeros(Shorter + (bShorterAboveWithin ? 1 : 0), Exponent10 + 1);
				return true;
			}
		}

		bool bWithin = Lower <= Digits * 4;
		bool bAboveWithin = Digits * 4 + 4 <= Upper;
		if (bWithin == bAboveWithin)
		{
			int64 CompareMidpoint = int64(Scaled - (Digits * 4 + 2));
			bAboveWithin = CompareMidpoint > 0 || (CompareMidpoint == 0 && (Digits & 1) != 0);
		}

		fRemoveTrailingZeros(Digits + (bAboveWithin ? 1 : 0), Exponent10);
		return true;
	}

	// Adjust the binary exponent to compensate for discarded bits. Keep o_bInexact set once any discarded bit is nonzero.
	template <typename tf_CBig>
	void fg_StrBigTruncateBits(tf_CBig &o_Value, umint _nBits, int64 &o_Exponent2, bool &o_bInexact)
	{
		umint nValueBits = o_Value.f_GetBitLength();
		if (nValueBits <= _nBits)
			return;

		umint nDropBits = nValueBits - _nBits;
		o_bInexact = o_bInexact || o_Value.f_HasBitsBelow(nDropBits);
		o_Value.f_ShiftRight(nDropBits);
		o_Exponent2 += int64(nDropBits);
	}

	// For a type with more than 64 significand bits, o_Value borrows the storage at o_pSignificand. Keep that storage alive while
	// using o_Value.
	template <typename tf_CFloat>
	void fg_StrFloatValue(tf_CFloat const &_Value, CStrBigUnsigned *o_pSignificand, CStrFloatValue &o_Value)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;

		o_Value.m_bNegative = _Value.f_GetSignBits() != 0;
		if (_Value.f_IsNan())
		{
			o_Value.m_Class = _Value.f_IsQNan() ? EStrFloatClass_QuietNaN : EStrFloatClass_SignalingNaN;
			return;
		}

		if (_Value.f_IsInfinity())
		{
			o_Value.m_Class = EStrFloatClass_Infinity;
			return;
		}

		CUnsignedInteger Mantissa = CUnsignedInteger(_Value.f_GetMantissaBits());
		CUnsignedInteger Exponent = CUnsignedInteger(_Value.f_GetExponentBits());
		bool bSubnormal = Exponent == CUnsignedInteger(0);
		if (bSubnormal && Mantissa == CUnsignedInteger(0))
		{
			o_Value.m_Class = EStrFloatClass_Zero;
			return;
		}

		o_Value.m_Class = EStrFloatClass_Finite;
		o_Value.m_bSubnormal = bSubnormal;
		o_Value.m_bLowerGapHalf = Mantissa == CUnsignedInteger(0) && Exponent > CUnsignedInteger(1);
		o_Value.m_Exponent2 = fg_StrFloatUnbiasedExponent<tf_CFloat>(Exponent) - c_MantissaBits;

		if constexpr (!gc_bStrFloatBigSignificand<tf_CFloat>)
		{
			o_Value.m_Significand = uint64(Mantissa);
			if (!bSubnormal)
				o_Value.m_Significand |= uint64(1) << c_MantissaBits;
		}
		else
		{
			fg_StrBigFromInteger(Mantissa, *o_pSignificand);
			if (!bSubnormal)
				o_pSignificand->f_SetBit(umint(c_MantissaBits));
			o_Value.m_pSignificand = o_pSignificand;
		}
	}

	// _Value must be positive and finite. Reserve gc_StrFloatMaxShortestDigits<tf_CFloat> characters for the result.
	template <typename tf_CFloat>
	bool fg_StrFloatShortestDigits(tf_CFloat const &_Value, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
	{
		CStrBigUnsigned Significand;
		CStrFloatValue Value;
		fg_StrFloatValue(_Value, &Significand, Value);
		return fg_StrFloatShortestDigits(Value, gc_StrFloatShortestTraits<tf_CFloat>, gc_StrFloatMaxShortestDigits<tf_CFloat>, o_pDigits, o_Digits);
	}

	// Skip leading zeros before taking the first 19 significant digits. Leading zeros after the point still affect the exponent.
	template <typename tf_CChar>
	inline_never CStrDecimalMantissa fg_StrDecimalMantissa(tf_CChar const *_pInteger, tf_CChar const *_pIntegerEnd, tf_CChar const *_pFraction, tf_CChar const *_pFractionEnd)
	{
		CStrDecimalMantissa Mantissa;

		auto fTakeDigits = [&](tf_CChar const *_pStart, tf_CChar const *_pEnd, bool _bFraction)
			{
				int64 nAvailable = _pEnd - _pStart;
				int64 nTaken = fg_Min(nAvailable, fg_Max(CStrDecimalMantissa::mc_nMaxDigits - Mantissa.m_nSignificant, int64(0)));
				for (int64 iDigit = 0; iDigit < nTaken; ++iDigit)
					Mantissa.m_Mantissa = Mantissa.m_Mantissa * 10 + uint64(_pStart[iDigit] - '0');

				if (_bFraction)
					Mantissa.m_Exponent10 -= nTaken;
				else
					Mantissa.m_Exponent10 += nAvailable - nTaken;

				Mantissa.m_nSignificant += nAvailable;
			}
		;

		tf_CChar const *pInteger = _pInteger;
		while (pInteger != _pIntegerEnd && *pInteger == '0')
			++pInteger;

		if (pInteger != _pIntegerEnd)
		{
			fTakeDigits(pInteger, _pIntegerEnd, false);
			fTakeDigits(_pFraction, _pFractionEnd, true);
		}
		else
		{
			tf_CChar const *pFraction = _pFraction;
			while (pFraction != _pFractionEnd && *pFraction == '0')
				++pFraction;

			Mantissa.m_Exponent10 = -(pFraction - _pFraction);
			fTakeDigits(pFraction, _pFractionEnd, true);
		}

		return Mantissa;
	}

	// Revisit the original digits when the compact mantissa cannot settle rounding. Beyond the precision limit, only the presence
	// of a nonzero digit matters.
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
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		constexpr CStrFloatFormatTraits c_Format = gc_StrFloatFormatTraits<tf_CFloat>;
		constexpr int64 c_InfiniteExponent = ((int64(1) << (c_Format.m_ExponentBits - 1)) - 1) * 2 + 1;

		tf_CChar const *pFirst = _pInteger;
		while (pFirst != _pIntegerEnd && *pFirst == '0')
			++pFirst;

		// For a nonzero input, the magnitude lies in [10^(Magnitude10 - 1), 10^Magnitude10).
		int64 Magnitude10 = _Exponent10 + (_pIntegerEnd - pFirst);
		bool bFirstInInteger = pFirst != _pIntegerEnd;
		if (!bFirstInInteger)
		{
			pFirst = _pFraction;
			while (pFirst != _pFractionEnd && *pFirst == '0')
				++pFirst;

			Magnitude10 = _Exponent10 - (pFirst - _pFraction);
			if (pFirst == _pFractionEnd)
				return fg_StrFloatFromBits<tf_CFloat>(_bNegative, 0, CUnsignedInteger(0));
		}

		switch (fg_StrDecimalConversion(c_Format, Magnitude10))
		{
		case EStrDecimalConversion_Zero: return fg_StrFloatFromBits<tf_CFloat>(_bNegative, 0, CUnsignedInteger(0));
		case EStrDecimalConversion_Infinite: return fg_StrFloatFromBits<tf_CFloat>(_bNegative, c_InfiniteExponent, CUnsignedInteger(0));
		case EStrDecimalConversion_Exact: break;
		case EStrDecimalConversion_Approximate: break;
		}

		int64 MaxDigits = fg_StrDecimalSignificantDigits(c_Format, Magnitude10);

		CStrBigUnsigned Digits;
		int64 nDigits = 0;
		int64 nPendingZeros = 0; // Trailing zeros contribute to the exponent without growing the integer.
		bool bInexactDigits = false;
		uint32 Chunk = 0;
		uint32 ChunkFactor = 1;

		auto fAppendDigit = [&](uint32 _Digit)
			{
				Chunk = Chunk * 10 + _Digit;
				ChunkFactor *= 10;
				++nDigits;
				if (ChunkFactor == 1000000000)
				{
					Digits.f_Multiply(ChunkFactor);
					Digits.f_Add(Chunk);
					Chunk = 0;
					ChunkFactor = 1;
				}
			}
		;

		auto fAddDigits = [&](tf_CChar const *_pStart, tf_CChar const *_pEnd) -> bool
			{
				for (tf_CChar const *pDigit = _pStart; pDigit != _pEnd; ++pDigit)
				{
					uint32 Digit = uint32(*pDigit - '0');
					if (Digit == 0)
					{
						++nPendingZeros;
						continue;
					}

					if (nDigits + nPendingZeros >= MaxDigits)
					{
						bInexactDigits = true;
						return false;
					}

					for (; nPendingZeros > 0; --nPendingZeros)
						fAppendDigit(0);

					fAppendDigit(Digit);
				}

				return true;
			}
		;

		if (bFirstInInteger)
		{
			if (fAddDigits(pFirst, _pIntegerEnd))
				fAddDigits(_pFraction, _pFractionEnd);
		}
		else
			fAddDigits(pFirst, _pFractionEnd);

		if (ChunkFactor != 1)
		{
			Digits.f_Multiply(ChunkFactor);
			Digits.f_Add(Chunk);
		}

		TCStrFloatBits<CStrBigUnsigned> Bits;
		fg_StrBigDecimalToFloat(c_Format, fg_Move(Digits), bInexactDigits, nDigits, Magnitude10 - nDigits, Bits);
		return fg_StrFloatFromBits<tf_CFloat>(_bNegative, Bits.m_Exponent, fg_StrBigToInteger<CUnsignedInteger>(Bits.m_Mantissa));
	}

	// Both ranges must contain only decimal digits. _Mantissa summarizes the same digits, including any leading zeros retained by
	// fg_StrDecimalValueToFloat. Keep the ranges available in case rounding requires more than the stored prefix.
	template <typename tf_CFloat, typename tf_CChar>
	inline_always auto fg_StrDecimalMantissaToFloat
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
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		if (_Mantissa.m_Mantissa == 0)
			return fg_StrFloatFromBits<tf_CFloat>(_bNegative, 0, CUnsignedInteger(0));

		uint64 Mantissa = _Mantissa.m_Mantissa;
		int64 Exponent10 = _Exponent10 + _Mantissa.m_Exponent10;
		bool bTruncated = _Mantissa.m_nSignificant > CStrDecimalMantissa::mc_nMaxDigits;

		if constexpr (gc_bStrFloatHasNativeLayout<tf_CFloat>)
		{
			using CNative = typename tf_CFloat::CImplicitFloat;
			using CPowers = TCStrFloatNativePowersOfTen<tf_CFloat>;

			// Clinger's fast path uses exact operands and one native operation, which must round to nearest with ties to even.
			if (!bTruncated && Exponent10 >= -CPowers::mc_MaxPower && Exponent10 <= CPowers::mc_MaxPower + 19 && Mantissa <= CPowers::mc_MaxSignificand)
			{
				auto const &Powers = gc_StrFloatNativePowersOfTen<tf_CFloat>.m_Powers;
				if (Exponent10 < 0)
				{
					CNative Value = CNative(Mantissa) / Powers[-Exponent10];
					return tf_CFloat(_bNegative ? -Value : Value);
				}
				else if (Exponent10 <= CPowers::mc_MaxPower)
				{
					CNative Value = CNative(Mantissa) * Powers[Exponent10];
					return tf_CFloat(_bNegative ? -Value : Value);
				}
				else if (Mantissa <= CPowers::mc_MaxSignificand / gc_StrPowersOfTen64[Exponent10 - CPowers::mc_MaxPower])
				{
					CNative Value = CNative(Mantissa * gc_StrPowersOfTen64[Exponent10 - CPowers::mc_MaxPower]) * Powers[CPowers::mc_MaxPower];
					return tf_CFloat(_bNegative ? -Value : Value);
				}
			}
		}

		if constexpr (gc_StrFloatFastTraits<tf_CFloat>.m_bApplies)
		{
			CStrFloatFastBits Bits = fg_StrDecimalToFloatFast<tf_CFloat>(Mantissa, Exponent10);

			bool bDecided = true;
			if (bTruncated)
			{
				// The omitted digits cannot change the result if both ends of the interval round to the same value.
				CStrFloatFastBits BitsAbove = fg_StrDecimalToFloatFast<tf_CFloat>(Mantissa + 1, Exponent10);
				bDecided = Bits.m_Mantissa == BitsAbove.m_Mantissa && Bits.m_Exponent == BitsAbove.m_Exponent;
			}

			if (bDecided)
				return fg_StrFloatFromBits<tf_CFloat>(_bNegative, Bits.m_Exponent, CUnsignedInteger(Bits.m_Mantissa));
		}

		return fg_StrDecimalDigitsToFloat<tf_CFloat>(_pInteger, _pIntegerEnd, _pFraction, _pFractionEnd, _Exponent10, _bNegative);
	}

	inline_always bool fg_StrIsEightDecimalDigits(uint64 _Chunk)
	{
		return ((_Chunk & 0xF0F0F0F0F0F0F0F0) | (((_Chunk + 0x0606060606060606) & 0xF0F0F0F0F0F0F0F0) >> 4)) == 0x3333333333333333;
	}

	// The first decimal digit must occupy the least significant byte.
	inline_always uint64 fg_StrEightDecimalDigitsValue(uint64 _Chunk)
	{
		constexpr uint64 c_Mask = 0x000000FF000000FF;
		constexpr uint64 c_Multiplier1 = 100 + (uint64(1000000) << 32);
		constexpr uint64 c_Multiplier2 = 1 + (uint64(10000) << 32);

		_Chunk -= 0x3030303030303030;
		_Chunk = (_Chunk * 10) + (_Chunk >> 8);
		return uint32((((_Chunk & c_Mask) * c_Multiplier1) + (((_Chunk >> 16) & c_Mask) * c_Multiplier2)) >> 32);
	}

	// Advance o_pDigit past the entire run, even after o_Value holds mc_nMaxDigits digits. The caller needs the full length to
	// place the decimal point.
	template <bool tf_bBounded, typename tf_CChar>
	inline_always void fg_StrReadDecimalDigits(tf_CChar const * &o_pDigit, tf_CChar const *_pEnd, uint64 &o_Value, int64 &o_nTaken)
	{
		using CUnsigned = NTraits::TCUnsigned<tf_CChar>;

		constexpr int64 c_nMaxDigits = CStrDecimalMantissa::mc_nMaxDigits;

		tf_CChar const *pDigit = o_pDigit;
		uint64 Value = o_Value;
		int64 nTaken = o_nTaken;

		if constexpr (sizeof(tf_CChar) == 1 && tf_bBounded)
		{
			while (nTaken <= c_nMaxDigits - 8 && _pEnd - pDigit >= 8)
			{
				uint64 Chunk = 0;
				NMemory::fg_MemCopy(&Chunk, pDigit, 8);
				Chunk = fg_ByteSwapLE(Chunk);
				if (!fg_StrIsEightDecimalDigits(Chunk))
					break;

				Value = Value * 100000000 + fg_StrEightDecimalDigitsValue(Chunk);
				nTaken += 8;
				pDigit += 8;
			}
		}

		auto fDigit = [&](tf_CChar const *_pCharacter) inline_always_lambda -> uint64
			{
				if (tf_bBounded && _pCharacter == _pEnd)
					return 10;

				return uint64(CUnsigned(*_pCharacter)) - '0';
			}
		;

		// Grouping four digits shortens the chain of dependent multiplications. Check each character before reading the next so even an
		// unbounded scan stops at the terminator.
		bool bFull = false;
		auto fReadGroup = [&]() inline_always_lambda -> bool
			{
				uint64 Digit0 = fDigit(pDigit);
				if (Digit0 > 9)
					return false;

				if (nTaken > c_nMaxDigits - 4)
				{
					bFull = true;
					return false;
				}

				uint64 Digit1 = fDigit(pDigit + 1);
				if (Digit1 > 9)
				{
					Value = Value * 10 + Digit0;
					nTaken += 1;
					pDigit += 1;
					return false;
				}

				uint64 Digit2 = fDigit(pDigit + 2);
				if (Digit2 > 9)
				{
					Value = Value * 100 + (Digit0 * 10 + Digit1);
					nTaken += 2;
					pDigit += 2;
					return false;
				}

				uint64 Digit3 = fDigit(pDigit + 3);
				if (Digit3 > 9)
				{
					Value = Value * 1000 + ((Digit0 * 10 + Digit1) * 10 + Digit2);
					nTaken += 3;
					pDigit += 3;
					return false;
				}

				Value = Value * 10000 + ((Digit0 * 10 + Digit1) * 100 + (Digit2 * 10 + Digit3));
				nTaken += 4;
				pDigit += 4;
				return true;
			}
		;

		// Keep the first group outside the loop so the compiler can fold a known initial value.
		if (fReadGroup())
		{
			while (fReadGroup())
			{
			}
		}

		if (bFull)
		{
			for (; nTaken < c_nMaxDigits; ++nTaken, ++pDigit)
			{
				uint64 Digit = fDigit(pDigit);
				if (Digit > 9)
					break;

				Value = Value * 10 + Digit;
			}

			while (fDigit(pDigit) <= 9)
				++pDigit;
		}

		o_pDigit = pDigit;
		o_Value = Value;
		o_nTaken = nTaken;
	}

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
	{
		constexpr int64 c_nMaxDigits = CStrDecimalMantissa::mc_nMaxDigits;

		int64 nInteger = _pIntegerEnd - _pInteger;
		int64 nDigits = nInteger + (_pFractionEnd - _pFraction);

		// A leading zero in a truncated prefix takes the place of a significant digit. Rescan in that case to recover the full
		// precision of the prefix.
		CStrDecimalMantissa Mantissa;
		if (nDigits <= c_nMaxDigits || _Value >= gc_StrPowersOfTen64[c_nMaxDigits - 1])
		{
			Mantissa.m_Mantissa = _Value;
			Mantissa.m_nSignificant = nDigits;
			Mantissa.m_Exponent10 = nInteger - fg_Min(nDigits, c_nMaxDigits);
		}
		else
			Mantissa = fg_StrDecimalMantissa(_pInteger, _pIntegerEnd, _pFraction, _pFractionEnd);

		return fg_StrDecimalMantissaToFloat<tf_CFloat>(Mantissa, _pInteger, _pIntegerEnd, _pFraction, _pFractionEnd, _Exponent10, _bNegative);
	}
}

namespace NMib::NStr
{
	// Parse all of [_pStart, _pEnd) or return false without changing o_Value. The significand allows one leading sign and one
	// decimal point and requires at least one digit. An optional 'e' or 'E' introduces an exponent with an optional sign and at
	// least one digit. Whitespace is invalid. Overflow and underflow are successful conversions. The parser rounds the magnitude
	// to nearest with ties to even in its working range. Unsigned destinations discard the sign. Native arithmetic requires
	// the default rounding mode. The approximate path can round differently near a midpoint. The parser selects that path by
	// the magnitude of the full decimal after checking for early overflow and underflow. Exponent fields wider than 63 bits
	// use the normal range of the 63-bit working format.
	template <typename tf_CFloat, typename tf_CChar>
	bool fg_StrDecimalToFloat(tf_CChar const *_pStart, tf_CChar const *_pEnd, tf_CFloat &o_Value)
	{
		tf_CChar const *pParse = _pStart;
		bool bNegative = false;
		if (pParse != _pEnd && (*pParse == '+' || *pParse == '-'))
		{
			bNegative = *pParse == '-';
			++pParse;
		}

		uint64 Digits = 0;
		int64 nTaken = 0;
		tf_CChar const *pInteger = pParse;
		NPrivate::fg_StrReadDecimalDigits<true>(pParse, _pEnd, Digits, nTaken);
		tf_CChar const *pIntegerEnd = pParse;

		tf_CChar const *pFraction = pParse;
		tf_CChar const *pFractionEnd = pParse;
		if (pParse != _pEnd && *pParse == '.')
		{
			++pParse;
			pFraction = pParse;
			NPrivate::fg_StrReadDecimalDigits<true>(pParse, _pEnd, Digits, nTaken);
			pFractionEnd = pParse;
		}

		if (pInteger == pIntegerEnd && pFraction == pFractionEnd)
			return false;

		int64 Exponent10 = 0;
		if (pParse != _pEnd && (*pParse == 'e' || *pParse == 'E'))
		{
			++pParse;
			bool bNegativeExponent = false;
			if (pParse != _pEnd && (*pParse == '+' || *pParse == '-'))
			{
				bNegativeExponent = *pParse == '-';
				++pParse;
			}

			if (pParse == _pEnd || *pParse < '0' || *pParse > '9')
				return false;

			for (; pParse != _pEnd && *pParse >= '0' && *pParse <= '9'; ++pParse)
			{
				if (Exponent10 <= NPrivate::gc_StrFloatMaxExponent10 / 10)
					Exponent10 = Exponent10 * 10 + (*pParse - '0');
				else
					Exponent10 = NPrivate::gc_StrFloatMaxExponent10;
			}

			if (bNegativeExponent)
				Exponent10 = -Exponent10;
		}

		if (pParse != _pEnd)
			return false;

		o_Value = NPrivate::fg_StrDecimalValueToFloat<tf_CFloat>(Digits, pInteger, pIntegerEnd, pFraction, pFractionEnd, Exponent10, bNegative);
		return true;
	}
}
