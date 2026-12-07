// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Numeric/fp16>
#include <Mib/Numeric/fp80>
#include <Mib/Numeric/fp128>
#include <Mib/Numeric/fp256>
#include <Mib/Numeric/fp512>

static_assert(NMib::NStr::cHasFormatClass<fp32, NMib::NStr::EStrTypeClassFloat>);
static_assert(!NMib::NStr::cHasFormatClass<fp32, NMib::NStr::EStrTypeClassInteger>);
static_assert(!NMib::NStr::cHasFormatClass<fp32, NMib::NStr::EStrTypeClassString>);
static_assert(!NMib::NStr::cHasFormatClass<fp32, NMib::NStr::EStrTypeClassOther>);

namespace
{
	template <typename tf_CTest>
	auto fg_TestValue(tf_CTest _Test) -> tf_CTest
	{
		return _Test;
	}

	template <typename t_CTest>
	struct TCTest
	{
		static constexpr aint mc_Test = sizeof(fg_TestValue(t_CTest()) * 1) == 4;
	};

	using namespace NMib::NStr;

	struct CFormattedFloat
	{
		CStr m_Digits;
		int64 m_Exponent10 = 0;
		aint m_nShownDigits = 0; // Skip leading zeros. Skip trailing zeros if no fraction remains after handling the fixed .0 suffix.
		aint m_nDecimals = 0;    // The default .0 suffix in fixed notation does not count toward the limit.
		bool m_bExponent = false;
		bool m_bLeadingZeroMantissa = false;
		bool m_bValid = false;
	};

	CFormattedFloat fg_ParseFormattedFloat(CStr const &_Text)
	{
		CFormattedFloat Result;
		ch8 const *pChar = _Text.f_GetStr();
		if (*pChar == '-' || *pChar == '+')
			++pChar;

		CStr Integer;
		CStr Fraction;
		bool bFraction = false;
		for (; (*pChar >= '0' && *pChar <= '9') || *pChar == '.'; ++pChar)
		{
			if (*pChar == '.')
				bFraction = true;
			else
				(bFraction ? Fraction : Integer).f_AddChar(*pChar);
		}

		int64 Exponent = 0;
		if (*pChar == 'e' || *pChar == 'E')
		{
			Result.m_bExponent = true;
			++pChar;
			bool bNegative = *pChar == '-';
			if (*pChar == '-' || *pChar == '+')
				++pChar;
			for (; *pChar >= '0' && *pChar <= '9'; ++pChar)
				Exponent = Exponent * 10 + (*pChar - '0');
			if (bNegative)
				Exponent = -Exponent;
		}

		if (*pChar != 0 || Integer.f_IsEmpty())
			return Result;

		Result.m_bLeadingZeroMantissa = Result.m_bExponent && Integer == "0";
		if (!Result.m_bExponent && Fraction == "0")
			Fraction.f_Clear();

		CStr Digits = Integer + Fraction;
		aint iFirst = 0;
		while (iFirst < Digits.f_GetLen() && Digits[iFirst] == '0')
			++iFirst;

		Result.m_nShownDigits = Digits.f_GetLen() - iFirst;
		if (Fraction.f_IsEmpty())
		{
			while (Result.m_nShownDigits > 0 && Digits[iFirst + Result.m_nShownDigits - 1] == '0')
				--Result.m_nShownDigits;
		}
		Result.m_nDecimals = Fraction.f_GetLen();

		aint iEnd = Digits.f_GetLen();
		while (iEnd > iFirst && Digits[iEnd - 1] == '0')
			--iEnd;
		Result.m_Digits = Digits.f_Extract(iFirst, iEnd - iFirst);
		Result.m_Exponent10 = Exponent + Integer.f_GetLen() - 1 - iFirst;
		Result.m_bValid = true;
		return Result;
	}

	template <typename tf_CFloat>
	CStr fg_CheckOptionGrid(NMib::NContainer::TCVector<tf_CFloat> const &_Values)
	{
		using namespace NMib::NStr::NPrivate;
		using CFormatType = typename TCStringFormatterAll<CStr::CFormat, tf_CFloat>::CFormatType;
		using COptionsFloat = typename CFormatType::COptionsFloat;
		constexpr CStrFloatType c_Type = gc_StrFloatType<tf_CFloat>;

		aint const MinDigitsList[] = {-1, -2, COptionsFloat::mc_MinDigitsRoundTrip, 1, 3, 20};
		aint const MaxDigitsList[] = {-1, 0, 1, 2, 5, 16};
		aint const MinDecimalsList[] = {-1, 0, 2};
		aint const MaxDecimalsList[] = {-1, 0, 1, 3, 30};
		uint32 const Formats[] = {COptionsFloat::EFloatFormat_Fixed, COptionsFloat::EFloatFormat_ExponentLowerCase, COptionsFloat::EFloatFormat_ShortestLowerCase};

		for (uint32 Format : Formats)
		{
			for (aint MinDigits : MinDigitsList)
			{
				for (aint MaxDigits : MaxDigitsList)
				{
					for (aint MinDecimals : MinDecimalsList)
					{
						for (aint MaxDecimals : MaxDecimalsList)
						{
							for (bool bRemoveZeros : {true, false})
							{
								COptionsFloat Options;
								Options.m_FloatFormat = Format;
								Options.m_MinDigits = MinDigits;
								Options.m_MaxDigits = MaxDigits;
								Options.m_MinDecimals = MinDecimals;
								Options.m_MaxDecimals = MaxDecimals;
								Options.m_bAutoRemoveDigits = bRemoveZeros;

								bool bExponentFormat = Format == COptionsFloat::EFloatFormat_ExponentLowerCase;
								bool bShortest = Format == COptionsFloat::EFloatFormat_ShortestLowerCase;
								bool bRoundTrip = MinDigits == COptionsFloat::mc_MinDigitsRoundTrip;
								bool bPadding = !bShortest && (MinDigits > 0 || MinDecimals > 0);

								for (tf_CFloat const &Value : _Values)
								{
									CStr Text;
									aint Length = 0;
									COptionsFloat FormatOptions = Options;
									CFormatType::fs_AddToStrStatic(Text, Length, Value, FormatOptions);
									Text.f_SetStrLen(Length);

									CStr Case
										= "{} with m_FloatFormat {} (m_MinDigits {}, m_MaxDigits {}, m_MinDecimals {}, m_MaxDecimals {}, remove trailing zeros {}) produced {}"_f
										<< Value
										<< Format
										<< MinDigits
										<< MaxDigits
										<< MinDecimals
										<< MaxDecimals
										<< bRemoveZeros
										<< Text
									;

									CFormattedFloat Formatted = fg_ParseFormattedFloat(Text);
									if (!Formatted.m_bValid)
										return "{}. The output failed the format check."_f << Case;

									bool bZero = Formatted.m_Digits.f_IsEmpty();
									if (!bZero && Formatted.m_bLeadingZeroMantissa)
										return "{}. The nonzero mantissa starts with zero."_f << Case;

									if (!bPadding)
									{
										if (MaxDigits > 0 && Formatted.m_nShownDigits > MaxDigits)
											return "{}. The output exceeds the significant digit limit."_f << Case;
										aint nDecimals = Formatted.m_bExponent ? NMib::fg_Max(Formatted.m_nShownDigits - 1, aint(0)) : Formatted.m_nDecimals;
										if (MaxDecimals >= 0 && nDecimals > MaxDecimals)
											return "{}. The output exceeds the decimal place limit."_f << Case;
									}

									if (bRoundTrip)
									{
										if (MaxDigits <= 0 && MaxDecimals < 0)
										{
											tf_CFloat ReadBack = tf_CFloat::fs_SNan();
											if (!fg_StrDecimalToFloat(Text.f_GetStr(), Text.f_GetStr() + Text.f_GetLen(), ReadBack) || !(ReadBack == Value))
												return "{}. Parsing the output failed to recover the input."_f << Case;
										}
										continue;
									}

									if (bShortest && MaxDecimals >= 0)
										continue;

									int64 MaxDigitsShown = MaxDigits;
									int64 MinDigitsShown = MinDigits;
									int64 DecimalCap = -1;
									if (bExponentFormat)
									{
										if (MaxDecimals >= 0 && (MaxDigits <= 0 || MaxDecimals < MaxDigits - 1))
											MaxDigitsShown = MaxDecimals + 1;
										if (MinDecimals >= 0)
											MinDigitsShown = MinDecimals + 1;
									}
									else
									{
										if (bShortest && MinDigitsShown > 0)
											MinDigitsShown = -1;
										DecimalCap = MaxDecimals >= 0 ? MaxDecimals : ((bShortest && MinDecimals > 0) ? -1 : MinDecimals);
									}

									int64 nDigits = MinDigits == -2 ? c_Type.m_BigDigits : c_Type.m_DefaultDigits;
									int64 DigitCap = MaxDigitsShown >= 0 ? MaxDigitsShown : MinDigitsShown;
									if (DigitCap > 0 && DigitCap < nDigits)
										nDigits = DigitCap;

									CStrBigUnsigned BigSignificand;
									CStrFloatValue FloatValue;
									fg_StrFloatValue(Value, &BigSignificand, FloatValue);
									if (FloatValue.m_Class != EStrFloatClass_Finite)
									{
										if (!bZero)
											return "{}. Formatting zero produced a nonzero digit."_f << Case;
										continue;
									}

									ch8 Digits[c_Type.m_MaxDigits + 2];
									CStrFloatDecimalDigits Info;
									fg_StrFloatRoundedDigits(FloatValue, c_Type, nDigits, DecimalCap >= 0 ? -DecimalCap : NMib::TCLimitsInt<int64>::mc_Min, Digits, Info);
									aint nExpected = Info.m_nDigits;
									while (nExpected > 0 && Digits[nExpected - 1] == '0')
										--nExpected;
									CStr Expected(Digits, nExpected);
									if (Info.m_bZero)
									{
										if (!bZero)
											return "{}. The input should round to zero."_f << Case;
									}
									else if (Formatted.m_Digits != Expected || Formatted.m_Exponent10 != Info.m_Exponent10)
										return "{}. Expected digits {} with first digit at exponent {}."_f << Case << Expected << Info.m_Exponent10;
								}
							}
						}
					}
				}
			}
		}

		return {};
	}

