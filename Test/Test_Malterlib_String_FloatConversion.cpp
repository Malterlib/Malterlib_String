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

// The conversions are checked with exact integer arithmetic: a parsed value must be the nearest to the decimal, with ties to even.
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

	struct CFloatConversion_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();

	private:
		template <typename tf_CFloat>
		void fp_CheckFormat(CStr const &_Name, umint _nExactValues, int64 _MaxExponentOffset, umint _nDecimals, umint _MaxDecimalDigits);
	};

	// Random values with exponents up to _MaxExponentOffset from one, or every value when _nExactValues is 0, and the edges of the range: their
	// exact decimals and the midpoints and the decimals just around them, parsed and checked exactly, and random decimals that parse to their
	// nearest value.
	template <typename tf_CFloat>
	void CFloatConversion_Tests::fp_CheckFormat(CStr const &_Name, umint _nExactValues, int64 _MaxExponentOffset, umint _nDecimals, umint _MaxDecimalDigits)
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

	void CFloatConversion_Tests::f_DoTests()
	{
		DMibTestSuite("Fixed Values")
		{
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

				CWideExponent Largest = fg_OurParse<CWideExponent>("1e1388255822130839283");
				DMibExpect(Largest.f_IsInfinity(), ==, false);
				DMibExpect(CUnsignedInteger(Largest.f_GetExponentBits()) == Bias + CUnsignedInteger((uint64(1) << 62) - 1), ==, true);
				DMibExpect(fg_OurParse<CWideExponent>("2e1388255822130839283").f_IsInfinity(), ==, true);
				DMibExpect(fg_OurParse<CWideExponent>("-1e2000000000000000000").f_IsInfinity(), ==, true);
				DMibExpect(fg_SameBits(fg_OurParse<CWideExponent>("1e-2000000000000000000"), CWideExponent::fs_Zero()), ==, true);
			};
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

					CBig Shifted = PowerOfFive;
					Shifted.f_ShiftRight(100);
					Shifted.f_ShiftLeft(100);
					CBig Difference = PowerOfFive;
					Difference.f_SubtractShifted(Shifted, 0);
					DMibExpect(Difference.f_HasBitsBelow(100), ==, true);
					DMibExpect(Difference.f_GetBitLength() <= 100, ==, true);
					DMibExpect(CBig::fs_CompareShifted(PowerOfTwo, PowerOfTwo, 1), ==, aint(-1));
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

		DMibTestSuite("Limb Sizes")
		{
			CRandom Random;
			umint nDifferences = 0;
			for (umint iValue = 0; iValue < 20000; ++iValue)
			{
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
			fp_CheckFormat<fp8>("fp8", 0, 0, 20000, 6);
			fp_CheckFormat<fp16>("fp16", 0, 0, 50000, 12);
		};

		DMibTestSuite("fp32")
		{
			fp_CheckFormat<fp32>("fp32", 5000, 126, 5000, 25);
		};

		DMibTestSuite("fp64")
		{
			fp_CheckFormat<fp64>("fp64", 5000, 1022, 5000, 40);
		};

		DMibTestSuite(NTest::CTestCategory("Many Values") << NTest::CTestGroup("Expensive"))
		{
			fp_CheckFormat<fp32>("fp32", 200000, 126, 200000, 25);
			fp_CheckFormat<fp64>("fp64", 200000, 1022, 200000, 40);
		};

		DMibTestSuite(fg_SweepSuite("Large Formats"))
		{
			fp_CheckFormat<ufp64>("ufp64", 1000, 1022, 1000, 40);
			fp_CheckFormat<fp80>("fp80", 100, 16382, 200, 50);
			fp_CheckFormat<fp128>("fp128", 100, 16382, 200, 60);
			fp_CheckFormat<fp256>("fp256", 20, 20000, 50, 100);
			fp_CheckFormat<fp512>("fp512", 10, 3000, 20, 200);
			fp_CheckFormat<fp1024>("fp1024", 5, 3000, 10, 400);
			fp_CheckFormat<fp2048>("fp2048", 3, 3000, 5, 700);
			fp_CheckFormat<fp4096>("fp4096", 2, 3000, 3, 1300);
		};
	}

	DMibTestRegister(CFloatConversion_Tests, Malterlib::String::FloatConversion);
}
