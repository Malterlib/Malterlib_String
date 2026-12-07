// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Numeric/fp8>
#include <Mib/Numeric/fp16>
#include <Mib/Numeric/fp80>
#include <Mib/Numeric/fp128>
#include <Mib/Numeric/fp256>
#include <Mib/Numeric/fp512>
#include <Mib/Numeric/fp1024>
#include <Mib/Numeric/fp2048>
#include <Mib/Numeric/fp4096>
#include <Mib/Numeric/ufp8>
#include <Mib/Numeric/ufp16>
#include <Mib/Numeric/ufp32>
#include <Mib/Numeric/ufp64>
#include <Mib/Numeric/ufp512>
#include <Mib/Numeric/CustomFloat> // The tests need the template definitions for ufp512 and the custom layouts below.
#include <Mib/Time/Stopwatch>

namespace
{
	using namespace NMib;
	using namespace NMib::NStr;
	using namespace NMib::NStr::NPrivate;

	struct CRandom
	{
		uint64 f_Next();
		uint64 f_Range(uint64 _nValues);

		uint64 m_State = 0x9E3779B97F4A7C15;
	};

	uint64 CRandom::f_Next()
	{
		m_State ^= m_State << 13;
		m_State ^= m_State >> 7;
		m_State ^= m_State << 17;
		return m_State;
	}

	uint64 CRandom::f_Range(uint64 _nValues)
	{
		return f_Next() % _nValues;
	}

	NTest::CTestCategory fg_SweepSuite(ch8 const *_pName)
	{
		NTest::CTestCategory Category(_pName);
#if defined(DMibDebug) || defined(DMibSanitizerEnabled)
		Category << NTest::CTestGroup("Expensive");
#endif
		return Category;
	}

	template <typename tf_CBig>
	CStr fg_BigToDecimal(tf_CBig const &_Value)
	{
		NContainer::TCVector<uint32> Limbs;
		for (umint iLimb = 0; iLimb < _Value.f_GetLimbCount(); ++iLimb)
		{
			uint64 Limb = uint64(_Value.f_GetLimb(iLimb));
			Limbs.f_Insert(uint32(Limb));
			if constexpr (tf_CBig::mc_LimbBits == 64)
				Limbs.f_Insert(uint32(Limb >> 32));
		}

		while (!Limbs.f_IsEmpty() && Limbs.f_GetLast() == 0)
			Limbs.f_Remove(Limbs.f_GetLen() - 1);

		NContainer::TCVector<uint32> Chunks;
		while (!Limbs.f_IsEmpty())
		{
			uint64 Remainder = 0;
			for (umint iLimb = Limbs.f_GetLen(); iLimb-- > 0;)
			{
				uint64 Current = (Remainder << 32) | Limbs[iLimb];
				Limbs[iLimb] = uint32(Current / 1000000000);
				Remainder = Current % 1000000000;
			}
			while (!Limbs.f_IsEmpty() && Limbs.f_GetLast() == 0)
				Limbs.f_Remove(Limbs.f_GetLen() - 1);
			Chunks.f_Insert(uint32(Remainder));
		}

		if (Chunks.f_IsEmpty())
			return "0";

		CStr Result = "{}"_f << Chunks.f_GetLast();
		for (umint iChunk = Chunks.f_GetLen() - 1; iChunk-- > 0;)
			Result += "{sj9,sf0}"_f << Chunks[iChunk];

		return Result;
	}

	template <typename tf_CBig>
	tf_CBig fg_BigFromDecimal(CStr const &_Digits)
	{
		constexpr umint c_ChunkDigits = tf_CBig::mc_LimbBits == 64 ? 19 : 9;

		tf_CBig Value;
		ch8 const *pDigits = _Digits.f_GetStr();
		umint nDigits = _Digits.f_GetLen();
		for (umint iDigit = 0; iDigit < nDigits;)
		{
			umint nChunk = fg_Min(c_ChunkDigits, nDigits - iDigit);
			uint64 Chunk = 0;
			uint64 Factor = 1;
			for (umint iChunk = 0; iChunk < nChunk; ++iChunk, ++iDigit)
			{
				Chunk = Chunk * 10 + uint64(pDigits[iDigit] - '0');
				Factor *= 10;
			}
			Value.f_Multiply(typename tf_CBig::CLimb(Factor));
			Value.f_Add(typename tf_CBig::CLimb(Chunk));
		}
		return Value;
	}

	// The decimal represents m_Value * 10^m_Exponent. Keep the original digits so the parser also sees any leading zeros.
	struct CDecimal
	{
		CStr m_Digits;
		int64 m_Exponent = 0;
		CStrBigUnsigned m_Value;
	};

	CDecimal fg_MakeDecimal(CStr const &_Digits, int64 _Exponent)
	{
		return {_Digits, _Exponent, fg_BigFromDecimal<CStrBigUnsigned>(_Digits)};
	}

	CStr fg_DecimalText(CDecimal const &_Decimal)
	{
		return "{}e{}"_f << _Decimal.m_Digits << _Decimal.m_Exponent;
	}

	// Cross-multiply to compare the decimal and binary values without rounding either one.
	aint fg_CompareDecimalBinary(CDecimal const &_Decimal, CStrBigUnsigned const &_Significand, int64 _Exponent2)
	{
		CStrBigUnsigned Left = _Decimal.m_Value;
		CStrBigUnsigned Right = _Significand;

		if (_Decimal.m_Exponent >= 0)
			Left.f_MultiplyPow10(uint64(_Decimal.m_Exponent));
		else
			Right.f_MultiplyPow10(uint64(-_Decimal.m_Exponent));

		if (_Exponent2 >= 0)
			Right.f_ShiftLeft(umint(_Exponent2));
		else
			Left.f_ShiftLeft(umint(-_Exponent2));

		return CStrBigUnsigned::fs_Compare(Left, Right);
	}

	template <typename t_CFloat>
	struct TCBinaryValue
	{
		TCBinaryValue(t_CFloat const &_Value);

		CStrBigUnsigned m_Significand;
		int64 m_Exponent2 = 0;
		CStrBigUnsigned m_Lower; // Multiply each midpoint coefficient by 2^m_MidpointExponent2 to get the midpoint.
		CStrBigUnsigned m_Upper;
		int64 m_MidpointExponent2 = 0;
		bool m_bEven = true;
	};

	template <typename t_CFloat>
	TCBinaryValue<t_CFloat>::TCBinaryValue(t_CFloat const &_Value)
	{
		using CUnsignedInteger = typename t_CFloat::CUnsignedInteger;
		constexpr int64 c_Bias = (int64(1) << (t_CFloat::mc_ExponentBits - 1)) - 1;
		constexpr int64 c_MantissaBits = t_CFloat::mc_MantissaBits;

		fg_StrBigFromInteger(CUnsignedInteger(_Value.f_GetMantissaBits()), m_Significand);
		int64 Exponent = int64(uint64(CUnsignedInteger(_Value.f_GetExponentBits())));
		bool bLowerGapHalf = m_Significand.f_IsZero() && Exponent > 1;
		if (Exponent == 0)
			m_Exponent2 = 1 - c_Bias - c_MantissaBits;
		else
		{
			m_Significand.f_SetBit(umint(c_MantissaBits));
			m_Exponent2 = Exponent - c_Bias - c_MantissaBits;
		}

		m_bEven = !m_Significand.f_GetBit(0);

		// At a power of two above the smallest normal, the lower midpoint is a quarter of a unit in the last place away.
		m_MidpointExponent2 = m_Exponent2 - 2;
		m_Upper = m_Significand;
		m_Upper.f_ShiftLeft(2);
		m_Upper.f_Add(typename CStrBigUnsigned::CLimb(2));

		m_Lower = m_Significand;
		m_Lower.f_ShiftLeft(2);
		CStrBigUnsigned Gap;
		Gap.f_Set(bLowerGapHalf ? 1 : 2);
		if (!m_Lower.f_IsZero())
			m_Lower.f_SubtractShifted(Gap, 0);
	}

	template <typename tf_CFloat>
	bool fg_RoundsTo(CDecimal const &_Decimal, TCBinaryValue<tf_CFloat> const &_Binary)
	{
		aint CompareLower = fg_CompareDecimalBinary(_Decimal, _Binary.m_Lower, _Binary.m_MidpointExponent2);
		aint CompareUpper = fg_CompareDecimalBinary(_Decimal, _Binary.m_Upper, _Binary.m_MidpointExponent2);
		if (_Binary.m_bEven)
			return CompareLower >= 0 && CompareUpper <= 0;
		return CompareLower > 0 && CompareUpper < 0;
	}

	CStr fg_AddUnit(CStr const &_Digits, aint _Offset)
	{
		CStrBigUnsigned Value = fg_BigFromDecimal<CStrBigUnsigned>(_Digits);
		if (_Offset > 0)
			Value.f_Add(typename CStrBigUnsigned::CLimb(_Offset));
		else
		{
			CStrBigUnsigned Subtrahend;
			Subtrahend.f_Set(uint64(-_Offset));
			Value.f_SubtractShifted(Subtrahend, 0);
		}
		return fg_BigToDecimal(Value);
	}

	template <typename tf_CFloat>
	bool fg_SameBits(tf_CFloat const &_Left, tf_CFloat const &_Right)
	{
		return _Left.f_GetAsInteger() == _Right.f_GetAsInteger();
	}

	template <typename tf_CFloat>
	tf_CFloat fg_OurParse(CStr const &_Text)
	{
		tf_CFloat Value = tf_CFloat::fs_QNan();
		if (!fg_StrDecimalToFloat(_Text.f_GetStr(), _Text.f_GetStr() + _Text.f_GetLen(), Value))
			return tf_CFloat::fs_SNan();

		return Value;
	}

	template <typename tf_CFloat>
	CDecimal fg_OurShortest(tf_CFloat const &_Value)
	{
		ch8 Digits[gc_StrFloatMaxShortestDigits<tf_CFloat>];
		CStrFloatDecimalDigits Info;
		if (!fg_StrFloatShortestDigits(_Value, Digits, Info))
			return {};

		return fg_MakeDecimal(CStr(Digits, Info.m_nDigits), Info.m_Exponent10 - Info.m_nDigits + 1);
	}

	template <typename tf_CFloat>
	CStr fg_CheckShortest(tf_CFloat const &_Value)
	{
		CDecimal Decimal = fg_OurShortest(_Value);
		if (Decimal.m_Digits.f_IsEmpty())
			return "The conversion produced no digits.";

		TCBinaryValue<tf_CFloat> Binary(_Value);
		if (!fg_RoundsTo(Decimal, Binary))
			return "{} lies outside the interval that rounds to the input."_f << fg_DecimalText(Decimal);

		if (!fg_SameBits(fg_OurParse<tf_CFloat>(fg_DecimalText(Decimal)), _Value))
			return "Parsing {} failed to reproduce the original bits."_f << fg_DecimalText(Decimal);

		umint nDigits = Decimal.m_Digits.f_GetLen();
		if (nDigits > 1)
		{
			CStr Shorter = Decimal.m_Digits.f_Left(nDigits - 1);
			for (CStr const &Candidate : {Shorter, fg_AddUnit(Shorter, 1)})
			{
				CDecimal ShorterDecimal = fg_MakeDecimal(Candidate, Decimal.m_Exponent + 1);
				if (fg_RoundsTo(ShorterDecimal, Binary))
					return "{} also rounds to the input and uses fewer digits than {}."_f << fg_DecimalText(ShorterDecimal) << fg_DecimalText(Decimal);
			}
		}

		// Compare twice the binary value with the sum of two candidates to check distance without rounding a midpoint.
		CStrBigUnsigned TwiceValue = Binary.m_Significand;
		bool bEvenDigit = ((Decimal.m_Digits.f_GetStr()[nDigits - 1] - '0') & 1) == 0;
		for (aint Offset : {aint(-1), aint(1)})
		{
			CStr Other = fg_AddUnit(Decimal.m_Digits, Offset);
			if (Other == "0")
				continue;

			CDecimal OtherDecimal = fg_MakeDecimal(Other, Decimal.m_Exponent);
			if (!fg_RoundsTo(OtherDecimal, Binary))
				continue;

			CDecimal Sum{{}, Decimal.m_Exponent, Decimal.m_Value};
			Sum.m_Value.f_Add(OtherDecimal.m_Value);

			aint Compare = fg_CompareDecimalBinary(Sum, TwiceValue, Binary.m_Exponent2 + 1);
			bool bOtherCloser = Offset > 0 ? Compare < 0 : Compare > 0;
			if (bOtherCloser || (Compare == 0 && !bEvenDigit))
				return "{} wins over {} by distance or the even-digit tie rule."_f << fg_DecimalText(OtherDecimal) << fg_DecimalText(Decimal);
		}

		return {};
	}

	// At extreme exponents, parse the two shorter candidates to avoid building impractically large integers.
	template <typename tf_CFloat>
	CStr fg_CheckShortestByParsing(tf_CFloat const &_Value)
	{
		CDecimal Decimal = fg_OurShortest(_Value);
		if (Decimal.m_Digits.f_IsEmpty())
			return "The conversion produced no digits.";

		if (!fg_SameBits(fg_OurParse<tf_CFloat>(fg_DecimalText(Decimal)), _Value))
			return "Parsing {} failed to reproduce the original bits."_f << fg_DecimalText(Decimal);

		CStr Formatted = CStr::CFormat("{ffe,fdr}") << _Value;
		if (!fg_SameBits(Formatted.f_ToFloatExact(tf_CFloat::fs_SNan()), _Value))
			return "Parsing {} failed to reproduce the original bits."_f << Formatted;

		umint nDigits = Decimal.m_Digits.f_GetLen();
		if (nDigits > 1)
		{
			CStr Shorter = Decimal.m_Digits.f_Left(nDigits - 1);
			for (CStr const &Candidate : {Shorter, fg_AddUnit(Shorter, 1)})
			{
				CDecimal ShorterDecimal = fg_MakeDecimal(Candidate, Decimal.m_Exponent + 1);
				if (fg_SameBits(fg_OurParse<tf_CFloat>(fg_DecimalText(ShorterDecimal)), _Value))
					return "{} also rounds to the input and uses fewer digits than {}."_f << fg_DecimalText(ShorterDecimal) << fg_DecimalText(Decimal);
			}
		}

		return {};
	}