	constexpr int64 gc_NoPosition = NMib::TCLimitsInt<int64>::mc_Min;

	struct CExactDecimal
	{
		CStr m_Digits;
		int64 m_Exponent10 = 0;
		bool m_bZero = true;
	};

	// For a negative binary exponent e, use 2^e = 5^(-e) * 10^e to expand the value without rounding.
	CExactDecimal fg_ExactDecimal(NMib::NStr::NPrivate::CStrFloatValue const &_Value)
	{
		using namespace NMib::NStr::NPrivate;

		CExactDecimal Exact;
		if (_Value.m_Class != EStrFloatClass_Finite)
			return Exact;

		CStrBigUnsigned Integer;
		if (_Value.m_pSignificand)
			Integer = *_Value.m_pSignificand;
		else
			Integer.f_Set(_Value.m_Significand);

		int64 Exponent10 = 0;
		if (_Value.m_Exponent2 >= 0)
			Integer.f_ShiftLeft(umint(_Value.m_Exponent2));
		else
		{
			Integer.f_MultiplyPow5(uint64(-_Value.m_Exponent2));
			Exponent10 = _Value.m_Exponent2;
		}

		CStr ReversedDigits;
		while (!Integer.f_IsZero())
			ReversedDigits.f_AddChar(ch8('0' + Integer.f_DivideSmall(10)));

		aint iLast = 0;
		while (iLast < ReversedDigits.f_GetLen() && ReversedDigits[iLast] == '0')
			++iLast;

		for (aint iDigit = ReversedDigits.f_GetLen(); iDigit-- > iLast;)
			Exact.m_Digits.f_AddChar(ReversedDigits[iDigit]);

		Exact.m_Exponent10 = Exponent10 + ReversedDigits.f_GetLen() - 1;
		Exact.m_bZero = Exact.m_Digits.f_IsEmpty();
		return Exact;
	}

	CExactDecimal fg_RoundExact(CExactDecimal const &_Exact, int64 _Position)
	{
		int64 nKept = _Exact.m_Exponent10 - _Position + 1;
		if (_Exact.m_bZero || nKept >= _Exact.m_Digits.f_GetLen())
			return _Exact;

		CExactDecimal Rounded;
		if (nKept < 0 || (nKept == 0 && _Exact.m_Digits[0] < '5'))
			return Rounded;

		NMib::NContainer::TCVector<ch8> Digits;
		for (aint iDigit = 0; iDigit < nKept; ++iDigit)
			Digits.f_Insert(_Exact.m_Digits[iDigit]);

		Rounded.m_Exponent10 = _Exact.m_Exponent10;
		if (_Exact.m_Digits[nKept] >= '5')
		{
			aint iDigit = nKept;
			while (iDigit > 0 && Digits[iDigit - 1] == '9')
			{
				Digits[iDigit - 1] = '0';
				--iDigit;
			}

			if (iDigit > 0)
				++Digits[iDigit - 1];
			else
			{
				Digits.f_InsertFirst('1');
				++Rounded.m_Exponent10;
			}
		}

		aint nDigits = Digits.f_GetLen();
		while (nDigits > 0 && Digits[nDigits - 1] == '0')
			--nDigits;

		Rounded.m_Digits = CStr(Digits.f_GetArray(), nDigits);
		Rounded.m_bZero = false;
		return Rounded;
	}

	struct CExpectedDigits
	{
		CExactDecimal m_Value;
		int64 m_Position = 0;
		int64 m_nDigits = 0; // Count the selected digits before layout adds padding.
		bool m_bRoundTrip = false;
	};

