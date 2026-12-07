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

	// The baseline scales the value in floating point before extracting digits. It has no special handling for fdr.
	template <typename t_CFloat>
	struct TCOldFloatFormat
	{
		using CFormatType = typename TCStringFormatterAll<CStr::CFormat, t_CFloat>::CFormatType;
		using CSuper = typename CFormatType::CSuper;
		using CFloat = typename CFormatType::CFloat;
		using CInteger = typename CFloat::CInteger;
		using CUnsignedInteger = typename CFloat::CUnsignedInteger;
		using CChar = ch8;
		using CString = CStr;
		using COptionsFloat = typename CFormatType::COptionsFloat;

		static void fs_AddToStr(CString &_String, aint &_CurrentStrLen, COptionsFloat &_Options, CFloat const &_Number);
	};

	template <typename t_CFloat>
	void TCOldFloatFormat<t_CFloat>::fs_AddToStr(CString &_String, aint &_CurrentStrLen, COptionsFloat &_Options, CFloat const &_Number)
	{
		CFloat Number = _Number;
		bool bOptionsSign = _Options.m_bSign;
		aint SubStrStart = 0;
		if (Number.f_GetSignBits() != 0)
		{
			SubStrStart = 1;
			bOptionsSign = true;
			Number = -Number;
		}

		bool bRemoveDigits = _Options.m_bAutoRemoveDigits;
		if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_Shortest || _Options.m_FloatFormat == COptionsFloat::EFloatFormat_ShortestLowerCase)
		{
			if (_Options.m_MinDigits > 0)
				_Options.m_MinDigits = -1;
			if (_Options.m_MinDecimals > 0)
				_Options.m_MinDecimals = -1;
		}

		if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_Exponent || _Options.m_FloatFormat == COptionsFloat::EFloatFormat_ExponentLowerCase)
		{
			if (_Options.m_MinDecimals > 0)
			{
				_Options.m_MinDigits = _Options.m_MinDecimals + 1;
				_Options.m_MinDecimals = -1;
			}
			if (_Options.m_MaxDecimals > 0)
			{
				_Options.m_MaxDigits = _Options.m_MinDecimals + 1;
				_Options.m_MaxDecimals = -1;
			}
		}

		CInteger Mantissa = Number.f_GetMantissa();
		CInteger Exponent = Number.f_GetExponent();

		CUnsignedInteger FormatNumber = 0;

		aint nDigits = _Options.m_MaxDigits;
		if (nDigits < 0)
			nDigits = _Options.m_MinDigits;
		aint nDecimals = _Options.m_MaxDecimals;
		if (nDecimals < 0)
			nDecimals = _Options.m_MinDecimals;

		CInteger DecimalDisplacementFloat = 0;
		CInteger DecimalDisplacementConstFloat = 0;

		if (!Number.f_IsInvalid() && Number != CFloat::fs_Zero())
		{
			DecimalDisplacementConstFloat = ((NMib::fg_Convert<CFloat>(aint(CFloat::mc_MantissaBits)) * CFloat::fs_Log10_2() - CFloat::fs_One())).f_ToInt();

			if (nDigits > 0 && NMib::fg_Convert<CInteger>(nDigits - 1) < DecimalDisplacementConstFloat)
				DecimalDisplacementConstFloat = NMib::fg_Convert<CInteger>(nDigits - 1);
			else if (nDigits == -2)
			{
				// The baseline uses the storage width only when -2 survives the option processing above.
				DecimalDisplacementConstFloat = ((NMib::fg_Convert<CFloat>(aint(CFloat::mc_StorageBits)) * CFloat::fs_Log10_2()).f_Floor() - CFloat::fs_One()).f_ToInt();
			}
			else
			{
				// The baseline treats other negative counts, including the code for fdr, as the default precision.
				DecimalDisplacementConstFloat = ((NMib::fg_Convert<CFloat>(aint(CFloat::mc_MantissaBits)) * CFloat::fs_Log10_2() - CFloat::fs_One())).f_ToInt();
			}

			DecimalDisplacementFloat = -(Number.f_Log10().f_Floor().f_ToInt());

			if (nDecimals >= 0 && DecimalDisplacementFloat + DecimalDisplacementConstFloat > NMib::fg_Convert<CInteger>(nDecimals))
				DecimalDisplacementConstFloat = fg_Min(DecimalDisplacementConstFloat, NMib::fg_Convert<CInteger>(nDecimals) - DecimalDisplacementFloat);

			if (((Exponent < 0) || Mantissa != 0))
			{
				CInteger TempDisplacement = DecimalDisplacementConstFloat + DecimalDisplacementFloat;
				// The power of ten needed to scale a subnormal can overflow even when the scaled value is finite.
				CFloat FloatFormat = Number;
				CFloat Pow = NMib::fg_Convert<CFloat>(TempDisplacement).f_Exp10();
				if (!Pow.f_IsInfinity())
					FloatFormat *= Pow;
				else
				{
					CInteger DisplacementPerTime = TempDisplacement / 2;
					while (DisplacementPerTime != 0)
					{
						Pow = NMib::fg_Convert<CFloat>(DisplacementPerTime).f_Exp10();
						if (!Pow.f_IsInfinity())
							break;
						DisplacementPerTime /= 2;
					}
					auto Zero = CInteger(0);
					for (CInteger WholeDisplacement = TempDisplacement; WholeDisplacement > Zero;)
					{
						CInteger ThisTime = fg_Min(DisplacementPerTime, WholeDisplacement);
						FloatFormat *= NMib::fg_Convert<CFloat>(ThisTime).f_Exp10();
						WholeDisplacement -= ThisTime;
					}
				}
				FormatNumber = (FloatFormat).f_ToUnsignedIntRound();
			}
		}

		aint DecimalDisplacementConst = NMib::fg_Convert<aint>(DecimalDisplacementConstFloat);
		aint DecimalDisplacement = NMib::fg_Convert<aint>((DecimalDisplacementConstFloat + DecimalDisplacementFloat) - DecimalDisplacementConst);

		if (DecimalDisplacement > 10000)
			_Options.m_FloatFormat = COptionsFloat::EFloatFormat_Exponent;

		{
			static constexpr CChar c_NumberCharAdd = '0';
			static constexpr umint c_NumTempChar
				= ((fg_MaxConstexpr(sizeof(Exponent), sizeof(FormatNumber)) * 8) / 3) // The same buffer holds either the significand or the exponent.
				+ 1 // The exponent can include a sign.
			;
			CChar TempStr[c_NumTempChar];
			CChar *pStrPlace = TempStr + c_NumTempChar - 1;

			if (FormatNumber != 0)
			{
				while (FormatNumber != 0)
				{
					auto Modulu = FormatNumber % 10;
					FormatNumber /= 10;

					CChar InterNum = NMib::fg_Convert<CChar>(Modulu);
					*(pStrPlace--) = c_NumberCharAdd + InterNum;
				}
			}
			else
				*(pStrPlace--) = '0';

			aint nRemoved = 0;
			if (bRemoveDigits && Number != CFloat::fs_Zero())
			{
				CChar *pZero = TempStr + c_NumTempChar - 1;
				while (pZero != pStrPlace && *pZero == '0')
				{
					--pZero;
					--DecimalDisplacementConst;
					nRemoved++;
				}
			}

			aint NumberSize = aint(c_NumTempChar) - ((pStrPlace - TempStr) + 1) - nRemoved;
			aint DecimalPlacement = NumberSize - (DecimalDisplacement + DecimalDisplacementConst);

			static constexpr umint c_nNeededCharacters
				= c_NumTempChar // The output needs room for both the significand and the exponent.
				+ (sizeof(Exponent) * 8) / 3
				+ 32 // Allow room for signs, punctuation and the subnormal suffix.
			;

			static constexpr umint c_NumTempChar2 = c_nNeededCharacters;
			static constexpr umint c_NumTempCharReal = c_NumTempChar2 > 1024 ? 1 : c_NumTempChar2;

			if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_Shortest || _Options.m_FloatFormat == COptionsFloat::EFloatFormat_ShortestLowerCase)
			{
				if (DecimalPlacement < 0 || DecimalPlacement > (NumberSize + 3))
					_Options.m_FloatFormat -= 2;
			}

			umint nRealNeeded = 0;
			{
				if (bOptionsSign)
					nRealNeeded += 1;

				if (Number.f_IsNan())
					nRealNeeded += 4;
				else if (Number.f_IsInfinity())
					nRealNeeded += 3;
				else if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_Exponent || _Options.m_FloatFormat == COptionsFloat::EFloatFormat_ExponentLowerCase)
				{
					nRealNeeded += NumberSize;
					nRealNeeded += 1;
					nRealNeeded += 1;

					CInteger Exponent10 = DecimalPlacement - 1;

					if (Exponent10 != 0)
					{
						nRealNeeded += ((sizeof(Exponent) * 8) / 3);
						nRealNeeded += 1;
					}
					else
						nRealNeeded += 1;
				}
				else
				{
					if (DecimalPlacement > NumberSize)
					{
						nRealNeeded += fg_Max(NumberSize, DecimalPlacement);

						if (_Options.m_MinDecimals > 0)
						{
							nRealNeeded += 1;
							nRealNeeded += _Options.m_MinDecimals;
						}
						else if (_Options.m_MinDigits > 0)
						{
							if (_Options.m_MinDigits > DecimalPlacement)
							{
								nRealNeeded += 1;
								nRealNeeded += _Options.m_MinDigits - DecimalPlacement;
							}
						}
						else if (_Options.m_MinDecimals < 0 && _Options.m_MinDigits < 0)
							nRealNeeded += 2;
					}
					else if (DecimalPlacement < 0)
					{
						nRealNeeded += 1;
						if (NumberSize == 0)
						{
							if (_Options.m_MinDecimals > 0)
							{
								nRealNeeded += 1;
								nRealNeeded += _Options.m_MinDecimals;
							}
						}
						else
						{
							nRealNeeded += 1;
							nRealNeeded += -DecimalPlacement;
							nRealNeeded += NumberSize;

							if (_Options.m_MinDecimals >= 0)
							{
								if (_Options.m_MinDecimals > (NumberSize - DecimalPlacement))
									nRealNeeded += _Options.m_MinDecimals - (NumberSize - DecimalPlacement);
							}
							else if (_Options.m_MinDigits >= 0)
							{
								if (_Options.m_MinDigits > NumberSize)
									nRealNeeded += _Options.m_MinDigits - NumberSize;
							}
						}
					}
					else
					{
						nRealNeeded += fg_Max(DecimalPlacement, 1);
						if (_Options.m_MinDecimals > 0)
						{
							nRealNeeded += 1;
							if (NumberSize > DecimalPlacement)
								nRealNeeded += NumberSize - DecimalPlacement;
							if (_Options.m_MinDecimals > (NumberSize - DecimalPlacement))
								nRealNeeded += _Options.m_MinDecimals - (NumberSize - DecimalPlacement);
						}
						else if (_Options.m_MinDigits > 0)
						{
							if (NumberSize > DecimalPlacement || _Options.m_MinDigits > NumberSize)
							{
								nRealNeeded += 1;
								if (NumberSize > DecimalPlacement)
									nRealNeeded += NumberSize - DecimalPlacement;
								if (_Options.m_MinDigits > NumberSize)
									nRealNeeded += _Options.m_MinDigits - NumberSize;
							}
						}
						else
						{
							if (DecimalPlacement == NumberSize)
							{
								if (_Options.m_MinDecimals < 0 && _Options.m_MinDigits < 0)
									nRealNeeded += 2;
							}
							else
							{
								nRealNeeded += 1;
								if (NumberSize > DecimalPlacement)
									nRealNeeded += NumberSize - DecimalPlacement;
							}
						}
					}
				}

				if (_Options.m_bShowDenormalized && Number.f_IsDenormalized())
					nRealNeeded += 7;
			}

			CChar *pAlloc = nullptr;
			CChar TempStr2[c_NumTempCharReal];
			CChar *pDestStart;
			umint nDest = c_NumTempCharReal;
			if (nRealNeeded > c_NumTempCharReal)
			{
				nDest = nRealNeeded;
				pAlloc = pDestStart = DMibNew CChar[nRealNeeded];
			}
			else
				pDestStart = TempStr2;

			auto Cleanup = g_OnScopeExit / [&]
				{
					if (pAlloc)
						delete [] pAlloc;
				}
			;

			CChar * const pDestStartConst = pDestStart;

			CChar *pSourceStr = pStrPlace + 1;
			CChar *pDest = pDestStart;
			CChar *pDestEnd = pDest + nDest;
			(void)pDestEnd;

			auto fOutput = [&](CChar _Chararter)
				{
					DMibFastCheck(pDest < pDestEnd);
					*pDest = _Chararter;
					++pDest;
				}
			;

			if (bOptionsSign)
			{
				if (SubStrStart)
					fOutput('-');
				else
					fOutput('+');
			}

			if (Number.f_IsNan())
			{
				if (_Options.m_bShowNaN)
				{
					if (Number.f_IsQNan())
					{
						fOutput('Q');
						fOutput('N');
						fOutput('a');
						fOutput('N');
					}
					else
					{
						fOutput('S');
						fOutput('N');
						fOutput('a');
						fOutput('N');
					}
				}
				else
				{
					fOutput('0');
					fOutput('.');
					fOutput('0');
				}
			}
			else if (Number.f_IsInfinity())
			{
				if (_Options.m_bShowInf)
				{
					fOutput('I');
					fOutput('n');
					fOutput('f');
				}
				else
				{
					fOutput('0');
					fOutput('.');
					fOutput('0');
				}
			}
			else if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_Exponent || _Options.m_FloatFormat == COptionsFloat::EFloatFormat_ExponentLowerCase)
			{
				fOutput(pSourceStr[0]);

				if (NumberSize > 1)
				{
					fOutput('.');

					for (aint iDigit = 1; iDigit < NumberSize; ++iDigit)
						fOutput(pSourceStr[iDigit]);
					if (NumberSize == 0)
						fOutput('0');
				}
				if (_Options.m_FloatFormat == COptionsFloat::EFloatFormat_ExponentLowerCase)
					fOutput('e');
				else
					fOutput('E');

				CInteger Exponent10 = DecimalPlacement - 1;

				if (Exponent10 != 0)
				{
					bool bSigned = false;
					bool bSign = bOptionsSign;
					if (Exponent10 < 0)
					{
						bSign = true;
						bSigned = true;
						Exponent10 = -Exponent10;
					}

					CChar *pStrPlace = TempStr + c_NumTempChar - 1;
					while (Exponent10 != 0)
					{
						CChar InterNum = fg_Convert<CChar>(Exponent10 % 10);
						*(pStrPlace--) = c_NumberCharAdd + InterNum;

						Exponent10 /= 10;
					}

					if (bSign)
					{
						if (bSigned)
							*(pStrPlace--) = '-';
						else
							*(pStrPlace--) = '+';
					}

					aint NumberSize = c_NumTempChar - ((pStrPlace - TempStr) + 1);

					CChar *pSourceStr = pStrPlace + 1;
					for (aint iDigit = 0; iDigit < NumberSize; ++iDigit)
						fOutput(pSourceStr[iDigit]);
				}
				else
					fOutput('0');
			}
			else
			{
				if (DecimalPlacement > NumberSize)
				{
					for (aint iDigit = 0; iDigit < NumberSize; ++iDigit)
						fOutput(pSourceStr[iDigit]);
					for (aint iDigit = NumberSize; iDigit < DecimalPlacement; ++iDigit)
						fOutput('0');

					if (_Options.m_MinDecimals > 0)
					{
						fOutput('.');
						for (aint iDigit = 0; iDigit < _Options.m_MinDecimals; ++iDigit)
							fOutput('0');
					}
					else if (_Options.m_MinDigits > 0)
					{
						if (_Options.m_MinDigits > DecimalPlacement)
						{
							fOutput('.');
							for (aint iDigit = DecimalPlacement; iDigit < _Options.m_MinDigits; ++iDigit)
								fOutput('0');
						}
					}
					else if (_Options.m_MinDecimals < 0 && _Options.m_MinDigits < 0)
					{
						fOutput('.');
						fOutput('0');
					}
				}
				else if (DecimalPlacement < 0)
				{
					fOutput('0');
					if (NumberSize == 0)
					{
						if (_Options.m_MinDecimals > 0)
						{
							fOutput('.');
							for (aint iDigit = 0; iDigit < _Options.m_MinDecimals; ++iDigit)
								fOutput('0');
						}
					}
					else
					{
						fOutput('.');
						for (aint iDigit = DecimalPlacement; iDigit < 0; ++iDigit)
							fOutput('0');
						for (aint iDigit = 0; iDigit < NumberSize; ++iDigit)
							fOutput(pSourceStr[iDigit]);

						if (_Options.m_MinDecimals >= 0)
						{
							for (aint iDigit = NumberSize - DecimalPlacement; iDigit < _Options.m_MinDecimals; ++iDigit)
								fOutput('0');
						}
						else if (_Options.m_MinDigits >= 0)
						{
							for (aint iDigit = NumberSize; iDigit < _Options.m_MinDigits; ++iDigit)
								fOutput('0');
						}
					}
				}
				else
				{
					for (aint iDigit = 0; iDigit < DecimalPlacement; ++iDigit)
						fOutput(pSourceStr[iDigit]);
					if (DecimalPlacement == 0)
						fOutput('0');
					if (_Options.m_MinDecimals > 0)
					{
						fOutput('.');
						for (aint iDigit = DecimalPlacement; iDigit < NumberSize; ++iDigit)
							fOutput(pSourceStr[iDigit]);
						for (aint iDigit = NumberSize - DecimalPlacement; iDigit < _Options.m_MinDecimals; ++iDigit)
							fOutput('0');
					}
					else if (_Options.m_MinDigits > 0)
					{
						if (NumberSize > DecimalPlacement || _Options.m_MinDigits > NumberSize)
						{
							fOutput('.');
							for (aint iDigit = DecimalPlacement; iDigit < NumberSize; ++iDigit)
								fOutput(pSourceStr[iDigit]);
							for (aint iDigit = NumberSize; iDigit < _Options.m_MinDigits; ++iDigit)
								fOutput('0');
						}
					}
					else
					{
						if (DecimalPlacement == NumberSize)
						{
							if (_Options.m_MinDecimals < 0 && _Options.m_MinDigits < 0)
							{
								fOutput('.');
								fOutput('0');
							}
						}
						else
						{
							fOutput('.');
							for (aint iDigit = DecimalPlacement; iDigit < NumberSize; ++iDigit)
								fOutput(pSourceStr[iDigit]);
						}
					}
				}

				if (_Options.m_bFractionOnly)
				{
					while (*pDestStart && *pDestStart != '.')
						++pDestStart;
					if (*pDestStart == '.')
						++pDestStart;
				}
			}

			if (_Options.m_bShowDenormalized && Number.f_IsDenormalized())
			{
				fOutput('#');
				fOutput('d');
				fOutput('e');
				fOutput('n');
				fOutput('o');
				fOutput('r');
				fOutput('m');
			}
			umint nOutput = pDest - pDestStartConst;
			(void)nOutput;
			DMibFastCheck(nRealNeeded >= nOutput);

			if (_Options.m_bSimpleAlign)
				CSuper::fs_AddSubStrToStrSimple(_String, _CurrentStrLen, _Options, pDestStart, pDest - pDestStart);
			else
				CSuper::fs_AddSubStrToStr(_String, _CurrentStrLen, _Options, pDestStart, pDest - pDestStart, SubStrStart);
		}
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

		DMibTestSuite(NTest::CTestCategory("Format") << NTest::CTestGroup("Performance"))
		{
			auto fCompare = [](ch8 const *_pName, auto _Value, ch8 const *_pFormat)
				{
					using CFloat = decltype(_Value);
					using CFormatType = typename TCStringFormatterAll<CStr::CFormat, CFloat>::CFormatType;
					using COptionsFloat = typename CFormatType::COptionsFloat;

					DMibTestPath("{} {}"_f << _pFormat << _pName);

					// Prepare the options outside the timed region so the measurements exclude format parsing.
					COptionsFloat Options;
					CStr Format = _pFormat;
					if (Format.f_Find("fdb") >= 0)
						Options.m_MinDigits = -2;
					if (Format.f_Find("fdr") >= 0)
						Options.m_MinDigits = COptionsFloat::mc_MinDigitsRoundTrip;
					if (Format.f_Find("ffe") >= 0)
						Options.m_FloatFormat = COptionsFloat::EFloatFormat_ExponentLowerCase;
					if (Format.f_Find("ffs") >= 0)
						Options.m_FloatFormat = COptionsFloat::EFloatFormat_ShortestLowerCase;
					if (Format.f_Find("fm3") >= 0)
						Options.m_MaxDigits = 3;
					if (Format.f_Find("fn2") >= 0)
						Options.m_MaxDecimals = 2;
					if (Format.f_Find("fe2") >= 0)
						Options.m_MinDecimals = 2;
					if (Format.f_Find("fa0") >= 0)
						Options.m_bAutoRemoveDigits = false;

					CStr NewText;
					aint NewLength = 0;
					CFormatType::fs_AddToStrStatic(NewText, NewLength, _Value, Options);
					DMibExpect(NewText, ==, CStr(CStr::CFormat(_pFormat) << _Value));

					NTest::CTestPerformanceMeasure OldMeasure("Old");
					fg_Measure
						(
							OldMeasure
							, [&]() inline_always_lambda
							{
								// The baseline modifies its options, so each iteration needs a fresh copy.
								COptionsFloat OldOptions = Options;
								CStr Text;
								aint Length = 0;
								TCOldFloatFormat<CFloat>::fs_AddToStr(Text, Length, OldOptions, _Value);
								g_Sink = pfp64(Length);
							}
						)
					;

					NTest::CTestPerformanceMeasure NewMeasure("Exact");
					fg_Measure
						(
							NewMeasure
							, [&]() inline_always_lambda
							{
								CStr Text;
								aint Length = 0;
								CFormatType::fs_AddToStrStatic(Text, Length, _Value, Options);
								g_Sink = pfp64(Length);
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
				for (ch8 const *pFormat : {"{}", "{fdb}", "{fdr}", "{ffe}", "{ffs}", "{fm3}", "{fn2}", "{fe2}", "{fa0}", "{ffs,fn2}", "{ffe,fn2}"})
				{
					fCompare("Tenth", fp64(0.1), pFormat);
					fCompare("TenthPlusFifth", fp64(0.1) + fp64(0.2), pFormat);
					fCompare("Third", fp64(1.0 / 3.0), pFormat);
					fCompare("Integer", fp64(123456.0), pFormat);
					fCompare("Cents", fp64(51231.03), pFormat);
					fCompare("Small", fp64(1.5e-7), pFormat);
					fCompare("Large", fp64(6.02214076e23), pFormat);
					fCompare("Max", fp64::fs_LimitMax(), pFormat);
					fCompare("MinNormal", fp64(2.2250738585072014e-308), pFormat);
					fCompare("Subnormal", fp64(4.9406564584124654e-324), pFormat);
					fCompare("Zero", fp64(0.0), pFormat);
				}
			};

			DMibTestCategory("fp32")
			{
				for (ch8 const *pFormat : {"{}", "{fdb}", "{fdr}", "{ffe}", "{ffs}", "{fm3}", "{fn2}"})
				{
					fCompare("Tenth", fp32(0.1f), pFormat);
					fCompare("Third", fp32(1.0f / 3.0f), pFormat);
					fCompare("Integer", fp32(123456.0f), pFormat);
					fCompare("Max", fp32::fs_LimitMax(), pFormat);
					fCompare("MinNormal", fp32(1.17549435e-38f), pFormat);
				}
			};
		};
	}

	DMibTestRegister(CFloatConversionPerformance_Tests, Malterlib::String::FloatConversion);
}