	template <typename tf_CBig>
	CStr fg_ApproximateShortest(tf_CBig const &_Significand, int64 _Exponent2, bool _bLowerGapHalf, int64 _nGuardBits, bool &o_bDecided)
	{
		ch8 Digits[2000];
		CStrFloatDecimalDigits Info;
		if (!fg_StrBigShortestDigitsApproximate(_Significand, _Exponent2, _bLowerGapHalf, Digits, 2000, Info, _nGuardBits, &o_bDecided))
			return "The conversion produced no digits.";

		return "digits {} (first-digit exponent {})"_f << CStr(Digits, Info.m_nDigits) << Info.m_Exponent10;
	}

	template <typename tf_CBig>
	CStr fg_ApproximateRounded(tf_CBig const &_Significand, int64 _Exponent2, int64 _nDigits, int64 _nGuardBits, bool &o_bDecided)
	{
		ch8 Digits[2000];
		CStrFloatDecimalDigits Info;
		fg_StrBigRoundedDigits(_Significand, _Exponent2, _nDigits, TCLimitsInt<int64>::mc_Min, Digits, Info, _nGuardBits, &o_bDecided);
		return "digits {} (first-digit exponent {})"_f << CStr(Digits, Info.m_nDigits) << Info.m_Exponent10;
	}

	// _Mantissa selects zero, all ones, one or random bits, in that order. When _bField is true, _Exponent2 is the raw exponent
	// field, including zero for subnormals.
	template <typename tf_CFloat>
	tf_CFloat fg_EdgeValue(CRandom &_Random, umint _Mantissa, int64 _Exponent2, bool _bField)
	{
		constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;

		CStrBigUnsigned Mantissa;
		for (int64 iBit = 0; iBit < tf_CFloat::mc_MantissaBits; ++iBit)
		{
			if (_Mantissa == 1 || (_Mantissa == 3 && (_Random.f_Next() & 1)))
				Mantissa.f_SetBit(umint(iBit));
		}
		if (_Mantissa == 2)
			Mantissa.f_Set(1);

		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
		return fg_StrFloatFromBits<tf_CFloat>(false, _bField ? _Exponent2 : c_Bias + _Exponent2, fg_StrBigToInteger<CUnsignedInteger>(Mantissa));
	}

	template <typename tf_CFloat>
	CStr fg_CheckParse(CDecimal const &_Decimal)
	{
		constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;
		constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;

		CStr Text = fg_DecimalText(_Decimal);
		tf_CFloat Value = fg_OurParse<tf_CFloat>(Text);
		if (Value.f_IsNan())
			return "The parser rejected {}."_f << Text;

		bool bZeroDigits = _Decimal.m_Value.f_IsZero();
		if (Value.f_IsInfinity())
		{
			// The overflow threshold is halfway from the largest finite value to the next power of two. The tie rounds to infinity.
			CStrBigUnsigned Threshold;
			Threshold.f_SetBit(umint(c_MantissaBits + 2));
			CStrBigUnsigned One;
			One.f_Set(1);
			Threshold.f_SubtractShifted(One, 0);
			if (bZeroDigits || fg_CompareDecimalBinary(_Decimal, Threshold, c_Bias - c_MantissaBits - 1) < 0)
				return "{} incorrectly parsed as infinity."_f << Text;
			return {};
		}

		if (Value.f_GetExponentBits() == 0 && Value.f_GetMantissaBits() == 0)
		{
			if (bZeroDigits)
				return {};

			// A tie at half the smallest subnormal rounds to zero because zero has an even significand.
			CStrBigUnsigned Half;
			Half.f_Set(1);
			if (fg_CompareDecimalBinary(_Decimal, Half, 1 - c_Bias - c_MantissaBits - 1) > 0)
				return "{} incorrectly parsed as zero."_f << Text;
			return {};
		}

		if (bZeroDigits)
			return "{} should have parsed as zero."_f << Text;

		if (!fg_RoundsTo(_Decimal, TCBinaryValue<tf_CFloat>(Value)))
			return "The parser rounded {} to the wrong value."_f << Text;

		return {};
	}

	CDecimal fg_RandomDecimal(CRandom &_Random, umint _MaxDigits, int64 _MinExponent, int64 _MaxExponent)
	{
		CDecimal Decimal;
		umint nDigits = umint(_Random.f_Range(_MaxDigits)) + 1;
		for (umint iDigit = 0; iDigit < nDigits; ++iDigit)
			Decimal.m_Digits += "{}"_f << _Random.f_Range(10);
		Decimal.m_Exponent = _MinExponent + int64(_Random.f_Range(uint64(_MaxExponent - _MinExponent + 1)));
		Decimal.m_Value = fg_BigFromDecimal<CStrBigUnsigned>(Decimal.m_Digits);
		return Decimal;
	}

	template <typename tf_CFloat>
	tf_CFloat fg_RandomValue(CRandom &_Random, int64 _MaxExponentOffset)
	{
		constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;

		CStrBigUnsigned Mantissa;
		for (int64 iBit = 0; iBit < tf_CFloat::mc_MantissaBits; ++iBit)
		{
			if (_Random.f_Next() & 1)
				Mantissa.f_SetBit(umint(iBit));
		}

		int64 Exponent = c_Bias + int64(_Random.f_Range(uint64(2 * _MaxExponentOffset + 1))) - _MaxExponentOffset;
		if (Exponent == 0 && Mantissa.f_IsZero())
			Mantissa.f_Set(1);

		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
		return fg_StrFloatFromBits<tf_CFloat>(false, Exponent, fg_StrBigToInteger<CUnsignedInteger>(Mantissa));
	}

	// Both product implementations must agree on when to fall back. Compare the digits with the exact result only when the fast
	// path succeeds.
	template <typename tf_CFloat>
	CStr fg_CheckFastShortest(tf_CFloat const &_Value, umint &o_nUndecided)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		uint64 Mantissa = uint64(CUnsignedInteger(_Value.f_GetMantissaBits()));
		int64 Exponent = int64(uint64(CUnsignedInteger(_Value.f_GetExponentBits())));

		CStrBigUnsigned BigSignificand;
		CStrFloatValue Value;
		fg_StrFloatValue(_Value, &BigSignificand, Value);

		constexpr CStrFloatShortestTraits c_Traits = gc_StrFloatShortestTraits<tf_CFloat>;
		CStrFloatShortestDecimal Native;
		CStrFloatShortestDecimal Pieces;
		bool bNative = fg_StrFloatShortestDecimal<true>(c_Traits, Value.m_Significand, Value.m_Exponent2, Value.m_bLowerGapHalf, Native);
		bool bPieces = fg_StrFloatShortestDecimal<false>(c_Traits, Value.m_Significand, Value.m_Exponent2, Value.m_bLowerGapHalf, Pieces);
		if (bNative != bPieces || (bNative && (Native.m_Digits != Pieces.m_Digits || Native.m_Exponent10 != Pieces.m_Exponent10)))
			return "Paths differ. Fields hold {}e{} (32-bit) and {}e{} (native), zero on failure."_f << Pieces.m_Digits << Pieces.m_Exponent10 << Native.m_Digits << Native.m_Exponent10;

		if (!bNative)
		{
			++o_nUndecided;
			return {};
		}

		if (Native.m_Digits % 10 == 0)
			return "{}e{} has a trailing zero."_f << Native.m_Digits << Native.m_Exponent10;

		TCBinaryValue<tf_CFloat> Binary(_Value);
		bool bLowerGapHalf = Mantissa == 0 && Exponent > 1;
		ch8 Digits[gc_StrFloatMaxShortestDigits<tf_CFloat>];
		CStrFloatDecimalDigits Info;
		if (!fg_StrBigShortestDigits(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, Digits, gc_StrFloatMaxShortestDigits<tf_CFloat>, Info))
			return "The exact conversion produced no digits.";

		CStr Exact = "{}e{}"_f << CStr(Digits, Info.m_nDigits) << (Info.m_Exponent10 - Info.m_nDigits + 1);
		CStr Fast = "{}e{}"_f << Native.m_Digits << Native.m_Exponent10;
		if (Fast != Exact)
			return "The fast conversion gave {}. The exact conversion gave {}."_f << Fast << Exact;