	// A carry can raise the exponent. Advance the last digit position only if keeping it would exceed the significant digit limit.
	CExpectedDigits fg_RoundToCounts(CExactDecimal const &_Exact, int64 _nDigits, int64 _MinPosition, bool _bRemoveZeros)
	{
		CExpectedDigits Expected;
		Expected.m_Position = NMib::fg_Max(_Exact.m_Exponent10 - _nDigits + 1, _MinPosition);
		Expected.m_Value = fg_RoundExact(_Exact, Expected.m_Position);
		if (Expected.m_Value.m_bZero)
		{
			Expected.m_nDigits = 1;
			return Expected;
		}

		if (Expected.m_Value.m_Exponent10 != _Exact.m_Exponent10)
			Expected.m_Position = NMib::fg_Max(Expected.m_Value.m_Exponent10 - _nDigits + 1, _MinPosition);

		Expected.m_nDigits = _bRemoveZeros ? Expected.m_Value.m_Digits.f_GetLen() : Expected.m_Value.m_Exponent10 - Expected.m_Position + 1;
		return Expected;
	}

	bool fg_ChoosesExponentNotation(CExpectedDigits const &_Digits)
	{
		if (_Digits.m_Value.m_bZero)
			return false;

		int64 DecimalPlacement = _Digits.m_Value.m_Exponent10 + 1;
		return DecimalPlacement < 0 || DecimalPlacement > _Digits.m_nDigits + 3;
	}

	// Compare the selected digits and notation with a reference that rounds the full decimal expansion once.
	template <typename tf_CFloat>
	CStr fg_CheckRoundingReference(NMib::NContainer::TCVector<tf_CFloat> const &_Values, umint &o_nFailures)
	{
		using namespace NMib::NStr::NPrivate;
		using CFormatType = typename TCStringFormatterAll<CStr::CFormat, tf_CFloat>::CFormatType;
		using COptionsFloat = typename CFormatType::COptionsFloat;
		constexpr int64 c_DefaultDigits = gc_StrFloatType<tf_CFloat>.m_DefaultDigits;

		auto fFormat = [](tf_CFloat const &_Value, COptionsFloat const &_Options)
			{
				CStr Text;
				aint Length = 0;
				COptionsFloat Options = _Options;
				CFormatType::fs_AddToStrStatic(Text, Length, _Value, Options);
				Text.f_SetStrLen(Length);
				return Text;
			}
		;

		CStr FirstFailure;
		o_nFailures = 0;
		for (tf_CFloat const &Value : _Values)
		{
			CStrBigUnsigned BigSignificand;
			CStrFloatValue FloatValue;
			fg_StrFloatValue(Value, &BigSignificand, FloatValue);
			CExactDecimal Exact = fg_ExactDecimal(FloatValue);

			// Use the formatter for the unrestricted fdr digits. The conversion tests check those digits independently.
			COptionsFloat RoundTripOptions;
			RoundTripOptions.m_FloatFormat = COptionsFloat::EFloatFormat_ExponentLowerCase;
			RoundTripOptions.m_MinDigits = COptionsFloat::mc_MinDigitsRoundTrip;
			CFormattedFloat RoundTripText = fg_ParseFormattedFloat(fFormat(Value, RoundTripOptions));
			CExpectedDigits RoundTrip;
			RoundTrip.m_Value.m_Digits = RoundTripText.m_Digits;
			RoundTrip.m_Value.m_Exponent10 = RoundTripText.m_Exponent10;
			RoundTrip.m_Value.m_bZero = RoundTripText.m_Digits.f_IsEmpty();
			RoundTrip.m_nDigits = RoundTripText.m_Digits.f_GetLen();
			RoundTrip.m_bRoundTrip = true;

			for (uint32 Format : {COptionsFloat::EFloatFormat_Fixed, COptionsFloat::EFloatFormat_ExponentLowerCase, COptionsFloat::EFloatFormat_ShortestLowerCase})
			{
				for (bool bRoundTripDigits : {false, true})
				{
					for (bool bRemoveZeros : {true, false})
					{
						for (aint MaxDigits : {-1, 0, 1, 2, 3, 5})
						{
							for (aint MaxDecimals : {-1, 0, 1, 2, 4})
							{
								for (aint MinDecimals : {-1, 0, 2})
								{
									auto fFixedDigits = [&](int64 _MaxDigits, int64 _MaxDecimals, int64 _MinDecimals) -> CExpectedDigits
										{
											if
											(
												bRoundTripDigits
												&& (_MaxDigits <= 0 || RoundTrip.m_nDigits <= _MaxDigits)
												&& (_MaxDecimals < 0 || RoundTrip.m_nDigits - (RoundTrip.m_Value.m_Exponent10 + 1) <= _MaxDecimals)
											)
											{
												return RoundTrip;
											}

											int64 nDigits = _MaxDigits > 0 && _MaxDigits < c_DefaultDigits ? _MaxDigits : c_DefaultDigits;
											int64 DecimalCap = _MaxDecimals >= 0 ? _MaxDecimals : _MinDecimals;
											return fg_RoundToCounts(Exact, nDigits, DecimalCap >= 0 ? -DecimalCap : gc_NoPosition, bRemoveZeros);
										}
									;

									auto fExponentDigits = [&](int64 _MaxDigits, int64 _MaxDecimals, int64 _MinDecimals) -> CExpectedDigits
										{
											int64 MaxDigitsShown = _MaxDigits;
											if (_MaxDecimals >= 0 && (_MaxDigits <= 0 || _MaxDecimals < _MaxDigits - 1))
												MaxDigitsShown = _MaxDecimals + 1;

											if (bRoundTripDigits && (MaxDigitsShown <= 0 || RoundTrip.m_nDigits <= MaxDigitsShown))
												return RoundTrip;

											int64 DigitCap = MaxDigitsShown >= 0 ? MaxDigitsShown : (_MinDecimals >= 0 ? _MinDecimals + 1 : -1);
											int64 nDigits = DigitCap > 0 && DigitCap < c_DefaultDigits ? DigitCap : c_DefaultDigits;
											return fg_RoundToCounts(Exact, nDigits, gc_NoPosition, bRemoveZeros);
										}
									;

									CExpectedDigits Expected;
									bool bExponent = false;
									bool bPadding = MinDecimals > 0;
									if (Format == COptionsFloat::EFloatFormat_Fixed)
										Expected = fFixedDigits(MaxDigits, MaxDecimals, MinDecimals);
									else if (Format == COptionsFloat::EFloatFormat_ExponentLowerCase)
									{
										Expected = fExponentDigits(MaxDigits, MaxDecimals, MinDecimals);
										bExponent = true;
									}
									else
									{
										// Count fn in the notation chosen without fm or fn. A switch after rounding must also satisfy fn in the new notation.
										bPadding = false;
										int64 MinDecimalsShortest = MinDecimals > 0 ? -1 : MinDecimals;
										if (MaxDecimals < 0)
										{
											Expected = fFixedDigits(MaxDigits, -1, MinDecimalsShortest);
											bExponent = fg_ChoosesExponentNotation(Expected);
										}
										else
										{
											bool bCountedExponent = fg_ChoosesExponentNotation(fFixedDigits(-1, -1, MinDecimalsShortest));
											if (bCountedExponent)
												Expected = fExponentDigits(MaxDigits, MaxDecimals, MinDecimalsShortest);
											else
												Expected = fFixedDigits(MaxDigits, MaxDecimals, MinDecimalsShortest);

											bool bRoundedExponent = fg_ChoosesExponentNotation(Expected);
											int64 nRoundedDecimals = bRoundedExponent ? Expected.m_nDigits - 1 : Expected.m_nDigits - (Expected.m_Value.m_Exponent10 + 1);
											bExponent = bRoundedExponent != bCountedExponent && nRoundedDecimals <= MaxDecimals ? bRoundedExponent : bCountedExponent;
										}
									}

									COptionsFloat Options;
									Options.m_FloatFormat = Format;
									Options.m_MinDigits = bRoundTripDigits ? COptionsFloat::mc_MinDigitsRoundTrip : -1;
									Options.m_MaxDigits = MaxDigits;
									Options.m_MinDecimals = MinDecimals;
									Options.m_MaxDecimals = MaxDecimals;
									Options.m_bAutoRemoveDigits = bRemoveZeros;
									CStr Text = fFormat(Value, Options);
									CFormattedFloat Formatted = fg_ParseFormattedFloat(Text);

									bool bMatches = Formatted.m_bValid && Formatted.m_bExponent == bExponent && Formatted.m_Digits == Expected.m_Value.m_Digits;
									if (bMatches && !Expected.m_Value.m_bZero)
										bMatches = Formatted.m_Exponent10 == Expected.m_Value.m_Exponent10;

									if (bMatches && !bRemoveZeros && !bPadding && !Expected.m_bRoundTrip)
									{
										aint iPoint = Text.f_FindChar('.');
										aint nDecimals = iPoint < 0 ? 0 : Text.f_GetLen() - iPoint - 1;
										if (bExponent)
											bMatches = Formatted.m_nShownDigits == Expected.m_nDigits;
										else if (Expected.m_Position < 0)
											bMatches = nDecimals == -Expected.m_Position;
										else
											bMatches = nDecimals <= 1 && Formatted.m_nDecimals == 0;
									}

									if (bMatches)
										continue;

									if (!o_nFailures)
									{
										FirstFailure
											= "{} (format {}, fdr {}, trim {}, fm {}, fn {}, fe {}) gave {}. Expected digits {} (exponent {} for nonzero values){}."_f
											<< Value
											<< Format
											<< bRoundTripDigits
											<< bRemoveZeros
											<< MaxDigits
											<< MaxDecimals
											<< MinDecimals
											<< Text
											<< (Expected.m_Value.m_bZero ? CStr("0") : Expected.m_Value.m_Digits)
											<< Expected.m_Value.m_Exponent10
											<< (bExponent ? " in exponent notation" : " in fixed notation")
										;
									}
									++o_nFailures;
								}
							}
						}
					}
				}
			}
		}

		return FirstFailure;
	}

