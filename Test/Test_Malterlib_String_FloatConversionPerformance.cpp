// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Test/Test>
#include <Mib/Test/Performance>

namespace
{
	using namespace NMib;
	using namespace NMib::NStr;

#if defined(DMibDebug) || defined(DMibSanitizerEnabled)
	static constexpr umint gc_nIterations = 2'000;
#else
	static constexpr umint gc_nIterations = 200'000;
#endif

	static constexpr umint gc_nTries = 5;

	pfp64 volatile g_Sink;

	// The benchmark baseline accumulates each digit in floating point.
	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	tf_CReturn fg_OldStrToFloatParse(tf_CData const * &_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail, tf_CPoints const *_pPoints)
	{
		tf_CReturn DestNumber = tf_CReturn::fs_Zero();
		tf_CReturn DestDecimals = tf_CReturn::fs_Zero();
		tf_CReturn DestExponent = tf_CReturn::fs_Zero();
		tf_CReturn DecimalPlace = tf_CReturn::fs_One();

		using CData = NTraits::TCUnsigned<tf_CData>;
		using CTerm = NTraits::TCUnsigned<tf_CTerm>;

		CData const *pParseStr = (CData const *)_pStr;
		CData const *pEndStr = nullptr;
		if constexpr (tf_bUseMaxLen)
			pEndStr = pParseStr + _MaxLen;
		static tf_CReturn const s_Ten = fg_Convert<tf_CReturn>(10);

		aint SearchMode = 0;
		tf_CReturn Sign = tf_CReturn::fs_One();
		tf_CReturn ExponentSign = tf_CReturn::fs_One();
		aint bFoundNum = false;

		while ((!tf_bUseMaxLen || pParseStr < pEndStr) && (tf_bUseMaxLen || (*pParseStr)))
		{
			if (_pStrTerminators)
			{
				CTerm const *pStrTerminators = (CTerm const *)_pStrTerminators;

				while (*pStrTerminators)
				{
					if ((*pParseStr) == (*pStrTerminators))
						goto Return;

					++pStrTerminators;
				}
			}

			switch (SearchMode)
			{
			case 0:
				{
					if ((*pParseStr) == '+')
						Sign = tf_CReturn::fs_One();
					else if ((*pParseStr) == '-')
						Sign = -tf_CReturn::fs_One();
					else if ((*pParseStr) == 'e' || (*pParseStr) == 'E')
					{
						SearchMode = 3;
						DestNumber = tf_CReturn::fs_One();
					}
					else if (fg_CharIsNumber((*pParseStr)))
					{
						// Rewinding to reprocess this digit could form a pointer before the input.
						SearchMode = 1;
						DestNumber *= s_Ten;
						DestNumber += fg_Convert<tf_CReturn>((*pParseStr) - '0');
						bFoundNum = true;
					}
					else
					{
						if (_pPoints)
						{
							CTerm const *pStrPoints = (CTerm const *)_pPoints;

							while (*pStrPoints)
							{
								if ((*pParseStr) == (*pStrPoints))
								{
									SearchMode = 2;
									break;
								}

								++pStrPoints;
							}
						}
						else
						{
							if ((*pParseStr) == '.')
								SearchMode = 2;
						}
						if (SearchMode == 0)
							goto Return;
					}
				}
				break;
			case 1:
				{
					if ((*pParseStr) >= '0' && (*pParseStr) <= '9')
					{
						DestNumber *= s_Ten;
						DestNumber += fg_Convert<tf_CReturn>((*pParseStr) - '0');
						bFoundNum = true;
					}
					else if ((*pParseStr) == 'e' || (*pParseStr) == 'E')
					{
						bFoundNum = false;
						SearchMode = 3;
					}
					else if (fg_CharIsWhiteSpace((*pParseStr)))
						goto Return;
					else
					{
						if (_pPoints)
						{
							CTerm const *pStrPoints = (CTerm const *)_pPoints;

							while (*pStrPoints)
							{
								if ((*pParseStr) == (*pStrPoints))
								{
									SearchMode = 2;
									break;
								}

								++pStrPoints;
							}
						}
						else
						{
							if ((*pParseStr) == '.')
								SearchMode = 2;
						}

						if (SearchMode != 2)
						{
							if (_bDontFail)
								goto Return;
							return _FailValue;
						}
					}
				}
				break;
			case 2:
				{
					if ((*pParseStr) >= '0' && (*pParseStr) <= '9')
					{
						DecimalPlace *= s_Ten;
						DestDecimals += (fg_Convert<tf_CReturn>((*pParseStr) - '0')) / DecimalPlace;
						bFoundNum = true;
					}
					else if ((*pParseStr) == 'e' || (*pParseStr) == 'E')
						SearchMode = 3;
					else if (fg_CharIsWhiteSpace((*pParseStr)))
						goto Return;
					else
					{
						if (_bDontFail)
							goto Return;
						return _FailValue;
					}
				}
				break;
			case 3:
				{
					if ((*pParseStr) >= '0' && (*pParseStr) <= '9')
					{
						DestExponent *= s_Ten;
						DestExponent += fg_Convert<tf_CReturn>((*pParseStr) - '0');
						bFoundNum = true;
					}
					else if ((*pParseStr) == '-')
						ExponentSign = -tf_CReturn::fs_One();
					else if ((*pParseStr) == '+')
						ExponentSign = tf_CReturn::fs_One();
					else if (fg_CharIsWhiteSpace((*pParseStr)))
						goto Return;
					else
					{
						if (_bDontFail)
							goto Return;
						return _FailValue;
					}
				}
				break;

			case 5:
				{
					if (!_bDontFail && !fg_CharIsWhiteSpace((*pParseStr)))
						DestNumber = _FailValue;
				}
				break;
			}

			++pParseStr;
		}

	Return:

		_pStr = (tf_CData const *)pParseStr;

		if (bFoundNum)
			return (DestNumber + DestDecimals) * s_Ten.f_Pow(DestExponent * ExponentSign) * Sign;
		else
			return _FailValue;
	}