		return {};
	}

	template <typename tf_CFloat>
	void fg_CheckFastShortestFormat(CStr const &_Name, umint _nRandom)
	{
		DMibTestCategory(_Name)
		{
			using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
			constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;
			constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;
			constexpr uint64 c_MaxExponent = c_Bias * 2;

			CStr FirstFailure;
			umint nFailures = 0;
			umint nUndecided = 0;
			auto fCheck = [&](tf_CFloat const &_Value)
				{
					CStr Failure = fg_CheckFastShortest(_Value, nUndecided);
					if (Failure.f_IsEmpty())
						return;

					if (!nFailures)
						FirstFailure = "{}: {}"_f << _Value << Failure;
					++nFailures;
				}
			;

			auto fValue = [](uint64 _Exponent, uint64 _Mantissa)
				{
					return fg_StrFloatFromBits<tf_CFloat>(false, int64(_Exponent), CUnsignedInteger(_Mantissa));
				}
			;

			if constexpr (c_MantissaBits < 32 && tf_CFloat::mc_ExponentBits <= 5)
			{
				for (uint64 Exponent = 0; Exponent <= c_MaxExponent; ++Exponent)
				{
					for (uint64 Mantissa = 0; Mantissa < (uint64(1) << c_MantissaBits); ++Mantissa)
					{
						if (Exponent != 0 || Mantissa != 0)
							fCheck(fValue(Exponent, Mantissa));
					}
				}
			}
			else
			{
				CRandom Random;
				for (umint iValue = 0; iValue < _nRandom; ++iValue)
					fCheck(fg_RandomValue<tf_CFloat>(Random, c_Bias));

				uint64 MantissaMask = (uint64(1) << c_MantissaBits) - 1;
				for (uint64 Exponent : {uint64(0), uint64(1), uint64(2), c_MaxExponent - 1, c_MaxExponent})
				{
					for (uint64 Mantissa : {uint64(0), uint64(1), uint64(2), MantissaMask - 1, MantissaMask})
					{
						if (Exponent != 0 || Mantissa != 0)
							fCheck(fValue(Exponent, Mantissa));
					}
				}

				// These inputs can put a scaled interval endpoint exactly on an integer.
				for (uint64 Integer = 1; Integer <= 100000; ++Integer)
				{
					tf_CFloat Value = tf_CFloat::fs_FromInt(Integer);
					fCheck(Value);
					fCheck(Value / fg_Convert<tf_CFloat>(100));
					fCheck(Value * fg_Convert<tf_CFloat>(1000000));
				}

				for (uint64 Exponent = 1; Exponent <= c_MaxExponent; ++Exponent)
					fCheck(fValue(Exponent, 0));

				for (int64 Power = -400; Power <= 400; ++Power)
				{
					tf_CFloat Value = fg_Convert<tf_CFloat>(10).f_Pow(fg_Convert<tf_CFloat>(Power));
					if (!Value.f_IsInvalid() && Value != tf_CFloat::fs_Zero())
						fCheck(Value);
				}
			}

			DMibExpect(FirstFailure, ==, "");
			DMibExpect(nFailures, ==, umint(0));
			DMibExpect(nUndecided, ==, umint(0));
		};
	}

	// Use integer powers as a reference. For nonintegral x, floor(-x) equals -floor(x) - 1.
	CStr fg_CheckLogarithms(int64 _MaxExponent)
	{
		CStrBigUnsigned Power2;
		Power2.f_Set(1);
		CStrBigUnsigned Power10Above;
		Power10Above.f_Set(10);
		CStrBigUnsigned ThreePower10Above;
		ThreePower10Above.f_Set(3);
		int64 Log10 = 0;
		int64 Log10Third = -1;

		CStrBigUnsigned Power10;
		Power10.f_Set(1);

		for (int64 Exponent = 0; Exponent <= _MaxExponent; ++Exponent)
		{
			while (CStrBigUnsigned::fs_Compare(Power2, Power10Above) >= 0)
			{
				Power10Above.f_Multiply(10);
				++Log10;
			}

			// ThreePower10Above tracks 3 * 10^(Log10Third + 1).
			if (Exponent >= 2)
			{
				while (CStrBigUnsigned::fs_Compare(Power2, ThreePower10Above) >= 0)
				{
					ThreePower10Above.f_Multiply(10);
					++Log10Third;
				}
			}

			if (fg_StrFloorLog10Pow2(Exponent) != Log10)
				return "Expected floor(log10(2^{})) to be {}. Got {}."_f << Exponent << Log10 << fg_StrFloorLog10Pow2(Exponent);
			if (Exponent > 0 && fg_StrFloorLog10Pow2(-Exponent) != -Log10 - 1)
				return "Expected floor(log10(2^-{})) to be {}. Got {}."_f << Exponent << (-Log10 - 1) << fg_StrFloorLog10Pow2(-Exponent);

			// Use 3/4 * 2^(2 - Exponent) = 1 / (2^Exponent / 3) to cover nonpositive exponents.
			if (Exponent >= 2 && fg_StrFloorLog10ThreeQuartersPow2(2 - Exponent) != -Log10Third - 1)
				return "Expected floor(log10(3/4 * 2^{})) to be {}."_f << (2 - Exponent) << (-Log10Third - 1);

			int64 Log2 = int64(Power10.f_GetBitLength()) - 1;
			if (fg_StrFloorLog2Pow10(Exponent) != Log2)
				return "Expected floor(log2(10^{})) to be {}. Got {}."_f << Exponent << Log2 << fg_StrFloorLog2Pow10(Exponent);
			if (Exponent > 0 && fg_StrFloorLog2Pow10(-Exponent) != -Log2 - 1)
				return "Expected floor(log2(10^-{})) to be {}."_f << Exponent << (-Log2 - 1);

			Power2.f_ShiftLeft(1);
			Power10.f_Multiply(10);
		}

		CStrBigUnsigned ThreeTimesPower2;
		ThreeTimesPower2.f_Set(3);
		CStrBigUnsigned Power10AboveThree;
		Power10AboveThree.f_Set(10);
		int64 Log10Three = 0;
		for (int64 Exponent = 2; Exponent <= _MaxExponent; ++Exponent)
		{
			while (CStrBigUnsigned::fs_Compare(ThreeTimesPower2, Power10AboveThree) >= 0)
			{
				Power10AboveThree.f_Multiply(10);
				++Log10Three;
			}

			if (fg_StrFloorLog10ThreeQuartersPow2(Exponent) != Log10Three)
				return "Expected floor(log10(3/4 * 2^{})) to be {}."_f << Exponent << Log10Three;

			ThreeTimesPower2.f_ShiftLeft(1);
		}

		if (fg_StrFloorLog10ThreeQuartersPow2(1) != 0 || fg_StrFloorLog10ThreeQuartersPow2(0) != -1)
			return "The result for floor(log10(3/4 * 2^e)) is incorrect for e = 0 or e = 1.";

		return {};
	}

	CStr fg_CheckPowersOfTen128()
	{
		auto const &Table = gc_StrPowersOfFive;
		for (int64 Power = gc_StrSmallestPowerOfFive; Power <= gc_StrLargestPowerOfFive; ++Power)
		{
			umint iEntry = umint(Power - gc_StrSmallestPowerOfFive) * 2;
			CStrBigUnsigned Entry;
			Entry.f_Set(Table.m_Values[iEntry]);
			Entry.f_ShiftLeft(64);
			CStrBigUnsigned Low;
			Low.f_Set(Table.m_Values[iEntry + 1]);
			Entry.f_Add(Low);

			// The normalized target is 10^Power * 2^(127 - Log2). Apply the same scale to the two-unit tolerance as to the table entry.
			int64 Log2 = fg_StrFloorLog2Pow10(Power);
			CStrBigUnsigned Scaled = Entry;
			CStrBigUnsigned Exact;
			Exact.f_Set(1);
			CStrBigUnsigned Unit;
			Unit.f_Set(2);
			if (Power >= 0)
			{
				Exact.f_MultiplyPow10(uint64(Power));
				if (Log2 >= 127)
				{
					Scaled.f_ShiftLeft(umint(Log2 - 127));
					Unit.f_ShiftLeft(umint(Log2 - 127));
				}
				else
					Exact.f_ShiftLeft(umint(127 - Log2));
			}
			else
			{
				Scaled.f_MultiplyPow10(uint64(-Power));
				Unit.f_MultiplyPow10(uint64(-Power));
				Exact.f_ShiftLeft(umint(127 - Log2));
			}

			if (Entry.f_GetBitLength() != 128)
				return "The table entry for 10^{} is not normalized."_f << Power;

			CStrBigUnsigned Difference = CStrBigUnsigned::fs_Compare(Scaled, Exact) >= 0 ? Scaled : Exact;
			Difference.f_SubtractShifted(CStrBigUnsigned::fs_Compare(Scaled, Exact) >= 0 ? Exact : Scaled, 0);
			if (CStrBigUnsigned::fs_Compare(Difference, Unit) > 0)
				return "The table entry for 10^{} differs from the exact value by more than two units in the last place."_f << Power;
		}

		return {};
	}

	// Call the general parser directly to exercise its syntax handling while keeping the same digit reader. Compare the end
	// positions as well as the result bits.
	template <typename tf_CFloat>
	CStr fg_CheckParsePaths(CStr const &_Text)
	{
		tf_CFloat Strict = tf_CFloat::fs_QNan();
		if (!fg_StrDecimalToFloat(_Text.f_GetStr(), _Text.f_GetStr() + _Text.f_GetLen(), Strict))
			return "The parser rejected {}."_f << _Text;

		ch8 const *pFast = _Text.f_GetStr();
		tf_CFloat Fast = fg_StrToFloatParse(pFast, tf_CFloat::fs_SNan(), (ch8 const *)nullptr, false, (ch8 const *)nullptr);

		ch8 const *pMaxLen = _Text.f_GetStr();
		tf_CFloat MaxLen = fg_StrToFloatParse(pMaxLen, _Text.f_GetLen(), tf_CFloat::fs_SNan(), (ch8 const *)nullptr, false, (ch8 const *)nullptr);

		uch8 const *pGeneral = (uch8 const *)_Text.f_GetStr();
		tf_CFloat General = fg_StrToFloatParseGeneral<false>(pGeneral, (uch8 const *)nullptr, tf_CFloat::fs_SNan(), (uch8 const *)nullptr, false, (uch8 const *)nullptr, false);

		uch8 const *pGeneralMaxLen = (uch8 const *)_Text.f_GetStr();
		tf_CFloat GeneralMaxLen = fg_StrToFloatParseGeneral<true>
			(
				pGeneralMaxLen
				, pGeneralMaxLen + _Text.f_GetLen()
				, tf_CFloat::fs_SNan()
				, (uch8 const *)nullptr
				, false
				, (uch8 const *)nullptr
				, false
			)
		;

		CWStr Wide = _Text;
		ch16 const *pWide = Wide.f_GetStr();
		tf_CFloat FromWide = fg_StrToFloatParse(pWide, tf_CFloat::fs_SNan(), (ch16 const *)nullptr, false, (ch16 const *)nullptr);

		ch8 const *pEnd = _Text.f_GetStr() + _Text.f_GetLen();
		if (pFast != pEnd || pMaxLen != pEnd || (ch8 const *)pGeneral != pEnd || (ch8 const *)pGeneralMaxLen != pEnd || pWide != Wide.f_GetStr() + Wide.f_GetLen())
			return "A parser returned an unexpected end position for {}."_f << _Text;

		for (tf_CFloat const &Value : {Fast, MaxLen, General, GeneralMaxLen, FromWide})
		{
			if (!fg_SameBits(Value, Strict))
				return "The parsers disagree on the bits for {}."_f << _Text;
		}

		return {};
	}

	template <typename tf_CFloat>
	CStr fg_CheckParsePathsRandom(umint _nTexts, int64 _MaxExponent10)
	{
		CRandom Random;
		for (umint iText = 0; iText < _nTexts; ++iText)
		{
			CStr Text;
			uint64 Form = Random.f_Next();
			if (Form & 1)
				Text += (Form & 2) ? "-" : "+";

			umint nLeadingZeros = (Form & 4) ? umint(Random.f_Range(25)) : 0;
			umint nInteger = umint(Random.f_Range(25));
			umint nFraction = (Form & 8) ? umint(Random.f_Range(25)) : 0;
			if (nInteger == 0 && nFraction == 0 && nLeadingZeros == 0)
				nInteger = 1;

			for (umint iDigit = 0; iDigit < nLeadingZeros; ++iDigit)
				Text += "0";
			for (umint iDigit = 0; iDigit < nInteger; ++iDigit)
				Text += "{}"_f << Random.f_Range(10);

			if (nFraction != 0 || (Form & 16))
			{
				Text += ".";
				umint nFractionZeros = (Form & 32) ? umint(Random.f_Range(25)) : 0;
				for (umint iDigit = 0; iDigit < nFractionZeros; ++iDigit)
					Text += "0";
				for (umint iDigit = 0; iDigit < nFraction; ++iDigit)
					Text += "{}"_f << Random.f_Range(10);
			}

			if (Form & 64)
			{
				int64 Exponent = int64(Random.f_Range(uint64(2 * _MaxExponent10 + 1))) - _MaxExponent10;
				Text += "{}{}"_f << ((Form & 128) ? "E" : "e") << Exponent;
			}

			CStr Failure = fg_CheckParsePaths<tf_CFloat>(Text);
			if (!Failure.f_IsEmpty())
				return Failure;
		}

		return {};
	}

	int64 fg_ExactExponent10(CStrBigUnsigned const &_Significand, int64 _Exponent2)
	{
		int64 TopExponent2 = _Exponent2 + int64(_Significand.f_GetBitLength()) - 1;
		int64 Exponent10 = fg_StrFloorLog10Pow2Estimate(TopExponent2) - 1;
		auto fAtLeast = [&](int64 _Power)
			{
				return fg_CompareDecimalBinary(fg_MakeDecimal("1", _Power), _Significand, _Exponent2) <= 0;
			}
		;

		while (fAtLeast(Exponent10 + 1))
			++Exponent10;
		while (!fAtLeast(Exponent10))
			--Exponent10;

		return Exponent10;
	}

	// The midpoint checks use the position of the returned digits. If a carry raises that position, they can accept values outside
	// the interval for the original rounding unit.
	CStr fg_CheckRoundedDigits(CStrBigUnsigned const &_Significand, int64 _Exponent2, int64 _nDigits, int64 _MinPosition, CStr const &_Digits, CStrFloatDecimalDigits const &_Info)
	{
		int64 Exponent10 = fg_ExactExponent10(_Significand, _Exponent2);
		int64 Position = fg_Max(Exponent10 - _nDigits + 1, _MinPosition);
		int64 OurPosition = _Info.m_Exponent10 - int64(_Info.m_nDigits) + 1;
		CStr Text = "{}e{}"_f << _Digits << OurPosition;

		if (_Digits.f_GetLen() != _Info.m_nDigits)
			return "For {}, the reported digit count of {} differs from the number of characters."_f << Text << _Info.m_nDigits;

		if (_Info.m_bZero)
		{
			if (_Digits != "0" || OurPosition != Position)
				return "Result {} claims to be zero. Expected the digit 0 at decimal position {}."_f << Text << Position;

			if (fg_CompareDecimalBinary(fg_MakeDecimal("5", Position - 1), _Significand, _Exponent2) <= 0)
				return "The result {} is zero even though the input is at least half a unit."_f << Text;

			return {};
		}

		if (_Digits.f_GetStr()[0] == '0')
			return "{} has a leading zero."_f << Text;

		if (int64(_Info.m_nDigits) > _nDigits)
			return "{} exceeds the limit of {} significant digits."_f << Text << _nDigits;

		CStr Scaled = _Digits + "0";
		if (fg_CompareDecimalBinary(fg_MakeDecimal(fg_AddUnit(Scaled, -5), OurPosition - 1), _Significand, _Exponent2) > 0)
			return "{} exceeds the input by more than half a unit at the reported position."_f << Text;
		if (fg_CompareDecimalBinary(fg_MakeDecimal(fg_AddUnit(Scaled, 5), OurPosition - 1), _Significand, _Exponent2) <= 0)
			return "{} falls short of the input by at least half a unit at the reported position."_f << Text;

		if (OurPosition == Position)
			return {};

		// A carry into a new leading digit can raise the final position by one when all available digits were already in use.
		bool bPowerOfTen = true;
		for (umint iDigit = 1; iDigit < umint(_Digits.f_GetLen()); ++iDigit)
			bPowerOfTen = bPowerOfTen && _Digits.f_GetStr()[iDigit] == '0';
		if (OurPosition == Position + 1 && _Digits.f_GetStr()[0] == '1' && bPowerOfTen && Position == Exponent10 - _nDigits + 1)
			return {};

		return "Result {} has an unexpected decimal position. The position before any carry was {}."_f << Text << Position;
	}

	template <typename tf_CFloat>
	CStr fg_CheckRounding(tf_CFloat const &_Value, int64 _nDigits, int64 _MinPosition, umint &o_nUndecided)
	{
		constexpr CStrFloatType c_Type = gc_StrFloatType<tf_CFloat>;

		CStrBigUnsigned BigSignificand;
		CStrFloatValue Value;
		fg_StrFloatValue(_Value, &BigSignificand, Value);
		CStrBigUnsigned Significand = Value.m_pSignificand ? *Value.m_pSignificand : BigSignificand;
		if (!Value.m_pSignificand)
			Significand.f_Set(Value.m_Significand);

		auto fText = [](ch8 const *_pDigits, CStrFloatDecimalDigits const &_Info) -> CStr
			{
				return "digits {} (first-digit exponent {}){}"_f << CStr(_pDigits, _Info.m_nDigits) << _Info.m_Exponent10 << (_Info.m_bZero ? " (rounded to zero)" : "");
			}
		;

		ch8 Digits[c_Type.m_MaxDigits + 2];
		CStrFloatDecimalDigits Info;
		fg_StrFloatRoundedDigits(Value, c_Type, _nDigits, _MinPosition, Digits, Info);
		CStr Expected = fText(Digits, Info);

		ch8 BigDigits[c_Type.m_MaxDigits + 2];
		CStrFloatDecimalDigits BigInfo;
		fg_StrBigRoundedDigits(Significand, Value.m_Exponent2, _nDigits, _MinPosition, BigDigits, BigInfo, gc_StrFloatApproximateExtraBits, nullptr);
		if (fText(BigDigits, BigInfo) != Expected)
			return "For {}, big integer rounding gave {}. Expected {}."_f << _Value << fText(BigDigits, BigInfo) << Expected;

		CStrBigUnsigned32 Significand32 = fg_BigFromDecimal<CStrBigUnsigned32>(fg_BigToDecimal(Significand));
		fg_StrBigRoundedDigits(Significand32, Value.m_Exponent2, _nDigits, _MinPosition, BigDigits, BigInfo, gc_StrFloatApproximateExtraBits, nullptr);
		if (fText(BigDigits, BigInfo) != Expected)
			return "For {}, 32-bit limbs gave {}. Expected {}."_f << _Value << fText(BigDigits, BigInfo) << Expected;

		if (!Value.m_pSignificand && c_Type.m_bFastRounding && _nDigits <= gc_StrFloatMaxFastRoundedDigits)
		{
			for (bool bNative : {true, false})
			{
				ch8 FastDigits[c_Type.m_MaxDigits + 2];
				CStrFloatDecimalDigits FastInfo;
				bool bDecided
					= bNative
					? fg_StrFloatRoundedDigits64<true>(Value.m_Significand, Value.m_Exponent2, _nDigits, _MinPosition, FastDigits, FastInfo)
					: fg_StrFloatRoundedDigits64<false>(Value.m_Significand, Value.m_Exponent2, _nDigits, _MinPosition, FastDigits, FastInfo)
				;
				if (!bDecided)
				{
					++o_nUndecided;
					continue;
				}
				if (fText(FastDigits, FastInfo) != Expected)
					return "For {}, 64-bit rounding gave {}. Expected {}."_f << _Value << fText(FastDigits, FastInfo) << Expected;
			}
		}

		CStr Failure = fg_CheckRoundedDigits(Significand, Value.m_Exponent2, _nDigits, _MinPosition, CStr(Digits, Info.m_nDigits), Info);
		if (!Failure.f_IsEmpty())
			return "For {} with {} digits and minimum position {}, {}"_f << _Value << _nDigits << _MinPosition << Failure;

		return {};
	}

	template <typename tf_CFloat>
	tf_CFloat fg_Neighbor(tf_CFloat const &_Value, bool _bAbove)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;

		CStrBigUnsigned Mantissa;
		fg_StrBigFromInteger(CUnsignedInteger(_Value.f_GetMantissaBits()), Mantissa);
		int64 Exponent = int64(uint64(CUnsignedInteger(_Value.f_GetExponentBits())));

		CStrBigUnsigned One;
		One.f_Set(1);
		if (_bAbove)
		{
			Mantissa.f_Add(typename CStrBigUnsigned::CLimb(1));
			if (int64(Mantissa.f_GetBitLength()) > tf_CFloat::mc_MantissaBits)
			{
				Mantissa.f_Set(0);
				++Exponent;
			}
		}
		else if (Mantissa.f_IsZero())
		{
			for (int64 iBit = 0; iBit < tf_CFloat::mc_MantissaBits; ++iBit)
				Mantissa.f_SetBit(umint(iBit));
			--Exponent;
		}
		else
			Mantissa.f_SubtractShifted(One, 0);

		return fg_StrFloatFromBits<tf_CFloat>(false, Exponent, fg_StrBigToInteger<CUnsignedInteger>(Mantissa));
	}

	template <typename tf_CFloat>
	NContainer::TCVector<tf_CFloat> fg_RoundingEdgeValues(int64 _MinPower, int64 _MaxPower)
	{
		NContainer::TCVector<tf_CFloat> Values;
		auto fAdd = [&](tf_CFloat const &_Value)
			{
				if (!_Value.f_IsInvalid() && _Value > tf_CFloat::fs_Zero())
					Values.f_Insert(_Value);
			}
		;

		for (int64 Power = _MinPower; Power <= _MaxPower; ++Power)
		{
			tf_CFloat Value = fg_OurParse<tf_CFloat>("1e{}"_f << Power);
			if (Value.f_IsInvalid() || Value == tf_CFloat::fs_Zero())
				continue;
			fAdd(Value);
			fAdd(fg_Neighbor(Value, true));
			fAdd(fg_Neighbor(Value, false));
		}

		for (ch8 const *pText : {"0.5", "1.5", "2.5", "0.125", "0.375", "12.5", "0.25", "1250", "1.0625", "0.0078125", "9.5", "99.5", "999.5", "0.95", "0.995"})
			fAdd(fg_OurParse<tf_CFloat>(pText));

		return Values;
	}

	struct CFloatConversion_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();

	private:
		template <typename tf_CFloat>
		void fp_CheckFormat(CStr const &_Name, umint _nExactValues, umint _nRoundTripValues, int64 _MaxExponentOffset, umint _nDecimals, umint _MaxDecimalDigits);
		template <typename tf_CFloat>
		void fp_CheckRounding(CStr const &_Name, umint _nRandomValues, int64 _MaxExponentOffset, umint _nPositions, int64 _MaxEdgePower);
		template <typename tf_CFloat>
		void fp_CheckApproximateShortest(CStr const &_Name, umint _nRandomValues, int64 _MaxExponentOffset, umint _nLimitValues);
		template <typename tf_CFloat>
		void fp_CheckBeyondExactRange(CStr const &_Name, bool _bEdges, umint _nRandomValues, umint _nExactValues);
	};

	template <typename tf_CFloat>
	bool fg_LowerGapHalf(tf_CFloat const &_Value)
	{
		using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
		return CUnsignedInteger(_Value.f_GetMantissaBits()) == CUnsignedInteger(0) && CUnsignedInteger(_Value.f_GetExponentBits()) > CUnsignedInteger(1);
	}

	// Run the approximation inside the exact range so the exact result is available for comparison. The native and explicit
	// 32-bit limb conversions must agree on whether the precision suffices.
	template <typename tf_CFloat>
	void CFloatConversion_Tests::fp_CheckApproximateShortest(CStr const &_Name, umint _nRandomValues, int64 _MaxExponentOffset, umint _nLimitValues)
	{
		DMibTestCategory(_Name)
		{
			CStr FirstFailure;
			umint nFailures = 0;
			umint nUndecided = 0;
			umint nValues = 0;

			auto fCheckValue = [&](tf_CFloat const &_Value)
				{
					++nValues;
					TCBinaryValue<tf_CFloat> Binary(_Value);
					bool bLowerGapHalf = fg_LowerGapHalf(_Value);

					ch8 Digits[2000];
					CStrFloatDecimalDigits Info;
					if (!fg_StrBigShortestDigits(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, Digits, 2000, Info))
					{
						if (!nFailures++)
							FirstFailure = "The exact conversion produced no digits for {}."_f << _Value;
						return;
					}
					CStr Exact = "digits {} (first-digit exponent {})"_f << CStr(Digits, Info.m_nDigits) << Info.m_Exponent10;

					bool bDecided = false;
					CStr Approximate = fg_ApproximateShortest(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, gc_StrFloatApproximateExtraBits, bDecided);
					bool bDecided32 = false;
					CStrBigUnsigned32 Significand32 = fg_BigFromDecimal<CStrBigUnsigned32>(fg_BigToDecimal(Binary.m_Significand));
					CStr Approximate32 = fg_ApproximateShortest(Significand32, Binary.m_Exponent2, bLowerGapHalf, gc_StrFloatApproximateExtraBits, bDecided32);

					if (Approximate32 != Approximate || bDecided32 != bDecided)
					{
						if (!nFailures++)
							FirstFailure = "For {}, 32-bit limbs gave {}. Expected {}."_f << _Value << Approximate32 << Approximate;
						return;
					}

					if (!bDecided)
					{
						++nUndecided;
						return;
					}

					if (Approximate != Exact)
					{
						if (!nFailures++)
							FirstFailure = "For {}, the approximation gave {}. Expected {}."_f << _Value << Approximate << Exact;
					}
				}
			;

			CRandom Random;
			for (umint iValue = 0; iValue < _nRandomValues; ++iValue)
				fCheckValue(fg_RandomValue<tf_CFloat>(Random, _MaxExponentOffset));

			for (umint iValue = 0; iValue < _nLimitValues; ++iValue)
			{
				int64 Exponent2 = gc_StrFloatMaxExactExponent2 - int64(Random.f_Range(100));
				fCheckValue(fg_EdgeValue<tf_CFloat>(Random, 3, (iValue & 1) ? Exponent2 : -Exponent2, false));
			}

			DMibExpect(FirstFailure, ==, "");
			DMibExpect(nFailures, ==, umint(0));
			DMibExpect(nUndecided <= nValues / 100, ==, true);
		};
	}

	// Start with very few guard bits to exercise retries. Near the exact range we can also afford to check the results against
	// exact integer arithmetic.
	template <typename tf_CFloat>
	void CFloatConversion_Tests::fp_CheckBeyondExactRange(CStr const &_Name, bool _bEdges, umint _nRandomValues, umint _nExactValues)
	{
		DMibTestCategory(_Name)
		{
			constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;
			constexpr CStrFloatType c_Type = gc_StrFloatType<tf_CFloat>;
			static_assert(tf_CFloat::mc_ExponentBits >= 20);

			CStr FirstFailure;
			umint nFailures = 0;
			auto fFail = [&](CStr const &_Failure)
				{
					if (_Failure.f_IsEmpty())
						return;

					if (!nFailures++)
						FirstFailure = _Failure;
				}
			;

			auto fCheckValue = [&](tf_CFloat const &_Value)
				{
					fFail(fg_CheckShortestByParsing(_Value));

					TCBinaryValue<tf_CFloat> Binary(_Value);
					bool bLowerGapHalf = fg_LowerGapHalf(_Value);
					CStrBigUnsigned32 Significand32 = fg_BigFromDecimal<CStrBigUnsigned32>(fg_BigToDecimal(Binary.m_Significand));

					bool bDecided = false;
					CStr Shortest = fg_ApproximateShortest(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, gc_StrFloatApproximateExtraBits, bDecided);
					if (!bDecided)
						fFail("For {}, the error bound could not confirm the shortest digits {}."_f << _Value << Shortest);

					for (int64 nGuardBits : {int64(1), int64(5)})
					{
						bool bRetryDecided = false;
						CStr Retried = fg_ApproximateShortest(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, nGuardBits, bRetryDecided);
						if (Retried != Shortest || !bRetryDecided)
							fFail("For {}, starting with {} guard bits gave {}. Expected {}."_f << _Value << nGuardBits << Retried << Shortest);
					}

					bool bDecided32 = false;
					CStr Shortest32 = fg_ApproximateShortest(Significand32, Binary.m_Exponent2, bLowerGapHalf, int64(1), bDecided32);
					if (Shortest32 != Shortest || !bDecided32)
						fFail("For {}, 32-bit limbs gave {}. Expected {}."_f << _Value << Shortest32 << Shortest);

					for (int64 nDigits : {int64(1), int64(17), int64(60), c_Type.m_BigDigits})
					{
						bool bRoundedDecided = false;
						CStr Rounded = fg_ApproximateRounded(Binary.m_Significand, Binary.m_Exponent2, nDigits, gc_StrFloatApproximateExtraBits, bRoundedDecided);
						bool bRetryDecided = false;
						CStr Retried = fg_ApproximateRounded(Binary.m_Significand, Binary.m_Exponent2, nDigits, 1, bRetryDecided);
						bool bDecided32 = false;
						CStr Rounded32 = fg_ApproximateRounded(Significand32, Binary.m_Exponent2, nDigits, 1, bDecided32);
						if (!bRoundedDecided || !bRetryDecided || !bDecided32 || Retried != Rounded || Rounded32 != Rounded)
							fFail("For {} at {} digits, got {}. Starting at one guard bit gave {} (native) and {} (32-bit)."_f << _Value << nDigits << Rounded << Retried << Rounded32);
					}
				}
			;

			CRandom Random;
			if (_bEdges)
			{
				for
				(
					int64 Exponent2 :
					{
						int64(1) << 20
						, int64(1) << 40
						, int64(1) << 61
						, c_Bias
						, -(int64(1) << 20)
						, -(int64(1) << 40)
						, -(int64(1) << 61)
						, 1 - c_Bias
					}
				)
				{
					for (umint Mantissa = 0; Mantissa < 4; ++Mantissa)
						fCheckValue(fg_EdgeValue<tf_CFloat>(Random, Mantissa, Exponent2, false));
				}

				for (umint Mantissa = 1; Mantissa < 4; ++Mantissa)
					fCheckValue(fg_EdgeValue<tf_CFloat>(Random, Mantissa, 0, true));
			}

			for (umint iValue = 0; iValue < _nRandomValues; ++iValue)
			{
				// Sample the bit length first so shorter exponents are also well represented.
				int64 nBits = 20 + int64(Random.f_Range(43));
				int64 Exponent2 = fg_Min(int64(Random.f_Range(uint64(1) << (nBits - 1))) + (int64(1) << (nBits - 1)), c_Bias);
				fCheckValue(fg_EdgeValue<tf_CFloat>(Random, 3, (iValue & 1) ? Exponent2 : -Exponent2, false));
			}

			for (umint iValue = 0; iValue < _nExactValues; ++iValue)
			{
				int64 Exponent2 = gc_StrFloatMaxExactExponent2 + 1 + int64(Random.f_Range(20));
				tf_CFloat Value = fg_EdgeValue<tf_CFloat>(Random, 3, (iValue & 1) ? Exponent2 : -Exponent2, false);
				fFail(fg_CheckShortest(Value));

				TCBinaryValue<tf_CFloat> Binary(Value);
				int64 nDigits = 1 + int64(Random.f_Range(uint64(c_Type.m_BigDigits)));
				ch8 Digits[2000];
				CStrFloatDecimalDigits Info;
				fg_StrBigRoundedDigits(Binary.m_Significand, Binary.m_Exponent2, nDigits, TCLimitsInt<int64>::mc_Min, Digits, Info, gc_StrFloatApproximateExtraBits, nullptr);
				CStr Failure = fg_CheckRoundedDigits(Binary.m_Significand, Binary.m_Exponent2, nDigits, TCLimitsInt<int64>::mc_Min, CStr(Digits, Info.m_nDigits), Info);
				if (!Failure.f_IsEmpty())
					fFail("For {} with {} digits, {}"_f << Value << nDigits << Failure);
			}

			DMibExpect(FirstFailure, ==, "");
			DMibExpect(nFailures, ==, umint(0));
		};
	}

	template <typename tf_CFloat>
	void CFloatConversion_Tests::fp_CheckFormat(CStr const &_Name, umint _nExactValues, umint _nRoundTripValues, int64 _MaxExponentOffset, umint _nDecimals, umint _MaxDecimalDigits)
	{
		DMibTestCategory(_Name)
		{
			using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
			constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;
			constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;

			// Limit the exact checks at the ends of the range because the full decimal expansion grows with the exponent magnitude.
			constexpr bool c_bExtremes = c_Bias <= 16383;

			CStr FirstFailure;
			umint nFailures = 0;
			auto fCheck = [&](CStr const &_Failure)
				{
					if (_Failure.f_IsEmpty())
						return;

					if (!nFailures)
						FirstFailure = _Failure;
					++nFailures;
				}
			;

			auto fCheckValue = [&](tf_CFloat const &_Value)
				{
					fCheck(fg_CheckShortest(_Value));

					TCBinaryValue<tf_CFloat> Binary(_Value);

					auto fDecimal = [&](CStrBigUnsigned const &_Significand, int64 _Exponent2, int64 _nExtraDigits) -> CDecimal
						{
							CStrBigUnsigned Value = _Significand;
							if (_Exponent2 >= 0)
							{
								Value.f_ShiftLeft(umint(_Exponent2));
								return {fg_BigToDecimal(Value), -_nExtraDigits, Value};
							}

							Value.f_MultiplyPow5(uint64(-_Exponent2));
							return {fg_BigToDecimal(Value), _Exponent2 - _nExtraDigits, Value};
						}
					;

					fCheck(fg_CheckParse<tf_CFloat>(fDecimal(Binary.m_Significand, Binary.m_Exponent2, 0)));
					fCheck(fg_CheckParse<tf_CFloat>(fDecimal(Binary.m_Upper, Binary.m_MidpointExponent2, 0)));
					fCheck(fg_CheckParse<tf_CFloat>(fDecimal(Binary.m_Lower, Binary.m_MidpointExponent2, 0)));

					for (aint Offset : {aint(-1), aint(1)})
					{
						for (CStrBigUnsigned const *pMidpoint : {&Binary.m_Upper, &Binary.m_Lower})
						{
							CStrBigUnsigned Scaled = *pMidpoint;
							Scaled.f_MultiplyPow10(40);
							if (Offset > 0)
								Scaled.f_Add(typename CStrBigUnsigned::CLimb(1));
							else if (!Scaled.f_IsZero())
							{
								CStrBigUnsigned One;
								One.f_Set(1);
								Scaled.f_SubtractShifted(One, 0);
							}
							fCheck(fg_CheckParse<tf_CFloat>(fDecimal(Scaled, Binary.m_MidpointExponent2, 40)));
						}
					}
				}
			;

			constexpr uint64 c_MaxExponent = c_Bias * 2;
			bool bAllValues = false;
			if constexpr (c_MantissaBits < 32)
			{
				if (_nExactValues == 0)
				{
					bAllValues = true;
					for (uint64 Exponent = 0; Exponent <= c_MaxExponent; ++Exponent)
					{
						for (uint64 Mantissa = 0; Mantissa < (uint64(1) << c_MantissaBits); ++Mantissa)
						{
							if (Exponent != 0 || Mantissa != 0)
								fCheckValue(fg_StrFloatFromBits<tf_CFloat>(false, int64(Exponent), CUnsignedInteger(Mantissa)));
						}
					}
				}
			}

			if (!bAllValues)
			{
				CRandom Random;
				for (umint iValue = 0; iValue < _nExactValues; ++iValue)
					fCheckValue(fg_RandomValue<tf_CFloat>(Random, _MaxExponentOffset));

				for (umint iValue = 0; iValue < _nRoundTripValues; ++iValue)
				{
					tf_CFloat Value = fg_RandomValue<tf_CFloat>(Random, _MaxExponentOffset);
					CDecimal Decimal = fg_OurShortest(Value);
					if (!fg_SameBits(fg_OurParse<tf_CFloat>(fg_DecimalText(Decimal)), Value))
						fCheck("Parsing {} failed to reproduce the original bits."_f << fg_DecimalText(Decimal));
				}

				if constexpr (c_bExtremes)
				{
					CStrBigUnsigned AllOnes;
					for (int64 iBit = 0; iBit < c_MantissaBits; ++iBit)
						AllOnes.f_SetBit(umint(iBit));
					CStrBigUnsigned One;
					One.f_Set(1);
					CStrBigUnsigned Zero;

					for (int64 Exponent : {int64(0), int64(1), int64(2), int64(c_MaxExponent)})
					{
						for (CStrBigUnsigned const *pMantissa : {&Zero, &One, &AllOnes})
						{
							if (Exponent == 0 && pMantissa == &Zero)
								continue;
							fCheckValue(fg_StrFloatFromBits<tf_CFloat>(false, Exponent, fg_StrBigToInteger<CUnsignedInteger>(*pMantissa)));
						}
					}
				}
			}

			int64 MaxExponent10 = int64(pfp64(c_bExtremes ? c_Bias + c_MantissaBits : _MaxExponentOffset + c_MantissaBits) * 0.30103) + 5;
			CRandom DecimalRandom;
			for (umint iDecimal = 0; iDecimal < _nDecimals; ++iDecimal)
				fCheck(fg_CheckParse<tf_CFloat>(fg_RandomDecimal(DecimalRandom, _MaxDecimalDigits, -MaxExponent10, MaxExponent10)));

			DMibExpect(FirstFailure, ==, "");
			DMibExpect(nFailures, ==, umint(0));
		};
	}

	template <typename tf_CFloat>
	void CFloatConversion_Tests::fp_CheckRounding(CStr const &_Name, umint _nRandomValues, int64 _MaxExponentOffset, umint _nPositions, int64 _MaxEdgePower)
	{
		DMibTestCategory(_Name)
		{
			using CUnsignedInteger = typename tf_CFloat::CUnsignedInteger;
			constexpr CStrFloatType c_Type = gc_StrFloatType<tf_CFloat>;
			constexpr int64 c_Bias = (int64(1) << (tf_CFloat::mc_ExponentBits - 1)) - 1;
			constexpr int64 c_MantissaBits = tf_CFloat::mc_MantissaBits;

			CStr FirstFailure;
			umint nFailures = 0;
			umint nUndecided = 0;
			umint nChecks = 0;
			CRandom PositionRandom;
			auto fCheckValue = [&](tf_CFloat const &_Value)
				{
					CStrBigUnsigned BigSignificand;
					CStrFloatValue Value;
					fg_StrFloatValue(_Value, &BigSignificand, Value);
					int64 TopExponent2 = Value.m_Exponent2 + int64(Value.m_pSignificand ? Value.m_pSignificand->f_GetBitLength() : umint(fg_GetHighestBitSet(Value.m_Significand)) + 1) - 1;
					int64 Exponent10 = fg_StrFloorLog10Pow2Estimate(TopExponent2);

					auto fCheck = [&](int64 _nDigits, int64 _MinPosition)
						{
							++nChecks;
							CStr Failure = fg_CheckRounding(_Value, _nDigits, _MinPosition, nUndecided);
							if (Failure.f_IsEmpty())
								return;
							if (!nFailures)
								FirstFailure = Failure;
							++nFailures;
						}
					;

					for (int64 nDigits = 1; nDigits <= c_Type.m_BigDigits; ++nDigits)
						fCheck(nDigits, TCLimitsInt<int64>::mc_Min);

					for (umint iPosition = 0; iPosition < _nPositions; ++iPosition)
					{
						int64 Offset = int64(PositionRandom.f_Range(uint64(c_Type.m_BigDigits + 5))) - 3;
						fCheck(c_Type.m_BigDigits, Exponent10 - Offset);
					}
				}
			;

			if constexpr (c_MantissaBits < 16)
			{
				if (_nRandomValues == 0)
				{
					for (uint64 Exponent = 0; Exponent <= uint64(c_Bias * 2); ++Exponent)
					{
						for (uint64 Mantissa = 0; Mantissa < (uint64(1) << c_MantissaBits); ++Mantissa)
						{
							if (Exponent != 0 || Mantissa != 0)
								fCheckValue(fg_StrFloatFromBits<tf_CFloat>(false, int64(Exponent), CUnsignedInteger(Mantissa)));
						}
					}
				}
			}

			if (_nRandomValues != 0)
			{
				CRandom Random;
				for (umint iValue = 0; iValue < _nRandomValues; ++iValue)
					fCheckValue(fg_RandomValue<tf_CFloat>(Random, _MaxExponentOffset));

				int64 MaxPower = fg_Min(int64(pfp64(fg_Min(_MaxExponentOffset, c_Bias)) * 0.30103) + 2, _MaxEdgePower);
				for (tf_CFloat const &Value : fg_RoundingEdgeValues<tf_CFloat>(-MaxPower, MaxPower))
					fCheckValue(Value);

				if (_MaxExponentOffset >= c_Bias)
				{
					CStrBigUnsigned AllOnes;
					for (int64 iBit = 0; iBit < c_MantissaBits; ++iBit)
						AllOnes.f_SetBit(umint(iBit));
					for (int64 Exponent : {int64(0), int64(1), c_Bias * 2})
					{
						fCheckValue(fg_StrFloatFromBits<tf_CFloat>(false, Exponent, CUnsignedInteger(1)));
						fCheckValue(fg_StrFloatFromBits<tf_CFloat>(false, Exponent, fg_StrBigToInteger<CUnsignedInteger>(AllOnes)));
					}
				}
			}

			DMibExpect(FirstFailure, ==, "");
			DMibExpect(nFailures, ==, umint(0));

			// Correct results alone would miss a regression that sent most inputs to the slower fallback.
			DMibExpect(nUndecided <= nChecks / 1000, ==, true);
		};
	}

	void CFloatConversion_Tests::f_DoTests()
	{
		DMibTestSuite("Fixed Values")
		{
			auto fShortest = [](auto _Value) -> CStr
				{
					return fg_DecimalText(fg_OurShortest(_Value));
				}
			;

			DMibExpect(fShortest(fp64(0.1)), ==, "1e-1");
			DMibExpect(fShortest(fp64(1.0 / 3.0)), ==, "3333333333333333e-16");
			DMibExpect(fShortest(fp64(0.1) + fp64(0.2)), ==, "30000000000000004e-17");
			DMibExpect(fShortest(fp64::fs_LimitMax()), ==, "17976931348623157e292");
			DMibExpect(fShortest(fp64(2.2250738585072014e-308)), ==, "22250738585072014e-324");
			DMibExpect(fShortest(fg_StrFloatFromBits<fp64>(false, 0, 1)), ==, "5e-324");
			DMibExpect(fShortest(fp64(9007199254740992.0)), ==, "9007199254740992e0");
			DMibExpect(fShortest(fp64(1e23)), ==, "1e23");
			DMibExpect(fShortest(fp64(123456.0)), ==, "123456e0");
			DMibExpect(fShortest(fp32(0.1f)), ==, "1e-1");
			DMibExpect(fShortest(fp32(1.0f / 3.0f)), ==, "33333334e-8");
			DMibExpect(fShortest(fp32::fs_LimitMax()), ==, "34028235e31");
			DMibExpect(fShortest(fg_StrFloatFromBits<fp32>(false, 0, 1)), ==, "1e-45");

			auto fParse64 = [](CStr const &_Text) -> uint64
				{
					return NMib::fg_BitCast<uint64>(fg_OurParse<fp64>(_Text).f_Get());
				}
			;

			DMibExpect(fParse64("0.1"), ==, uint64(0x3FB999999999999A));
			DMibExpect(fParse64("0.3333333333333333"), ==, uint64(0x3FD5555555555555));
			DMibExpect(fParse64("1e23"), ==, uint64(0x44B52D02C7E14AF6));
			DMibExpect(fParse64("9007199254740993"), ==, uint64(0x4340000000000000));
			DMibExpect(fParse64("5e-324"), ==, uint64(1));
			DMibExpect(fParse64("4e-324"), ==, uint64(1));
			DMibExpect(fParse64("2.4703282292062328e-324"), ==, uint64(1));
			DMibExpect(fParse64("2.4703282292062327e-324"), ==, uint64(0));
			DMibExpect(fParse64("2.2250738585072011e-308"), ==, uint64(0x000FFFFFFFFFFFFF));
			DMibExpect(fParse64("2.2250738585072012e-308"), ==, uint64(0x0010000000000000));
			DMibExpect(fParse64("1.7976931348623158e308"), ==, uint64(0x7FEFFFFFFFFFFFFF));
			DMibExpect(fParse64("1.7976931348623159e308"), ==, uint64(0x7FF0000000000000));
			DMibExpect(fParse64("1e400"), ==, uint64(0x7FF0000000000000));
			DMibExpect(fParse64("1e-400"), ==, uint64(0));
			DMibExpect(fParse64("-0"), ==, uint64(1) << 63);
			DMibExpect(fParse64("3.14159265358979323846264338327950288419716939937510"), ==, uint64(0x400921FB54442D18));

			DMibExpect(NMib::fg_BitCast<uint32>(fg_OurParse<fp32>("0.1").f_Get()), ==, uint32(0x3DCCCCCD));
			DMibExpect(NMib::fg_BitCast<uint32>(fg_OurParse<fp32>("3.4028235e38").f_Get()), ==, uint32(0x7F7FFFFF));
			DMibExpect(NMib::fg_BitCast<uint32>(fg_OurParse<fp32>("1e-46").f_Get()), ==, uint32(0));
		};

		DMibTestSuite("String Parser")
		{
			auto fParse = [](CStr const &_Text)
				{
					return _Text.f_ToFloatExact(fp64::fs_SNan());
				}
			;

			DMibExpect(fParse("5e-324").f_Get(), ==, 4.9406564584124654e-324);
			DMibExpect(fParse("0.3333333333333333").f_Get(), ==, 1.0 / 3.0);
			DMibExpect(fParse("0.30000000000000004").f_Get(), ==, 0.1 + 0.2);
			DMibExpect(fParse("1.7976931348623157e308").f_Get(), ==, 1.7976931348623157e308);
			DMibExpect(fParse("123456789012345678901234567890").f_Get(), ==, 123456789012345678901234567890.0);
			DMibExpect(fParse("e5").f_Get(), ==, 1e5);
			DMibExpect(fParse("-e2").f_Get(), ==, -100.0);
			DMibExpect(fParse("1.5e").f_Get(), ==, 1.5);
			DMibExpect(fParse(".5").f_Get(), ==, 0.5);
			DMibExpect(fParse("5.").f_Get(), ==, 5.0);
			DMibExpect(fParse("1e5-").f_Get(), ==, 1e-5);
			DMibExpect(fParse("+-+1.25").f_Get(), ==, 1.25);
			DMibExpect(fParse("0000.000125").f_Get(), ==, 0.000125);
			DMibExpect(fParse("1e400").f_IsInfinity(), ==, true);
			DMibExpect(fParse("1e-400").f_Get(), ==, 0.0);
			DMibExpect(fParse("1e").f_IsSNan(), ==, true);
			DMibExpect(fParse(".").f_IsSNan(), ==, true);
			DMibExpect(fParse("1x").f_IsSNan(), ==, true);
			DMibExpect(fParse("").f_IsSNan(), ==, true);
			DMibExpect(NMib::fg_BitCast<uint64>(fParse("-0").f_Get()), ==, uint64(1) << 63);
			DMibExpect(CStr("1.5 rest").f_ToFloatExact(fp64::fs_SNan()).f_Get(), ==, 1.5);
			DMibExpect(CStr("2.5x").f_ToFloat(fp64::fs_SNan()).f_Get(), ==, 2.5);
			DMibExpect(CStr("0.1").f_ToFloat(fp32::fs_SNan()).f_Get(), ==, 0.1f);

			ch8 const *pParse = "3,25;";
			fp64 Value = fg_StrToFloatParse(pParse, fp64::fs_SNan(), ";", false, ",");
			DMibExpect(Value.f_Get(), ==, 3.25);
			DMibExpect(*pParse, ==, ';');

			ch8 const *pParseLong = "1234567890.12345678901234567890;";
			DMibExpect(fg_StrToFloatParse(pParseLong, fp64::fs_SNan(), ";").f_Get(), ==, 1234567890.1234567);
			DMibExpect(*pParseLong, ==, ';');

			ch16 const *pParse16 = str_utf16("12.5e1");
			DMibExpect(fg_StrToFloatParse(pParse16, fp64::fs_SNan()).f_Get(), ==, 125.0);

			fp64 Strict = fp64::fs_SNan();
			ch8 const *pStrict = "-1.5e3";
			DMibExpect(fg_StrDecimalToFloat(pStrict, pStrict + 6, Strict), ==, true);
			DMibExpect(Strict.f_Get(), ==, -1500.0);
			for (ch8 const *pInvalid : {"", "-", ".", "e5", "1e", "1e+", "1.5x", "1..5", " 1"})
			{
				DMibTestPath(pInvalid);
				fp64 Invalid = fp64(7.0);
				DMibExpect(fg_StrDecimalToFloat(pInvalid, pInvalid + NStr::fg_StrLen(pInvalid), Invalid), ==, false);
				DMibExpect(Invalid.f_Get(), ==, 7.0);
			}
		};

		DMibTestSuite(fg_SweepSuite("Exact Range"))
		{
			DMibTestCategory("Exponent Saturation")
			{
				DMibExpect(fg_OurParse<fp512>("1e2000000000000000000").f_IsInfinity(), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<fp512>("1e-2000000000000000000"), fp512::fs_Zero()), ==, true);
				DMibExpect(CStr("1e2000000000000000000").f_ToFloatExact(fp512::fs_SNan()).f_IsInfinity(), ==, true);
				DMibExpect(fg_SameBits(CStr("1e-2000000000000000000").f_ToFloatExact(fp512::fs_SNan()), fp512::fs_Zero()), ==, true);
			};

			DMibTestCategory("Trailing Zeros")
			{
				auto fWithZeros = [](CStr const &_Decimal, umint _nZeros)
					{
						CStr Text = _Decimal;
						for (umint iZero = 0; iZero < _nZeros; ++iZero)
							Text += "0";
						return Text;
					}
				;

				fp256 Above256 = fg_OurParse<fp256>("1.00000000000000000001");
				DMibExpect(fg_SameBits(Above256, fp256::fs_One()), ==, false);
				DMibExpect(fg_SameBits(fg_OurParse<fp256>(fWithZeros("1.00000000000000000001", 157270)), Above256), ==, true);

				fp512 Above512 = fg_OurParse<fp512>("1.00000000000000000001");
				fp512 Above512Twice = fg_OurParse<fp512>("1.00000000000000000002");
				DMibExpect(fg_SameBits(Above512, Above512Twice), ==, false);
				DMibExpect(fg_SameBits(fg_OurParse<fp512>(fWithZeros("1.00000000000000000001", 160000)), Above512), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<fp512>(fWithZeros("1.00000000000000000002", 160000)), Above512Twice), ==, true);
			};

			DMibTestCategory("Long Decimals")
			{
				// The midpoint 1 + 2^-237 rounds to 1 in fp256. Even a nonzero digit after thousands of zeros breaks the tie.
				CStrBigUnsigned PowerOfFive;
				PowerOfFive.f_Set(1);
				PowerOfFive.f_MultiplyPow5(237);
				CStr PowerOfFiveDigits = fg_BigToDecimal(PowerOfFive);

				CStr Midpoint = "1.";
				for (umint iZero = PowerOfFiveDigits.f_GetLen(); iZero < 237; ++iZero)
					Midpoint += "0";
				Midpoint += PowerOfFiveDigits;

				CStr AboveMidpoint = Midpoint;
				for (umint iZero = 237; iZero < 160000; ++iZero)
					AboveMidpoint += "0";
				AboveMidpoint += "1";

				fp256 Next = fg_StrFloatFromBits<fp256>(false, (int64(1) << 18) - 1, fp256::CUnsignedInteger(1));
				DMibExpect(fg_SameBits(fg_OurParse<fp256>(Midpoint), fp256::fs_One()), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<fp256>(AboveMidpoint), Next), ==, true);

				// The midpoint between the second and third positive fp64 subnormals is 5 * 2^-1075, or 5^1076 * 10^-1075. Its 753 significant
				// digits fill the prefix at this magnitude. Any nonzero suffix breaks the tie.
				CStrBigUnsigned SubnormalPowerOfFive;
				SubnormalPowerOfFive.f_Set(1);
				SubnormalPowerOfFive.f_MultiplyPow5(1076);
				CStr SubnormalDigits = fg_BigToDecimal(SubnormalPowerOfFive);
				DMibExpect(SubnormalDigits.f_GetLen(), ==, aint(753));

				CStr SubnormalMidpoint = "0.";
				for (aint iZero = SubnormalDigits.f_GetLen(); iZero < 1075; ++iZero)
					SubnormalMidpoint += "0";
				SubnormalMidpoint += SubnormalDigits;

				CStr BelowSubnormalMidpoint = SubnormalMidpoint.f_Left(umint(SubnormalMidpoint.f_GetLen() - 1)) + "49999";
				CStr AboveSubnormalMidpoint = SubnormalMidpoint;
				for (umint iZero = 0; iZero < 1000; ++iZero)
					AboveSubnormalMidpoint += "0";
				AboveSubnormalMidpoint += "1";

				DMibExpect(NMib::fg_BitCast<uint64>(fg_OurParse<fp64>(SubnormalMidpoint).f_Get()), ==, uint64(2));
				DMibExpect(NMib::fg_BitCast<uint64>(fg_OurParse<fp64>(BelowSubnormalMidpoint).f_Get()), ==, uint64(2));
				DMibExpect(NMib::fg_BitCast<uint64>(fg_OurParse<fp64>(AboveSubnormalMidpoint).f_Get()), ==, uint64(3));
			};

			DMibTestCategory("Digits That Can't Matter")
			{
				// The scan must consume the entire input, but the integer used for conversion should stop growing once further digits can only
				// break a tie.
				auto fRepeat = [](CStr const &_Start, ch8 _Digit, umint _nDigits, CStr const &_End)
					{
						CStr Text;
						ch8 *pText = Text.f_GetStr(_Start.f_GetLen() + _nDigits + _End.f_GetLen());
						NMemory::fg_MemCopy(pText, _Start.f_GetStr(), _Start.f_GetLen());
						for (umint iDigit = 0; iDigit < _nDigits; ++iDigit)
							pText[_Start.f_GetLen() + iDigit] = _Digit;
						NMemory::fg_MemCopy(pText + _Start.f_GetLen() + _nDigits, _End.f_GetStr(), _End.f_GetLen());
						Text.f_SetStrLen(_Start.f_GetLen() + _nDigits + _End.f_GetLen());
						return Text;
					}
				;

				constexpr umint c_nLongDigits = 2000000;
				CStr NearOne = fRepeat("1.", '2', c_nLongDigits, "");
				CStr BeyondExact = fRepeat("1.", '2', c_nLongDigits, "e200000");
				CStr Small = fRepeat("1.", '2', c_nLongDigits, "e-1000");
				CStr Overflow = fRepeat("", '9', c_nLongDigits, "e9999999999999999999");
				CStr Underflow = fRepeat("0.", '0', c_nLongDigits, "1e-9999999999999999999");

				NTime::CStopwatch Stopwatch(true);
				fp512 NearOneValue = fg_OurParse<fp512>(NearOne);
				fp512 BeyondExactValue = fg_OurParse<fp512>(BeyondExact);
				fp512 SmallValue = fg_OurParse<fp512>(Small);
				fp512 OverflowValue = fg_OurParse<fp512>(Overflow);
				fp512 UnderflowValue = fg_OurParse<fp512>(Underflow);
				fp64 NearOne64 = fg_OurParse<fp64>(NearOne);
				fp64 Seconds = Stopwatch.f_GetTime();

				DMibExpect(Seconds < 1.0, ==, true);
				DMibExpect(fg_SameBits(NearOneValue, fg_OurParse<fp512>(fRepeat("1.", '2', 1000, ""))), ==, true);
				DMibExpect(fg_SameBits(BeyondExactValue, fg_OurParse<fp512>(fRepeat("1.", '2', 1000, "e200000"))), ==, true);
				DMibExpect(fg_SameBits(SmallValue, fg_OurParse<fp512>(fRepeat("1.", '2', 1000, "e-1000"))), ==, true);
				DMibExpect(OverflowValue.f_IsInfinity(), ==, true);
				DMibExpect(fg_SameBits(UnderflowValue, fp512::fs_Zero()), ==, true);
				DMibExpect(NearOne64.f_Get(), ==, 1.2222222222222223);
			};

			DMibTestCategory("Beyond The Exact Range")
			{
				// These inputs agree through the first 19 significant digits, so even the approximate conversion needs a longer prefix.
				for (CStr Exponent : {"e160000", "e200000", "e-200000", "e1000000000000", "e-1000000000000"})
				{
					DMibTestPath(Exponent);
					fp512 Above = fg_OurParse<fp512>("1.00000000000000000001" + Exponent);
					fp512 AboveTwice = fg_OurParse<fp512>("1.00000000000000000002" + Exponent);
					DMibExpect(fg_SameBits(Above, AboveTwice), ==, false);
					DMibExpect(Above < AboveTwice, ==, true);
					DMibExpect(fg_SameBits(fg_OurParse<fp512>("100000000000000000001" + Exponent), fg_OurParse<fp512>("100000000000000000002" + Exponent)), ==, false);

					ufp512 UnsignedAbove = fg_OurParse<ufp512>("1.00000000000000000001" + Exponent);
					ufp512 UnsignedAboveTwice = fg_OurParse<ufp512>("1.00000000000000000002" + Exponent);
					DMibExpect(UnsignedAbove < UnsignedAboveTwice, ==, true);
				}

				DMibExpect(fg_OurParse<ufp512>("1e-200000") < ufp512::fs_One(), ==, true);
				DMibExpect(fg_OurParse<ufp512>("1e-200000") > ufp512::fs_Zero(), ==, true);
				DMibExpect(fg_OurParse<ufp512>("1e200000") > ufp512::fs_One(), ==, true);
				DMibExpect(fg_OurParse<ufp512>("1e200000").f_IsInfinity(), ==, false);

				fp512 SmallestSubnormal = fg_StrFloatFromBits<fp512>(false, 0, fp512::CUnsignedInteger(1));
				DMibExpect(fg_SameBits(fg_OurParse<fp512>("3e-1388255822130839418"), SmallestSubnormal), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<fp512>("1e-1388255822130839418"), fp512::fs_Zero()), ==, true);
				DMibExpect(fg_OurParse<fp512>("1.00000000000000000001e-1388255822130839400") > fp512::fs_Zero(), ==, true);
				DMibExpect(fg_OurParse<fp512>("1e1388255822130839283").f_IsInfinity(), ==, false);
				DMibExpect(fg_OurParse<fp512>("2e1388255822130839283").f_IsInfinity(), ==, true);

				// These values overflow but lie within the margin of the initial range estimate.
				for (CStr Text : {"1e1388255822130839284", "1e1388255822130843000"})
				{
					DMibTestPath(Text);
					DMibExpect(fg_OurParse<fp512>(Text).f_IsInfinity(), ==, true);
					DMibExpect(Text.f_ToFloatExact(fp512::fs_SNan()).f_IsInfinity(), ==, true);
				}
			};

			DMibTestCategory("Round Trip Digits")
			{
				constexpr int64 c_Bias = (int64(1) << (fp512::mc_ExponentBits - 1)) - 1;
				for (int64 Exponent2 : {int64(-524288), int64(-524000), int64(-523000), int64(523000), int64(524288)})
				{
					DMibTestPath("{}"_f << Exponent2);
					for (uint64 Mantissa : {uint64(0), uint64(1), uint64(0x123456789ABCDEF)})
					{
						DMibTestPath("{}"_f << Mantissa);
						fp512 Value = fg_StrFloatFromBits<fp512>(false, c_Bias + Exponent2, fp512::CUnsignedInteger(Mantissa));
						CStr Text = CStr::CFormat("{ffe,fdr}") << Value;
						DMibExpect(fg_SameBits(fg_OurParse<fp512>(Text), Value), ==, true);
						DMibExpect(fg_SameBits(Text.f_ToFloatExact(fp512::fs_SNan()), Value), ==, true);
					}
				}
			};
		};

		DMibTestSuite("Custom Layouts")
		{
			DMibTestCategory("Native Layout")
			{
				// These custom types trade one exponent bit of fp32 for an extra mantissa bit.
				using CNarrowExponentNative = NNumeric::TCFloat<1, 7, 24, 0, pfp32, false>;
				using CNarrowExponent = NNumeric::TCFloat<1, 7, 24, 0>;

				static_assert(gc_bStrFloatHasNativeLayout<fp32> && gc_bStrFloatHasNativeLayout<fp64>);
				static_assert(!gc_bStrFloatHasNativeLayout<CNarrowExponentNative> && !gc_bStrFloatHasNativeLayout<CNarrowExponent>);
#ifdef DMibPCanDo_fp80
				static_assert(gc_bStrFloatHasNativeLayout<fp80>);
#endif

				for (CStr Text : {"1", "1.5", "0.1", "123456", "-2.75e-3"})
				{
					DMibTestPath(Text);
					CNarrowExponentNative Native = fg_OurParse<CNarrowExponentNative>(Text);
					CNarrowExponent Emulated = fg_OurParse<CNarrowExponent>(Text);
					DMibExpect(Native.f_GetSignBits(), ==, Emulated.f_GetSignBits());
					DMibExpect(Native.f_GetExponentBits(), ==, Emulated.f_GetExponentBits());
					DMibExpect(Native.f_GetMantissaBits(), ==, Emulated.f_GetMantissaBits());
				}

				CNarrowExponentNative One = fg_OurParse<CNarrowExponentNative>("1");
				DMibExpect(One.f_GetExponentBits(), ==, CNarrowExponentNative::CInteger(63));
				DMibExpect(One.f_GetMantissaBits(), ==, CNarrowExponentNative::CInteger(0));

				// The unsigned layout has the same precision and exponent range as fp64 and has no sign bit.
				using CUnsignedNative = NNumeric::TCFloat<0, 11, 52, 0, pfp64, false>;
				using CUnsignedEmulated = NNumeric::TCFloat<0, 11, 52, 0>;
				static_assert(!gc_bStrFloatHasNativeLayout<CUnsignedNative>);

				for (CStr Text : {"1", "1.5", "0.1", "123456", "2.75e-3"})
				{
					DMibTestPath("Unsigned {}"_f << Text);
					CUnsignedNative Native = fg_OurParse<CUnsignedNative>(Text);
					CUnsignedEmulated Emulated = fg_OurParse<CUnsignedEmulated>(Text);
					DMibExpect(Native.f_GetExponentBits(), ==, Emulated.f_GetExponentBits());
					DMibExpect(Native.f_GetMantissaBits(), ==, Emulated.f_GetMantissaBits());
				}

				CUnsignedNative UnsignedOne = fg_OurParse<CUnsignedNative>("1");
				DMibExpect(UnsignedOne.f_GetExponentBits(), ==, CUnsignedNative::CInteger(1023));
				DMibExpect(UnsignedOne.f_GetMantissaBits(), ==, CUnsignedNative::CInteger(0));
			};

			DMibTestCategory("Wide Exponent")
			{
				// The bias of this field exceeds the bias used during conversion.
				using CWideExponent = NNumeric::TCFloat<1, 64, 63, 0>;
				using CUnsignedInteger = CWideExponent::CUnsignedInteger;

				CUnsignedInteger Bias = (CUnsignedInteger(1) << 63) - CUnsignedInteger(1);
				CWideExponent OneAndHalf = fg_OurParse<CWideExponent>("1.5");
				DMibExpect(CUnsignedInteger(OneAndHalf.f_GetExponentBits()) == Bias, ==, true);
				DMibExpect(CUnsignedInteger(OneAndHalf.f_GetMantissaBits()) == CUnsignedInteger(1) << 62, ==, true);
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr}") << OneAndHalf), ==, "1.5");
				DMibExpect(CStr(CStr::CFormat("{}") << OneAndHalf), ==, CStr(CStr::CFormat("{}") << fp64(1.5)));

				for (CStr Text : {"1e100", "-3e-200", "0.1"})
				{
					DMibTestPath(Text);
					CWideExponent Value = fg_OurParse<CWideExponent>(Text);
					CStr Shortest = CStr::CFormat("{ffe,fdr}") << Value;
					DMibExpect(fg_SameBits(fg_OurParse<CWideExponent>(Shortest), Value), ==, true);
				}

				CWideExponent Largest = fg_OurParse<CWideExponent>("1e1388255822130839283");
				DMibExpect(Largest.f_IsInfinity(), ==, false);
				DMibExpect(CUnsignedInteger(Largest.f_GetExponentBits()) == Bias + CUnsignedInteger((uint64(1) << 62) - 1), ==, true);
				DMibExpect(fg_OurParse<CWideExponent>("2e1388255822130839283").f_IsInfinity(), ==, true);
				DMibExpect(fg_OurParse<CWideExponent>("-1e2000000000000000000").f_IsInfinity(), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<CWideExponent>("1e-2000000000000000000"), CWideExponent::fs_Zero()), ==, true);
			};

			DMibTestCategory("Ten Byte Storage")
			{
				// The 74-bit mantissa extends into the final partial group of 32 bits.
				using CTenBytes = NNumeric::TCFloat<1, 5, 74, 0>;
				static_assert(sizeof(CTenBytes::CUnsignedInteger) == 10);

				CTenBytes OneAndHalf = fg_OurParse<CTenBytes>("1.5");
				DMibExpect(CStr(CStr::CFormat("{}") << OneAndHalf), ==, "1.5");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr}") << OneAndHalf), ==, "1.5");

				CTenBytes Third = fg_OurParse<CTenBytes>("0.3333333333333333333333");
				CStr Shortest = CStr::CFormat("{ffe,fdr}") << Third;
				DMibExpect(fg_SameBits(fg_OurParse<CTenBytes>(Shortest), Third), ==, true);
			};
		};

		DMibTestSuite(fg_SweepSuite("Fast Shortest Digits"))
		{
			fg_CheckFastShortestFormat<fp8>("fp8", 0);
			fg_CheckFastShortestFormat<ufp8>("ufp8", 0);
			fg_CheckFastShortestFormat<fp16>("fp16", 0);
			fg_CheckFastShortestFormat<ufp16>("ufp16", 0);
			fg_CheckFastShortestFormat<CIEEEFloat16Emu>("fp16 emulated", 0);
			fg_CheckFastShortestFormat<fp32>("fp32", 100000);
			fg_CheckFastShortestFormat<ufp32>("ufp32", 20000);
			fg_CheckFastShortestFormat<fp64>("fp64", 100000);
			fg_CheckFastShortestFormat<ufp64>("ufp64", 20000);

			DMibExpect(gc_StrFloatShortestTraits<fp80>.m_bApplies, ==, false);
			DMibExpect(gc_StrFloatShortestTraits<fp128>.m_bApplies, ==, false);
		};

		DMibTestSuite("Shortest Digit Limit")
		{
			fp64 Value = 1.25;
			CStrBigUnsigned Significand;
			CStrFloatValue FloatValue;
			fg_StrFloatValue(Value, &Significand, FloatValue);
			TCBinaryValue<fp64> Binary(Value);

			for (umint MaxDigits : {umint(2), umint(3)})
			{
				DMibTestPath("{}"_f << MaxDigits);
				bool bFits = MaxDigits >= 3;

				auto fCheck = [&](CStr const &_Path, bool _bResult, ch8 const *_pDigits, CStrFloatDecimalDigits const &_Info)
					{
						DMibTestPath(_Path);
						DMibExpect(_bResult, ==, bFits);
						DMibExpect(_pDigits[MaxDigits], ==, ch8('x'));
						if (bFits)
						{
							DMibExpect(CStr(_pDigits, _Info.m_nDigits), ==, "125");
							DMibExpect(_Info.m_Exponent10, ==, int64(0));
						}
					}
				;

				ch8 Digits[8] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
				CStrFloatDecimalDigits Info;
				bool bResult = fg_StrFloatShortestDigits(FloatValue, gc_StrFloatShortestTraits<fp64>, MaxDigits, Digits, Info);
				fCheck("Fast", bResult, Digits, Info);

				ch8 ExactDigits[8] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
				bResult = fg_StrBigShortestDigits(Binary.m_Significand, Binary.m_Exponent2, false, ExactDigits, MaxDigits, Info);
				fCheck("Exact", bResult, ExactDigits, Info);

				ch8 ApproximateDigits[8] = {'x', 'x', 'x', 'x', 'x', 'x', 'x', 'x'};
				bResult = fg_StrBigShortestDigitsApproximate(Binary.m_Significand, Binary.m_Exponent2, false, ApproximateDigits, MaxDigits, Info, gc_StrFloatApproximateExtraBits, nullptr);
				fCheck("Approximate", bResult, ApproximateDigits, Info);
			}

			// Discard trailing zeros before applying the buffer limit. The value 1 fits in a single character.
			CStrBigUnsigned One;
			One.f_Set(1);
			ch8 PowerDigits[2] = {'x', 'x'};
			CStrFloatDecimalDigits PowerInfo;
			DMibExpect(fg_StrBigShortestDigitsApproximate(One, 0, false, PowerDigits, 1, PowerInfo, gc_StrFloatApproximateExtraBits, nullptr), ==, true);
			DMibExpect(CStr(PowerDigits, PowerInfo.m_nDigits), ==, "1");
			DMibExpect(PowerInfo.m_Exponent10, ==, int64(0));
			DMibExpect(PowerDigits[1], ==, ch8('x'));
		};

		DMibTestSuite("Shortest Digit Constants")
		{
			DMibExpect(fg_CheckLogarithms(5000), ==, "");
			DMibExpect(fg_CheckPowersOfTen128(), ==, "");

			umint nWrongInverses = 0;
			uint64 Power = 1;
			for (umint iPower = 0; iPower < CStrPowersOfFiveInverse64::mc_nPowers; ++iPower)
			{
				if (Power * gc_StrPowersOfFiveInverse64.m_Inverses[iPower] != 1 || gc_StrPowersOfFiveInverse64.m_MaxQuotients[iPower] != ~uint64(0) / Power)
					++nWrongInverses;
				Power *= 5;
			}
			DMibExpect(nWrongInverses, ==, umint(0));
		};

		DMibTestSuite("Parse Paths")
		{
			for
			(
				ch8 const *pText :
				{
					"0"
					, "1"
					, "12345678"
					, "123456789"
					, "1234567890123456789"
					, "12345678901234567890"
					, "0.000000000000000000001"
					, "00000000000000000000001.5"
					, "1234567890123456789012345678901234567890"
					, "0.1234567890123456789012345"
					, "1.e5"
					, ".5"
					, "-0.0e-0"
					, "99999999999999999999e-20"
					, "1e-400"
					, "1e400"
				}
			)
			{
				DMibTestPath(pText);
				DMibExpect(fg_CheckParsePaths<fp64>(pText), ==, "");
				DMibExpect(fg_CheckParsePaths<fp32>(pText), ==, "");
			}

			DMibExpect(fg_CheckParsePathsRandom<fp64>(20000, 340), ==, "");
			DMibExpect(fg_CheckParsePathsRandom<fp32>(20000, 50), ==, "");
			DMibExpect(fg_CheckParsePathsRandom<fp16>(5000, 10), ==, "");
		};

		DMibTestSuite("Big Integer")
		{
			auto fCheck = [](auto _Big, CStr const &_Name)
				{
					DMibTestPath(_Name);
					using CBig = decltype(_Big);

					CBig PowerOfTwo;
					PowerOfTwo.f_Set(1);
					PowerOfTwo.f_ShiftLeft(200);
					DMibExpect(fg_BigToDecimal(PowerOfTwo), ==, "1606938044258990275541962092341162602522202993782792835301376");

					CBig PowerOfFive;
					PowerOfFive.f_Set(1);
					PowerOfFive.f_MultiplyPow5(100);
					DMibExpect(fg_BigToDecimal(PowerOfFive), ==, "7888609052210118054117285652827862296732064351090230047702789306640625");

					CBig Sum;
					Sum.f_Set(7);
					Sum.f_MultiplyPow10(50);
					Sum.f_Add(typename CBig::CLimb(3));
					DMibExpect(fg_BigToDecimal(Sum), ==, "700000000000000000000000000000000000000000000000003");

					CBig Divisor;
					Divisor.f_Set(7);
					Divisor.f_MultiplyPow10(49);
					DMibExpect(Sum.f_DivideSmallQuotient(Divisor), ==, uint32(10));
					DMibExpect(fg_BigToDecimal(Sum), ==, "3");

					CBig Shifted = PowerOfFive;
					Shifted.f_ShiftRight(100);
					Shifted.f_ShiftLeft(100);
					CBig Difference = PowerOfFive;
					Difference.f_SubtractShifted(Shifted, 0);
					DMibExpect(Difference.f_HasBitsBelow(100), ==, true);
					DMibExpect(Difference.f_GetBitLength() <= 100, ==, true);
					DMibExpect(CBig::fs_CompareShifted(PowerOfTwo, PowerOfTwo, 1), ==, aint(-1));
					DMibExpect(CBig::fs_CompareSum(PowerOfTwo, PowerOfTwo, PowerOfTwo), ==, aint(1));
				}
			;

			fCheck(CStrBigUnsigned32(), "32 bit limbs");
			fCheck(CStrBigUnsigned(), "Native limbs");

			{
				// The high 16 bits occupy a partial 32-bit group.
				DMibTestPath("10 byte integer");
				uint80 TenBytes = (uint80(0xABCD) << 64) | uint80(0x0123456789ABCDEF);
				CStrBigUnsigned Big;
				fg_StrBigFromInteger(TenBytes, Big);
				DMibExpect(fg_BigToDecimal(Big), ==, "811306333091349006110191");
				DMibExpect(fg_StrBigToInteger<uint80>(Big) == TenBytes, ==, true);
			}

			CRandom Random;
			for (umint iProduct = 0; iProduct < 10000; ++iProduct)
			{
				uint64 Left = Random.f_Next();
				uint64 Right = Random.f_Next();
				CStrProduct128 Pieces = fg_StrMultiply128Pieces(Left, Right);
				CStrProduct128 Native = fg_StrMultiply128(Left, Right);
				if (Pieces.m_Low != Native.m_Low || Pieces.m_High != Native.m_High)
				{
					DMibExpect(Pieces.m_High, ==, Native.m_High);
					DMibExpect(Pieces.m_Low, ==, Native.m_Low);
					break;
				}
			}
			CStrProduct128 MaxProduct = fg_StrMultiply128Pieces(~uint64(0), ~uint64(0));
			DMibExpect(MaxProduct.m_High, ==, uint64(0xfffffffffffffffe));
			DMibExpect(MaxProduct.m_Low, ==, uint64(1));
		};

		DMibTestSuite(fg_SweepSuite("Approximate Conversion"))
		{
			// Use the approximate conversion where the exact result is affordable. Compare the native limbs with explicit 32-bit limbs.
			// The native implementation uses 64-bit limbs where DMibPCanDo_uint128 is defined.
			auto fCheck = [](CStrFloatFormatTraits const &_Format, CStr const &_Name, umint _nDecimals, umint _MaxDigits, int64 _MinExponent, int64 _MaxExponent)
				{
					DMibTestPath(_Name);
					CRandom Random;
					CStr FirstDifference;
					umint nDifferences = 0;
					for (umint iDecimal = 0; iDecimal < _nDecimals; ++iDecimal)
					{
						CDecimal Decimal = fg_RandomDecimal(Random, _MaxDigits, _MinExponent, _MaxExponent);
						CStr Digits = Decimal.m_Digits;
						while (Digits.f_GetLen() > 1 && Digits.f_GetStr()[0] == '0')
							Digits = Digits.f_Extract(1);

						TCStrFloatBits<CStrBigUnsigned> Exact;
						TCStrFloatBits<CStrBigUnsigned> Approximate;
						TCStrFloatBits<CStrBigUnsigned32> Approximate32;
						fg_StrBigDecimalToFloat(_Format, fg_TempCopy(Decimal.m_Value), false, int64(Digits.f_GetLen()), Decimal.m_Exponent, Exact);
						fg_StrBigDecimalToFloatApproximate(_Format, fg_TempCopy(Decimal.m_Value), false, Decimal.m_Exponent, Approximate);
						fg_StrBigDecimalToFloatApproximate(_Format, fg_BigFromDecimal<CStrBigUnsigned32>(Digits), false, Decimal.m_Exponent, Approximate32);

						if
						(
							Exact.m_Exponent == Approximate.m_Exponent
							&& CStrBigUnsigned::fs_Compare(Exact.m_Mantissa, Approximate.m_Mantissa) == 0
							&& Approximate32.m_Exponent == Approximate.m_Exponent
							&& fg_BigToDecimal(Approximate32.m_Mantissa) == fg_BigToDecimal(Approximate.m_Mantissa)
						)
						{
							continue;
						}

						if (!nDifferences)
							FirstDifference = fg_DecimalText(Decimal);
						++nDifferences;
					}
					DMibExpect(FirstDifference, ==, "");
					DMibExpect(nDifferences, ==, umint(0));
				}
			;

			fCheck(gc_StrFloatFormatTraits<fp64>, "fp64", 20000, 40, -360, 330);
			fCheck(gc_StrFloatFormatTraits<fp32>, "fp32", 5000, 20, -60, 50);
			fCheck(gc_StrFloatFormatTraits<fp512>, "fp512", 2000, 160, -3000, 3000);
			fCheck(gc_StrFloatFormatTraits<fp512>, "fp512 near the exact limit", 20, 160, -157000, 157000);
			fCheck(gc_StrFloatFormatTraits<fp256>, "fp256 subnormals", 50, 80, -79010, -78900);
		};

		DMibTestSuite("Approximate Shortest Digits")
		{
			fp_CheckApproximateShortest<fp64>("fp64", 2000, 1022, 0);
			fp_CheckApproximateShortest<fp512>("fp512", 100, 3000, 2);

			DMibTestCategory("Few Significant Bits")
			{
				// With very few significant bits, the interval can include a power of ten and a closer one-digit decimal below it. The second
				// positive fp512 subnormal is one example.
				CStr FirstFailure;
				umint nFailures = 0;
				umint nDecided = 0;
				for (int64 Exponent2 = -1100; Exponent2 <= 1100; ++Exponent2)
				{
					for (uint64 SmallSignificand : {uint64(1), uint64(2), uint64(3)})
					{
						CStrBigUnsigned Significand;
						Significand.f_Set(SmallSignificand);

						ch8 Digits[2000];
						CStrFloatDecimalDigits Info;
						if (!fg_StrBigShortestDigits(Significand, Exponent2, false, Digits, 2000, Info))
						{
							if (!nFailures++)
								FirstFailure = "The exact conversion produced no digits for {} * 2^{}."_f << SmallSignificand << Exponent2;
							continue;
						}
						CStr Exact = "digits {} (first-digit exponent {})"_f << CStr(Digits, Info.m_nDigits) << Info.m_Exponent10;

						bool bDecided = false;
						CStr Approximate = fg_ApproximateShortest(Significand, Exponent2, false, gc_StrFloatApproximateExtraBits, bDecided);
						if (!bDecided)
							continue;

						++nDecided;
						if (Approximate != Exact && !nFailures++)
							FirstFailure = "For {} * 2^{}, the approximation gave {}. Expected {}."_f << SmallSignificand << Exponent2 << Approximate << Exact;
					}
				}

				DMibExpect(FirstFailure, ==, "");
				DMibExpect(nFailures, ==, umint(0));
				DMibExpect(nDecided > 6000, ==, true);

				fp512 SecondSubnormal = fg_StrFloatFromBits<fp512>(false, 0, fp512::CUnsignedInteger(2));
				DMibExpect(CStr(CStr::CFormat("{ffe,fdr}") << SecondSubnormal), ==, "9e-1388255822130839418");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr}") << SecondSubnormal), ==, "9e-1388255822130839418");
				DMibExpect(fg_SameBits(fg_OurParse<fp512>("9e-1388255822130839418"), SecondSubnormal), ==, true);
			};
		};

		DMibTestSuite(fg_SweepSuite("Beyond The Exact Range"))
		{
			fp_CheckBeyondExactRange<fp512>("fp512", true, 10, 1);
			fp_CheckBeyondExactRange<fp4096>("fp4096", false, 4, 0);
		};

		DMibTestSuite(NTest::CTestCategory("Many Values Beyond The Exact Range") << NTest::CTestGroup("Expensive"))
		{
			fp_CheckApproximateShortest<fp512>("fp512 within the exact range", 1000, 3000, 20);
			fp_CheckBeyondExactRange<fp512>("fp512", false, 500, 20);
			fp_CheckBeyondExactRange<fp1024>("fp1024", true, 50, 4);
			fp_CheckBeyondExactRange<fp4096>("fp4096", true, 30, 2);
		};

		DMibTestSuite("Limb Sizes")
		{
			CRandom Random;
			umint nDifferences = 0;
			for (umint iValue = 0; iValue < 20000; ++iValue)
			{
				fp64 Value = fg_RandomValue<fp64>(Random, 1022);
				TCBinaryValue<fp64> Binary(Value);

				CStrBigUnsigned32 Significand32 = fg_BigFromDecimal<CStrBigUnsigned32>(fg_BigToDecimal(Binary.m_Significand));

				bool bLowerGapHalf = Value.f_GetMantissaBits() == 0 && Value.f_GetExponentBits() > 1;
				ch8 Digits[32];
				ch8 Digits32[32];
				CStrFloatDecimalDigits Info;
				CStrFloatDecimalDigits Info32;
				fg_StrBigShortestDigits(Binary.m_Significand, Binary.m_Exponent2, bLowerGapHalf, Digits, 32, Info);
				fg_StrBigShortestDigits(Significand32, Binary.m_Exponent2, bLowerGapHalf, Digits32, 32, Info32);
				if (Info.m_nDigits != Info32.m_nDigits || Info.m_Exponent10 != Info32.m_Exponent10 || CStr(Digits, Info.m_nDigits) != CStr(Digits32, Info32.m_nDigits))
					++nDifferences;

				CDecimal Decimal = fg_RandomDecimal(Random, 30, -340, 310);
				TCStrFloatBits<CStrBigUnsigned> Bits;
				TCStrFloatBits<CStrBigUnsigned32> Bits32;
				CStr DecimalDigits = Decimal.m_Digits;
				while (DecimalDigits.f_GetLen() > 1 && DecimalDigits.f_GetStr()[0] == '0')
					DecimalDigits = DecimalDigits.f_Extract(1);
				fg_StrBigDecimalToFloat(gc_StrFloatFormatTraits<fp64>, fg_BigFromDecimal<CStrBigUnsigned>(DecimalDigits), false, int64(DecimalDigits.f_GetLen()), Decimal.m_Exponent, Bits);
				fg_StrBigDecimalToFloat
					(
						gc_StrFloatFormatTraits<fp64>
						, fg_BigFromDecimal<CStrBigUnsigned32>(DecimalDigits)
						, false
						, int64(DecimalDigits.f_GetLen())
						, Decimal.m_Exponent
						, Bits32
					)
				;
				if (Bits.m_Exponent != Bits32.m_Exponent || fg_BigToDecimal(Bits.m_Mantissa) != fg_BigToDecimal(Bits32.m_Mantissa))
					++nDifferences;
			}
			DMibExpect(nDifferences, ==, umint(0));
		};

		DMibTestSuite("Small Formats")
		{
			fp_CheckFormat<fp8>("fp8", 0, 0, 0, 20000, 6);
			fp_CheckFormat<fp16>("fp16", 0, 0, 0, 50000, 12);
		};

		DMibTestSuite("fp32")
		{
			fp_CheckFormat<fp32>("fp32", 5000, 200000, 126, 5000, 25);
		};

		DMibTestSuite("fp64")
		{
			fp_CheckFormat<fp64>("fp64", 5000, 200000, 1022, 5000, 40);
		};

		DMibTestSuite(NTest::CTestCategory("Many Values") << NTest::CTestGroup("Expensive"))
		{
			fp_CheckFormat<fp32>("fp32", 200000, 1000000, 126, 200000, 25);
			fp_CheckFormat<fp64>("fp64", 200000, 1000000, 1022, 200000, 40);
		};

		DMibTestSuite("Rounded Digits")
		{
			fp_CheckRounding<fp8>("fp8", 0, 0, 10, 0);
			fp_CheckRounding<ufp8>("ufp8", 0, 0, 10, 0);
			fp_CheckRounding<fp16>("fp16", 300, 15, 2, 5);
			fp_CheckRounding<fp32>("fp32", 100, 126, 2, 10);
			fp_CheckRounding<fp64>("fp64", 100, 1022, 2, 25);
			fp_CheckRounding<fp80>("fp80", 4, 3000, 1, 3);
			fp_CheckRounding<fp128>("fp128", 4, 3000, 1, 3);
			fp_CheckRounding<fp256>("fp256", 2, 3000, 1, 1);
		};

		DMibTestSuite(NTest::CTestCategory("Many Rounded Digits") << NTest::CTestGroup("Expensive"))
		{
			fp_CheckRounding<fp16>("fp16", 0, 0, 4, 0);
			fp_CheckRounding<ufp16>("ufp16", 0, 0, 2, 0);
			fp_CheckRounding<fp32>("fp32", 20000, 126, 10, 400);
			fp_CheckRounding<fp64>("fp64", 20000, 1022, 10, 400);
			fp_CheckRounding<fp80>("fp80", 2000, 16382, 5, 400);
			fp_CheckRounding<fp128>("fp128", 2000, 16382, 5, 400);
			fp_CheckRounding<fp512>("fp512", 50, 20000, 3, 50);
		};

		DMibTestSuite(fg_SweepSuite("Large Formats"))
		{
			fp_CheckFormat<ufp64>("ufp64", 1000, 20000, 1022, 1000, 40);
			fp_CheckFormat<fp80>("fp80", 100, 2000, 16382, 200, 50);
			fp_CheckFormat<fp128>("fp128", 100, 2000, 16382, 200, 60);
			fp_CheckFormat<fp256>("fp256", 20, 200, 20000, 50, 100);
			fp_CheckFormat<fp512>("fp512", 10, 50, 3000, 20, 200);
			fp_CheckFormat<fp1024>("fp1024", 5, 20, 3000, 10, 400);
			fp_CheckFormat<fp2048>("fp2048", 3, 10, 3000, 5, 700);
			fp_CheckFormat<fp4096>("fp4096", 2, 5, 3000, 3, 1300);
		};
	}

	DMibTestRegister(CFloatConversion_Tests, Malterlib::String::FloatConversion);
}