	struct CFloat_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();

		int m_Test;
	};

	void CFloat_Tests::f_DoTests()
	{
		DMibTestSuite("General")
		{
			DMibTestCategory("Counts Beyond The Type")
			{
				DMibExpect(CStr(CStr::CFormat("{ffe,fm3000000001}") << fp32(1.25f)), ==, CStr(CStr::CFormat("{ffe}") << fp32(1.25f)));
				DMibExpect(CStr(CStr::CFormat("{fn3000000000}") << fp32(1.25f)), ==, CStr(CStr::CFormat("{}") << fp32(1.25f)));
				DMibExpect(CStr(CStr::CFormat("{fm3000000001}") << fp32(1.25f)), ==, CStr(CStr::CFormat("{}") << fp32(1.25f)));
			};

			DMibTestCategory("Displacements Beyond 32 Bits")
			{
				fp512 Tiny = CStr("1e-3000000000").f_ToFloatExact(fp512::fs_SNan());
				DMibExpect(CStr(CStr::CFormat("{fn0}") << Tiny), ==, "0.0");
				fp512 TinyNearLimit = CStr("1.23456789e-2147483640").f_ToFloatExact(fp512::fs_SNan());
				DMibExpect(CStr(CStr::CFormat("{fn0}") << TinyNearLimit), ==, "0.0");
				DMibExpect(CStr(CStr::CFormat("{fm3}") << TinyNearLimit), ==, "1.23E-2147483640");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn2}") << TinyNearLimit), ==, "1.23e-2147483640");

				// The magnitude of the binary exponent exceeds 32 bits even after adjusting for the fixed notation cutoff.
				fp512 TinyBeyond32Bits = CStr("1.23e-5171661967").f_ToFloatExact(fp512::fs_SNan());
				DMibExpect(CStr(CStr::CFormat("{fm3}") << TinyBeyond32Bits), ==, "1.23E-5171661967");

				fp256 Small = CStr("1.23e-10001").f_ToFloatExact(fp256::fs_SNan());
				DMibExpect(CStr(CStr::CFormat("{fn2}") << Small), ==, "0.0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn2}") << Small), ==, "1.23e-10001");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn2}") << Small), ==, "1.23e-10001");
				DMibExpect(CStr(CStr::CFormat("{fm2}") << Small), ==, "1.2E-10001");

				// When fixed notation switches to an exponent, fn also limits the padding of the mantissa.
				CStr Zeros;
				for (umint iZero = 0; iZero < 10001; ++iZero)
					Zeros += "0";
				fp256 SmallPower = CStr("1e-10001").f_ToFloatExact(fp256::fs_SNan());
				DMibExpect(CStr(CStr::CFormat("{fdr,fn10001,fe10002}") << SmallPower), ==, CStr("1.") + Zeros + "E-10001");
				DMibExpect(CStr(CStr::CFormat("{fdr,fn10003,fe10002}") << SmallPower), ==, CStr("1.") + Zeros + "0E-10001");
				DMibExpect(CStr(CStr::CFormat("{fn10001,fe10002}") << SmallPower), ==, CStr("1.") + Zeros + "E-10001");
			};

			DMibTest(DMibExpr(1) == DMibExpr(1))(ETest_FailAndStop);

			DMibTestCategory("Exponent Maximum Decimals")
			{
				DMibExpect(CStr(CStr::CFormat("{ffe,fn2}") << fp64(3.4456)), ==, "3.45e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fd10,fn2}") << fp64(3.4456)), ==, "3.45e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe1,fn2}") << fp64(3.4456)), ==, "3.45e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fm2,fn5}") << fp64(1234.56)), ==, "1.2e3");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn5,fm2}") << fp64(1234.56)), ==, "1.2e3");
				DMibExpect(CStr(CStr::CFormat("{ffe,fm5,fn2}") << fp64(1234.56)), ==, "1.23e3");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn0}") << fp64(1234.56)), ==, "1e3");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn0}") << fp64(0.125)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn0}") << fp64(12.5)), ==, "1e1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn2,fa0}") << fp64(9.9999)), ==, "1.00e1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fm3,fa0}") << fp64(9.9999)), ==, "1.00e1");
			};

			DMibTestCategory("Maximum Counts After Rounding")
			{
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn0,fa0}") << fp64(0.000099999)), ==, "1e-4");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn2,fa0}") << fp64(9.9999e20)), ==, "1.00e21");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn1,fa0}") << fp64(0.00099999)), ==, "1.0e-3");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn0}") << fp64(0.09999)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn1}") << fp64(0.09999)), ==, "0.1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn0}") << fp64(0.09999)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn2}") << fp64(0.000123456)), ==, "1.23e-4");

				// Here the round-trip digits choose exponent notation before fn applies, while the default digits choose fixed notation.
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn0}") << fp64(0.09999999999999999)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn0}") << fp64(0.09999999999999999)), ==, "0.0");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn0}") << fp64(9.9999e20)), ==, "1e21");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn0}") << fp64(2100000.4)), ==, "2100000.0");
				DMibExpect(CStr(CStr::CFormat("{ffs,fm3,fn0}") << fp64(0.09999)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fm2,fa0}") << fp64(0.996)), ==, "1.0");
				DMibExpect(CStr(CStr::CFormat("{fff,fm2,fa0}") << fp64(0.996)), ==, "1.0");
				DMibExpect(CStr(CStr::CFormat("{fff,fm2,fa0}") << fp64(0.995)), ==, "0.99"); // The stored fp64 value is slightly below 0.995.
				DMibExpect(CStr(CStr::CFormat("{ffs,fm2,fa0}") << fp64(9.9999e20)), ==, "1.0e21");

				// With fe0 alone these values round to one. The maximum counts must still apply to the original values.
				DMibExpect(CStr(CStr::CFormat("{ffs,fm1,fe0,fn4}") << fp64(0.625)), ==, "0.6");
				DMibExpect(CStr(CStr::CFormat("{ffs,fe0,fm1,fn2}") << fp64(0.625)), ==, "0.6");
				DMibExpect(CStr(CStr::CFormat("{ffs,fe0,fn1,fm1}") << fp64(0.75)), ==, "0.8");
				DMibExpect(CStr(CStr::CFormat("{ffs,fe0,fm1,fn1}") << fp64(0.875)), ==, "0.9");

				struct CCounts
				{
					aint m_nDigits = 0;
					aint m_nDecimals = 0;
				};

				auto fCount = [](CStr const &_Text) -> CCounts
					{
						CStr Integer;
						CStr Fraction;
						bool bFraction = false;
						bool bExponent = false;
						for (ch8 const *pChar = _Text.f_GetStr(); *pChar && !bExponent; ++pChar)
						{
							if (*pChar == '.')
								bFraction = true;
							else if (*pChar == 'e' || *pChar == 'E')
								bExponent = true;
							else if (*pChar >= '0' && *pChar <= '9')
								(bFraction ? Fraction : Integer).f_AddChar(*pChar);
						}

						if (!bExponent && Fraction == "0")
							Fraction.f_Clear();

						CStr Digits = Integer + Fraction;
						aint iFirst = 0;
						while (iFirst < Digits.f_GetLen() && Digits[iFirst] == '0')
							++iFirst;
						aint iEnd = Digits.f_GetLen();
						if (Fraction.f_IsEmpty())
						{
							while (iEnd > iFirst && Digits[iEnd - 1] == '0')
								--iEnd;
						}

						return {.m_nDigits = iEnd - iFirst, .m_nDecimals = Fraction.f_GetLen()};
					}
				;

				fp64 const Values[] =
					{
						9.95
						, 99.95
						, 0.995
						, 0.0995
						, 0.09999
						, 0.0999
						, 0.000999
						, 9.999e-5
						, 0.000099999
						, 0.00099999
						, 9.9999e20
						, 9.9999e10
						, 2100000.4
						, 2100000.0
						, 0.000123456
						, 99999.7
						, 999999.7
						, 1999999.6
						, 12345.0
						, 0.3
						, -0.09999
						, 9.96
						, 0.0
					}
				;

				CStr FirstFailure;
				umint nFailures = 0;
				for (CStr FloatFormat : {"ffs", "fff", "ffe"})
				{
					for (CStr DigitsFormat : {"", ",fdr"})
					{
						for (CStr RemoveFormat : {"", ",fa0"})
						{
							for (aint MaxDigits : {aint(-1), aint(1), aint(2), aint(3)})
							{
								for (aint MaxDecimals : {aint(-1), aint(0), aint(1), aint(2), aint(3)})
								{
									CStr Format = "{" + FloatFormat + DigitsFormat + RemoveFormat;
									if (MaxDigits >= 0)
										Format += ",fm{}"_f << MaxDigits;
									if (MaxDecimals >= 0)
										Format += ",fn{}"_f << MaxDecimals;
									Format += "}";

									for (fp64 Value : Values)
									{
										CStr Text = CStr::CFormat(Format) << Value;
										CCounts Counts = fCount(Text);
										if ((MaxDigits < 0 || Counts.m_nDigits <= MaxDigits) && (MaxDecimals < 0 || Counts.m_nDecimals <= MaxDecimals))
											continue;

										if (!nFailures)
											FirstFailure = "{} {} -> {}"_f << Format << Value << Text;
										++nFailures;
									}
								}
							}
						}
					}
				}
				DMibExpect(FirstFailure, ==, "");
				DMibExpect(nFailures, ==, umint(0));
			};

			DMibTestCategory("Exact Digits")
			{
				DMibExpect(CStr(CStr::CFormat("{ffe}") << fp32(26593.35f)), ==, "2.65933e4"); // The stored fp32 value is 26593.349609375.
				DMibExpect(CStr(CStr::CFormat("{fdb}") << fp64(3.44563333333333)), ==, "3.445633333333330217");
				DMibExpect(CStr(CStr::CFormat("{fn1}") << fp64(0.25)), ==, "0.3");
				DMibExpect(CStr(CStr::CFormat("{fn0}") << fp64(0.5)), ==, "1.0");
				DMibExpect(CStr(CStr::CFormat("{fn0}") << fp64(2.5)), ==, "3.0");
				DMibExpect(CStr(CStr::CFormat("{fdb}") << CStr("208.25").f_ToFloatExact(fp16::fs_SNan())), ==, "208.3");

				DMibExpect(CStr(CStr::CFormat("{fa0}") << fp64(9.999999999999999)), ==, "10.0000000000000");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe1,fa0}") << fp32(9.9999f)), ==, "1.0e1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fm2,fa0}") << fp64(99999.7)), ==, "1.0e5");

				DMibExpect(CStr(CStr::CFormat("{fdb,fm17}") << fp64(0.1)), ==, "0.10000000000000001");
				DMibExpect(CStr(CStr::CFormat("{fdb,fm0}") << fp64(0.1)), ==, "0.1000000000000000056");

				DMibExpect(CStr(CStr::CFormat("{fd3}") << fp64(3.4456)), ==, "3.45");
				DMibExpect(CStr(CStr::CFormat("{fd3,fm5}") << fp64(3.4456)), ==, "3.4456");
				DMibExpect(CStr(CStr::CFormat("{fd6,fm3}") << fp64(3.4456)), ==, "3.45000");
				DMibExpect(CStr(CStr::CFormat("{fd3,fm0}") << fp64(3.4456)), ==, "3.4456");
				DMibExpect(CStr(CStr::CFormat("{fd0}") << fp64(3.4456)), ==, "3.4456");

				DMibExpect(CStr(CStr::CFormat("{ffs,fd3}") << fp64(3.4456)), ==, "3.4456");
				DMibExpect(CStr(CStr::CFormat("{ffs,fm3}") << fp64(3.4456)), ==, "3.45");

				DMibExpect(CStr(CStr::CFormat("{ffe,fdb,fe20}") << fp32(0.1f)), ==, "1.00000001000000000000e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fdb,fn20}") << fp64(0.1)), ==, "1.000000000000000056e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe0}") << fp64(0.1)), ==, "1e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fn0}") << fp64(0.1)), ==, "1e-1");

				DMibExpect(CStr(CStr::CFormat("{fn2}") << fp64(0.000099999)), ==, "0.0");
				DMibExpect(CStr(CStr::CFormat("{fn2,fa0}") << fp64(0.000099999)), ==, "0.00");
				DMibExpect(CStr(CStr::CFormat("{fn2,fe2}") << fp64(0.000099999)), ==, "0.00");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn2}") << fp64(0.000099999)), ==, "1e-4");
				DMibExpect(CStr(CStr::CFormat("{ffs,fn0}") << fp32(1.17549435e-38f)), ==, "1e-38");

				DMibExpect(CStr(CStr::CFormat("{fr1}") << fp64(3.25)), ==, "25");
				DMibExpect(CStr(CStr::CFormat("{fr1,fe0}") << fp64(3.25)), ==, "");

				// The full text can exceed the 512-character stack buffer even when the fraction fits.
				auto fZeros = [](aint _nZeros)
					{
						CStr Zeros;
						for (aint iZero = 0; iZero < _nZeros; ++iZero)
							Zeros += "0";
						return Zeros;
					}
				;
				DMibExpect(CStr(CStr::CFormat("{fr1,fe511}") << fp64(1.25)), ==, CStr("25") + fZeros(509));
				DMibExpect(CStr(CStr::CFormat("{fr1,fe512}") << fp64(1.25)), ==, CStr("25") + fZeros(510));
				DMibExpect(CStr(CStr::CFormat("{fr1,fe512}") << fp64(-1.25)), ==, CStr("25") + fZeros(510));
				DMibExpect(CStr(CStr::CFormat("{fr1,fe513}") << fp64(1.25)), ==, CStr("25") + fZeros(511));
				DMibExpect(CStr(CStr::CFormat("{fr1,fe510}") << fp64(12345.5)), ==, CStr("5") + fZeros(509));
				DMibExpect(CStr(CStr::CFormat("{fr1,fe512}") << fp64(0.0)), ==, fZeros(512));
			};

			DMibTestCategory("Large Counts")
			{
				constexpr aint c_MaxCount = NMib::TCLimitsInt<aint>::mc_Max;
				DMibExpect(CStr(CStr::CFormat("{ffe,fn3000000000}") << fp32(1.25f)), ==, CStr(CStr::CFormat("{ffe}") << fp32(1.25f)));
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fm2,fn*1}") << fp64(1.2345) << c_MaxCount), ==, "1.2e0");
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fn*1,fm3}") << fp64(1.2345) << c_MaxCount), ==, "1.23e0");
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fdr,fm2,fn*1}") << fp64(1.2345) << c_MaxCount), ==, "1.2e0");
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fn*1}") << fp64(1.2345) << c_MaxCount), ==, CStr(CStr::CFormat("{ffe}") << fp64(1.2345)));
			};

			DMibTestCategory("Smallest Minimum Decimals")
			{
				constexpr aint c_MinCount = NMib::TCLimitsInt<aint>::mc_Min;
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fdr,fe*1}") << fp64(1.2345) << c_MinCount), ==, "1.2345e0");
				DMibExpect(CStr(CStr::CFormat("{0,ffe,fdr,fe*1,fm3}") << fp64(1.25) << c_MinCount), ==, "1.25e0");
			};
		};
		DMibTestSuite("Option Grid")
		{
			NMib::NContainer::TCVector<fp64> Values64;
			for
			(
				ch8 const *pText :
				{
					"0"
					, "0.1"
					, "0.30000000000000004"
					, "3.4456"
					, "9.9999"
					, "0.0995"
					, "0.995"
					, "0.09999"
					, "12.5"
					, "0.125"
					, "2100000.4"
					, "1e21"
					, "1.5e-7"
					, "1e-300"
					, "5e-324"
					, "1.7976931348623157e308"
					, "123456789012345678"
				}
			)
			{
				Values64.f_Insert(CStr(pText).f_ToFloatExact(fp64::fs_SNan()));
			}
			uint64 State = 0x9E3779B97F4A7C15;
			for (umint iValue = 0; iValue < 12; ++iValue)
			{
				State ^= State << 13;
				State ^= State >> 7;
				State ^= State << 17;
				fp64 Value = NMib::fg_BitCast<fp64>(State & ~(uint64(1) << 63));
				if (!Value.f_IsInvalid())
					Values64.f_Insert(Value);
			}
			DMibExpect(fg_CheckOptionGrid(Values64), ==, "");

			NMib::NContainer::TCVector<fp32> Values32;
			for (ch8 const *pText : {"0.1", "0.33333334", "3.4028235e38", "1e-45", "9.9999", "16777216"})
				Values32.f_Insert(CStr(pText).f_ToFloatExact(fp32::fs_SNan()));
			DMibExpect(fg_CheckOptionGrid(Values32), ==, "");

			NMib::NContainer::TCVector<fp16> Values16;
			for (ch8 const *pText : {"0.1", "65504", "6e-8", "208.25", "0.333"})
				Values16.f_Insert(CStr(pText).f_ToFloatExact(fp16::fs_SNan()));
			DMibExpect(fg_CheckOptionGrid(Values16), ==, "");
		};

		DMibTestSuite("Rounding Reference")
		{
			// Include both fp64 neighbors because a single bit can change whether rounding carries into a new decimal position.
			NMib::NContainer::TCVector<fp64> Values64;
			NMib::NContainer::TCVector<fp32> Values32;
			NMib::NContainer::TCVector<fp128> Values128;
			for (ch8 const *pMantissa : {"9.95", "9.96", "9.995", "9.9995", "9.5", "6.25", "7.5", "8.75", "9.999999999999998"})
			{
				for (int32 Exponent10 : {-9, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 16, 20, 21})
				{
					CStr Text = "{}e{}"_f << pMantissa << Exponent10;
					fp64 Value = Text.f_ToFloatExact(fp64::fs_SNan());
					uint64 Bits = NMib::fg_BitCast<uint64>(Value.f_Get());
					Values64.f_Insert(Value);
					Values64.f_Insert(NMib::fg_BitCast<fp64>(Bits + 1));
					Values64.f_Insert(NMib::fg_BitCast<fp64>(Bits - 1));
					Values32.f_Insert(Text.f_ToFloatExact(fp32::fs_SNan()));
					Values128.f_Insert(Text.f_ToFloatExact(fp128::fs_SNan()));
				}
			}

			auto fCheck = [](CStr const &_Type, auto const &_Values)
				{
					DMibTestPath(_Type);
					umint nFailures = 0;
					DMibExpect(fg_CheckRoundingReference(_Values, nFailures), ==, "");
					DMibExpect(nFailures, ==, umint(0));
				}
			;

			fCheck("fp64", Values64);
			fCheck("fp32", Values32);
			fCheck("fp128", Values128);
		};

		DMibTestSuite("Round Trip Digits")
		{
			DMibTestCategory("fp64")
			{
				auto fCheck = [](CStr const &_Case, CStr const &_Format, fp64 _Value, CStr const &_Expected)
					{
						DMibTestPath(_Case);
						DMibExpect(CStr(CStr::CFormat(_Format) << _Value), ==, _Expected);
					}
				;

				fCheck("Tenth", "{fdr}", 0.1, "0.1");
				fCheck("TenthPlusFifth", "{fdr}", fp64(0.1) + fp64(0.2), "0.30000000000000004");
				fCheck("Third", "{fdr}", 1.0 / 3.0, "0.3333333333333333");
				fCheck("Negative", "{fdr}", -2.5, "-2.5");
				fCheck("Whole", "{fdr}", 12000.0, "12000.0");
				fCheck("Zero", "{fdr}", 0.0, "0.0");
				fCheck("Max", "{ffs,fdr}", fp64::fs_LimitMax(), "1.7976931348623157e308");
				fCheck("MinNormal", "{ffs,fdr}", 2.2250738585072014e-308, "2.2250738585072014e-308");
				fCheck("MinDenormal", "{ffs,fdr}", 4.9406564584124654e-324, "5e-324");
				fCheck("ShortestWhole", "{ffs,fdr}", 1e5, "1e5");
				fCheck("Exponent", "{ffe,fdr}", 1234.5, "1.2345e3");
				fCheck("Fixed", "{fdr}", 1.5e-7, "0.00000015");
				fCheck("MinimumDecimals", "{fdr,fe3}", 0.5, "0.500");
				fCheck("AboveOne", "{fdr}", NMib::fg_BitCast<fp64>(uint64(0x3FF0000000000001)), "1.0000000000000002");
				fCheck("AboveOneShortest", "{ffs,fdr}", NMib::fg_BitCast<fp64>(uint64(0x3FF0000000000001)), "1.0000000000000002");
				fCheck("AboveTen", "{fdr}", NMib::fg_BitCast<fp64>(uint64(0x4024000000000001)), "10.000000000000002");
			};

			DMibTestCategory("Combined Options")
			{
				auto fCheckRoundTrip = [](CStr const &_Case, CStr const &_Format, fp64 _Value, CStr const &_Expected)
					{
						DMibTestPath(_Case);
						CStr Text = CStr::CFormat(_Format) << _Value;
						DMibExpect(Text, ==, _Expected);

						fp64 ReadBack = fp64::fs_SNan();
						DMibExpect(fg_StrDecimalToFloat(Text.f_GetStr(), Text.f_GetStr() + Text.f_GetLen(), ReadBack), ==, true);
						DMibExpect(NMib::fg_BitCast<uint64>(ReadBack.f_Get()), ==, NMib::fg_BitCast<uint64>(_Value.f_Get()));
					}
				;

				auto fCheckRounded = [](CStr const &_Case, CStr const &_Format, CStr const &_FormatWithoutRoundTrip, fp64 _Value, CStr const &_Expected)
					{
						DMibTestPath(_Case);
						CStr Text = CStr::CFormat(_Format) << _Value;
						DMibExpect(Text, ==, _Expected);
						DMibExpect(Text, ==, CStr(CStr::CFormat(_FormatWithoutRoundTrip) << _Value));
					}
				;

				fp64 TenthPlusFifth = fp64(0.1) + fp64(0.2);

				fCheckRoundTrip("MaxDecimalsFit", "{fdr,fn20}", TenthPlusFifth, "0.30000000000000004");
				fCheckRoundTrip("MaxDecimalsExact", "{fdr,fn17}", TenthPlusFifth, "0.30000000000000004");
				fCheckRoundTrip("MaxDigitsFit", "{fdr,fm17}", TenthPlusFifth, "0.30000000000000004");
				fCheckRoundTrip("MaxDigitsLarge", "{fdr,fm20}", TenthPlusFifth, "0.30000000000000004");
				fCheckRoundTrip("MinDecimalsBelowDigits", "{fdr,fe2}", 1.2345, "1.2345");
				fCheckRoundTrip("MinDecimalsPadding", "{fdr,fe20}", 0.1, "0.10000000000000000000");
				fCheckRoundTrip("MinDecimalsWhole", "{fdr,fe3}", 12000.0, "12000.000");
				fCheckRoundTrip("MinDecimalsZero", "{fdr,fe2}", 0.0, "0.00");
				fCheckRoundTrip("ExponentMinDecimalsPadding", "{ffe,fdr,fe3}", 0.5, "5.000e-1");
				fCheckRoundTrip("ExponentMinDecimalsBelowDigits", "{ffe,fdr,fe3}", 1.0 / 3.0, "3.333333333333333e-1");
				fCheckRoundTrip("ExponentMinDecimalsTenthPlusFifth", "{fdr,ffe,fe3}", TenthPlusFifth, "3.0000000000000004e-1");
				fCheckRoundTrip("ExponentMinDecimalsOne", "{ffe,fdr,fe1}", 1.2345, "1.2345e0");
				fCheckRoundTrip("ExponentMinDecimalsZero", "{ffe,fdr,fe3}", 0.0, "0.000e0");
				fCheckRoundTrip("ExponentMaxDecimalsFit", "{ffe,fdr,fn5}", 1.2345, "1.2345e0");
				fCheckRoundTrip("ShortestDropsPadding", "{ffs,fdr,fe3}", 0.5, "0.5");
				fCheckRoundTrip("ExponentPaddingMaxDecimals", "{ffe,fdr,fe4,fn2}", 1.25, "1.25e0");
				fCheckRoundTrip("ExponentPaddingBelowMaxDecimals", "{ffe,fdr,fe4,fn3}", 1.25, "1.250e0");
				fCheckRoundTrip("ExponentPaddingMaxDigits", "{ffe,fdr,fe4,fm3}", 1.25, "1.25e0");

				fCheckRoundTrip("FixedPaddingMaxDecimals", "{fdr,fn2,fe4}", 1.25, "1.2500");
				fCheckRoundTrip("FixedPaddingMaxDecimalsZero", "{fdr,fn2,fe4}", 0.0, "0.0000");
				DMibExpect(CStr(CStr::CFormat("{fn2,fe4}") << fp64(1.25)), ==, "1.2500");
				DMibExpect(CStr(CStr::CFormat("{fn2,fe4}") << fp64(0.0)), ==, "0.0000");

				DMibExpect(CStr(CStr::CFormat("{ffe,fe3}") << fp64(0.5)), ==, "5.000e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe3}") << fp64(0.0)), ==, "0.000e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe3}") << fp64(1.0 / 3.0)), ==, "3.333e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe1}") << fp64(9.99)), ==, "1.0e1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe4,fn3}") << fp64(1.25)), ==, "1.250e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe4,fn2}") << fp64(1.25)), ==, "1.25e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe4,fm3}") << fp64(1.25)), ==, "1.25e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe3,fm2}") << fp64(0.0)), ==, "0.0e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe3,fn1}") << fp64(0.0)), ==, "0.0e0");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe2}") << fp32(0.5f)), ==, "5.00e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fe3}") << CStr("0.5").f_ToFloatExact(fp128::fs_SNan())), ==, "5.000e-1");
				DMibExpect(CStr(CStr::CFormat("{ffe,fd10}") << fp64(0.5)), ==, "5e-1");
				DMibExpect(CStr(CStr::CFormat("{ffs,fe3}") << fp64(0.5e-10)), ==, "5e-11");

				fCheckRounded("MaxDecimals", "{fdr,fn3}", "{fn3}", 3.4456, "3.446");
				fCheckRounded("MaxDecimalsTenthPlusFifth", "{fdr,fn16}", "{fn16}", TenthPlusFifth, CStr(CStr::CFormat("{fn16}") << TenthPlusFifth));
				fCheckRounded("MaxDigits", "{fdr,fm3}", "{fm3}", 3.4456, "3.45");
				fCheckRounded("MaxDigitsTenthPlusFifth", "{fdr,fm16}", "{fm16}", TenthPlusFifth, CStr(CStr::CFormat("{fm16}") << TenthPlusFifth));
				fCheckRounded("ExponentMaxDecimals", "{ffe,fdr,fn2}", "{ffe,fn2}", 1.2345, "1.23e0");
				fCheckRounded("ExponentMaxDigitsAndDecimals", "{ffe,fdr,fm2,fn5}", "{ffe,fm2,fn5}", 1234.56, "1.2e3");
				fCheckRounded("ExponentMaxDigitsAndDecimalsSmall", "{ffe,fdr,fm2,fn5}", "{ffe,fm2,fn5}", 1.2345, "1.2e0");
				fCheckRounded("ExponentNoDecimals", "{ffe,fdr,fn0}", "{ffe,fn0}", 1234.56, "1e3");
				fCheckRounded("ExponentNoDecimalsEighth", "{ffe,fdr,fn0}", "{ffe,fn0}", 0.125, "1e-1");
				fCheckRounded("ExponentNoDecimalsTie", "{ffe,fdr,fn0}", "{ffe,fn0}", 12.5, "1e1");
				fCheckRounded("ExponentCarry", "{ffe,fdr,fn2,fa0}", "{ffe,fn2,fa0}", 9.9999, "1.00e1");

				fCheckRoundTrip("ShortestExponentMaxDecimals", "{ffs,fdr,fn2}", 0.000123, "1.23e-4");
				fCheckRoundTrip("ShortestLargeExponentMaxDecimals", "{ffs,fdr,fn2}", 1.25e20, "1.25e20");
				fCheckRoundTrip("ShortestFixedMaxDecimals", "{ffs,fdr,fn2}", 123.25, "123.25");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn2}") << fp64(0.000123456)), ==, "1.23e-4");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr,fn2}") << fp64(123.456)), ==, "123.46");
			};

			DMibTestCategory("Indirect Digit Count")
			{
				// The indirect count -3 must not select fdr even though it equals mc_MinDigitsRoundTrip.
				DMibExpect(CStr(CStr::CFormat("{0,fd*1}") << (fp64(0.1) + fp64(0.2)) << aint(-3)), ==, "0.3");
				DMibExpect(CStr(CStr::CFormat("{0,fd*1}") << (fp64(0.1) + fp64(0.2)) << aint(-1)), ==, "0.3");
			};

			DMibTestCategory("Reused Options")
			{
				// Falling back to ordinary rounding for one value must leave fdr enabled for the next.
				using CFormatType = typename TCStringFormatterAll<CStr::CFormat, fp64>::CFormatType;
				typename CFormatType::COptionsFloat Options;
				Options.m_MinDigits = CFormatType::COptionsFloat::mc_MinDigitsRoundTrip;
				Options.m_MaxDigits = 16;

				auto fFormat = [&](fp64 _Value)
					{
						CStr Text;
						aint Length = 0;
						CFormatType::fs_AddToStrStatic(Text, Length, typename CFormatType::CType(_Value), Options);
						Text.f_SetStrLen(Length);
						return Text;
					}
				;

				DMibExpect(fFormat(fp64(0.1) + fp64(0.2)), ==, "0.3");
				DMibExpect(fFormat(fp64(1.0) / fp64(3.0)), ==, "0.3333333333333333");
			};

			DMibTestCategory("Other Types")
			{
				auto fCheck = [](auto _Value, CStr const &_Type, CStr const &_Text, CStr const &_Expected)
					{
						DMibTestPath("{} {}"_f << _Type << _Text);
						using CFloat = decltype(_Value);
						CFloat Value = CFloat::fs_SNan();
						DMibAssert(fg_StrDecimalToFloat(_Text.f_GetStr(), _Text.f_GetStr() + _Text.f_GetLen(), Value), ==, true);
						DMibExpect(CStr(CStr::CFormat("{ffs,fdr}") << Value), ==, _Expected);
					}
				;

				fCheck(fp16(), "fp16", "0.1", "0.1");
				fCheck(fp16(), "fp16", "65504", "65500.0");
				fCheck(fp16(), "fp16", "1e-7", "1e-7");
				fCheck(fp80(), "fp80", "0.1", "0.1");
				fCheck(fp80(), "fp80", "1e4000", "1e4000");
				fCheck(fp128(), "fp128", "0.1", "0.1");
				fCheck(fp128(), "fp128", "0.3333333333333333333333333333333333", "0.3333333333333333333333333333333333");
				fCheck(fp256(), "fp256", "1e100", "1e100");
			};

			DMibTestCategory("fp32")
			{
				DMibExpect(CStr(CStr::CFormat("{fdr}") << fp32(0.1f)), ==, "0.1");
				DMibExpect(CStr(CStr::CFormat("{fdr}") << fp32(1.0f / 3.0f)), ==, "0.33333334");
				DMibExpect(CStr(CStr::CFormat("{ffs,fdr}") << fp32::fs_LimitMax()), ==, "3.4028235e38");
			};

			DMibTestCategory("Round Trip")
			{
				uint64 State = 0x9E3779B97F4A7C15;
				CStr FirstFailure;
				umint nFailures = 0;
				for (umint iValue = 0; iValue < 100000; ++iValue)
				{
					State ^= State << 13;
					State ^= State >> 7;
					State ^= State << 17;
					fp64 Value = NMib::fg_BitCast<fp64>(State);
					if (Value.f_IsInvalid())
						continue;

					CStr Text = CStr::CFormat("{ffs,fdr}") << Value;
					fp64 Parsed = fp64::fs_SNan();
					if (fg_StrDecimalToFloat(Text.f_GetStr(), Text.f_GetStr() + Text.f_GetLen(), Parsed) && NMib::fg_BitCast<uint64>(Parsed.f_Get()) == State)
						continue;

					if (!nFailures)
						FirstFailure = Text;
					++nFailures;
				}
				DMibExpect(FirstFailure, ==, "");
				DMibExpect(nFailures, ==, umint(0));
			};
		};
	}

	DMibTestRegister(CFloat_Tests, Malterlib::String::Format);
}