	template <typename tf_CFloat>
	inline_never pfp64 fg_ParseOld(ch8 const *_pText)
	{
		ch8 const *pParse = _pText;
		return pfp64(fg_OldStrToFloatParse<false>(pParse, 0, tf_CFloat::fs_SNan(), (ch8 const *)nullptr, false, (ch8 const *)nullptr).f_Get());
	}

	template <typename tf_CFloat>
	inline_never pfp64 fg_ParseNew(ch8 const *_pText)
	{
		ch8 const *pParse = _pText;
		return pfp64(fg_StrToFloatParse(pParse, tf_CFloat::fs_SNan(), (ch8 const *)nullptr, false, (ch8 const *)nullptr).f_Get());
	}

	template <typename tf_FOperation>
	inline_never void fg_Measure(NTest::CTestPerformanceMeasure &_Measure, tf_FOperation const &_fOperation)
	{
		auto fMeasure = [&_fOperation]() inline_never
			{
				for (umint iIteration = 0; iIteration < gc_nIterations; ++iIteration)
					_fOperation();
			}
		;
		for (umint iTry = 0; iTry < gc_nTries; ++iTry)
		{
			DMibTestScopeMeasure(_Measure, gc_nIterations);
			fMeasure();
		}
	}

	struct CFloatConversionPerformance_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();
	};

	void CFloatConversionPerformance_Tests::f_DoTests()
	{
		DMibTestSuite(NTest::CTestCategory("Parse") << NTest::CTestGroup("Performance"))
		{
			auto fCompare = [](ch8 const *_pName, ch8 const *_pText, auto _Float)
				{
					using CFloat = decltype(_Float);
					DMibTestPath(_pName);

					// Copy the input to discourage constant folding of the parse.
					CStr Text = _pText;
					ch8 const *pText = Text.f_GetStr();

					NTest::CTestPerformanceMeasure OldMeasure("Old");
					fg_Measure
						(
							OldMeasure
							, [pText]() inline_always_lambda
							{
								g_Sink = fg_ParseOld<CFloat>(pText);
							}
						)
					;

					NTest::CTestPerformanceMeasure NewMeasure("Correctly rounded");
					fg_Measure
						(
							NewMeasure
							, [pText]() inline_always_lambda
							{
								g_Sink = fg_ParseNew<CFloat>(pText);
							}
						)
					;

					NTest::CTestPerformance PerfTest(0.0, false);
					PerfTest.f_AddBaseline(OldMeasure);
					PerfTest.f_Add(NewMeasure);
					DMibExpectTrue(PerfTest);
				}
			;

			DMibTestCategory("fp64")
			{
				fCompare("Integer", "12345", fp64());
				fCompare("ShortFraction", "123.456", fp64());
				fCompare("Tenth", "0.1", fp64());
				fCompare("Cents", "51231.03", fp64());
				fCompare("NegativeExponent", "-12.5e-3", fp64());
				fCompare("PositiveExponent", "6.02214076e23", fp64());
				fCompare("FifteenDigits", "567.35418093021", fp64());
				fCompare("FifteenDigitsExponent", "-9.60989034719935e-11", fp64());
				fCompare("SixteenDigits", "0.3333333333333333", fp64());
				fCompare("SeventeenDigits", "0.30000000000000004", fp64());
				fCompare("NineteenDigits", "567.3541809302098944", fp64());
				fCompare("Max", "1.7976931348623157e308", fp64());
				fCompare("MinNormal", "2.2250738585072014e-308", fp64());
				fCompare("Subnormal", "4.9406564584124654e-324", fp64());
				fCompare("LongMantissa", "3.14159265358979323846264338327950288", fp64());
			};

			DMibTestCategory("fp32")
			{
				fCompare("Integer", "12345", fp32());
				fCompare("ShortFraction", "123.456", fp32());
				fCompare("Tenth", "0.1", fp32());
				fCompare("NegativeExponent", "-12.5e-3", fp32());
				fCompare("PositiveExponent", "6.0221408e23", fp32());
				fCompare("NineDigits", "0.33333334", fp32());
				fCompare("SeventeenDigits", "0.30000000000000004", fp32());
				fCompare("Max", "3.4028235e38", fp32());
				fCompare("MinNormal", "1.1754944e-38", fp32());
				fCompare("Subnormal", "1e-45", fp32());
				fCompare("LongMantissa", "3.14159265358979323846264338327950288", fp32());
			};
		};
	}

	DMibTestRegister(CFloatConversionPerformance_Tests, Malterlib::String::FloatConversion);
}
