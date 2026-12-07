// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr::NPrivate
{
	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CTerm>
	inline_always bool fg_StrFloatParseIsEnd(tf_CData const *_pCharacter, tf_CData const *_pEnd, tf_CTerm const *_pTerminators)
	{
		if constexpr (tf_bUseMaxLen)
		{
			if (_pCharacter >= _pEnd)
				return true;
		}
		else
		{
			if (!*_pCharacter)
				return true;
		}

		if (_pTerminators)
		{
			for (tf_CTerm const *pTerminator = _pTerminators; *pTerminator; ++pTerminator)
			{
				if (*_pCharacter == *pTerminator)
					return true;
			}
		}

		return false;
	}

	template <typename tf_CData, typename tf_CPoints>
	inline_always bool fg_StrFloatParseIsPoint(tf_CData _Character, tf_CPoints const *_pPoints)
	{
		if (!_pPoints)
			return _Character == '.';

		for (tf_CPoints const *pPoint = _pPoints; *pPoint; ++pPoint)
		{
			if (_Character == *pPoint)
				return true;
		}

		return false;
	}

	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_never auto fg_StrToFloatParseGeneral
		(
			tf_CData const * &_pStr
			, tf_CData const *_pEnd
			, tf_CReturn _FailValue
			, tf_CTerm const *_pStrTerminators
			, bool _bDontFail
			, tf_CPoints const *_pPoints
			, bool _bDigitTerminators
		)
		-> tf_CReturn
	{
		tf_CData const *pParseStr = _pStr;

		auto fIsEnd = [&](tf_CData const *_pCharacter)
			{
				return fg_StrFloatParseIsEnd<tf_bUseMaxLen>(_pCharacter, _pEnd, _pStrTerminators);
			}
		;

		auto fIsDigit = [](tf_CData _Character)
			{
				return _Character >= '0' && _Character <= '9';
			}
		;

		tf_CData const ImplicitOne = '1';
		tf_CData const *pInteger = nullptr;
		tf_CData const *pIntegerEnd = nullptr;
		tf_CData const *pFraction = nullptr;
		tf_CData const *pFractionEnd = nullptr;
		uint64 Digits = 0;
		int64 nTaken = 0;
		int64 Exponent10 = 0;
		bool bNegative = false;
		bool bNegativeExponent = false;

		aint SearchMode = 0;
		bool bFoundNum = false;

		auto fReadDigits = [&]()
			{
				if (!_bDigitTerminators)
				{
					fg_StrReadDecimalDigits<tf_bUseMaxLen>(pParseStr, _pEnd, Digits, nTaken);
					return;
				}

				do
				{
					if (nTaken < CStrDecimalMantissa::mc_nMaxDigits)
					{
						Digits = Digits * 10 + uint64((*pParseStr) - '0');
						++nTaken;
					}
					++pParseStr;
				}
				while ((!tf_bUseMaxLen || pParseStr < _pEnd) && fIsDigit(*pParseStr) && !fIsEnd(pParseStr));
			}
		;

		while (!fIsEnd(pParseStr))
		{
			switch (SearchMode)
			{
			case 0:
				{
					if ((*pParseStr) == '+')
						bNegative = false;
					else if ((*pParseStr) == '-')
						bNegative = true;
					else if ((*pParseStr) == 'e' || (*pParseStr) == 'E')
					{
						SearchMode = 3;
						pInteger = &ImplicitOne;
						pIntegerEnd = &ImplicitOne + 1;
						Digits = 1;
						nTaken = 1;
					}
					else if (fg_CharIsNumber((*pParseStr)))
					{
						SearchMode = 1;
						pInteger = pParseStr;
						fReadDigits();
						pIntegerEnd = pParseStr;
						bFoundNum = true;
						continue;
					}
					else if (fg_StrFloatParseIsPoint(*pParseStr, _pPoints))
					{
						SearchMode = 2;
						pFraction = pFractionEnd = pParseStr + 1;
					}
					else
						goto Return;
				}
				break;
			case 1:
				// Search Pre number
				{
					if (fIsDigit(*pParseStr))
					{
						fReadDigits();
						pIntegerEnd = pParseStr;
						bFoundNum = true;
						continue;
					}
					else if ((*pParseStr) == 'e' || (*pParseStr) == 'E')
					{
						bFoundNum = false;
						SearchMode = 3;
					}
					else if (fg_CharIsWhiteSpace((*pParseStr)))
						goto Return;
					else if (fg_StrFloatParseIsPoint(*pParseStr, _pPoints))
					{
						SearchMode = 2;
						pFraction = pFractionEnd = pParseStr + 1;
					}
					else
					{
						if (_bDontFail)
							goto Return;
						return _FailValue;
					}
				}
				break;
			case 2:
				// Post
				{
					if (fIsDigit(*pParseStr))
					{
						fReadDigits();
						pFractionEnd = pParseStr;
						bFoundNum = true;
						continue;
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
				// Exponent
				{
					if (fIsDigit(*pParseStr))
					{
						if (Exponent10 <= gc_StrFloatMaxExponent10 / 10)
							Exponent10 = Exponent10 * 10 + ((*pParseStr) - '0');
						else
							Exponent10 = gc_StrFloatMaxExponent10;
						bFoundNum = true;
					}
					else if ((*pParseStr) == '-')
						bNegativeExponent = true;
					else if ((*pParseStr) == '+')
						bNegativeExponent = false;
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
			}

			++pParseStr;
		}

	Return:

		_pStr = pParseStr;

		if (!bFoundNum)
			return _FailValue;

		return fg_StrDecimalValueToFloat<tf_CReturn>(Digits, pInteger, pIntegerEnd, pFraction, pFractionEnd, bNegativeExponent ? -Exponent10 : Exponent10, bNegative);
	}
}

namespace NMib::NStr
{
	// The general parser accepts repeated signs and uses the last sign in each part. A leading 'e' or 'E' implies a significand of
	// 1. For example, "-e2" means -100 and "1e5-" means 1e-5. A terminator or whitespace can end a number. Other unexpected
	// characters cause failure unless _bDontFail allows a numeric prefix. Use fg_StrDecimalToFloat to require a complete decimal.
	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail, tf_CPoints const *_pPoints)
	{
		using CData = NTraits::TCUnsigned<tf_CData>;
		using CTerm = NTraits::TCUnsigned<tf_CTerm>;
		using CPoints = NTraits::TCUnsigned<tf_CPoints>;

		CData const *pStart = (CData const *)_pStr;
		CData const *pEnd = nullptr;
		if constexpr (tf_bUseMaxLen)
			pEnd = pStart + _MaxLen;

		CTerm const *pTerminators = (CTerm const *)_pStrTerminators;
		CPoints const *pPoints = (CPoints const *)_pPoints;

		auto fIsEnd = [&](CData const *_pCharacter) inline_always_lambda
			{
				return NPrivate::fg_StrFloatParseIsEnd<tf_bUseMaxLen>(_pCharacter, pEnd, pTerminators);
			}
		;

		auto fIsDigit = [](CData _Character)
			{
				return _Character >= '0' && _Character <= '9';
			}
		;

		// The fast digit reader skips whole runs of digits, so it would miss a terminator inside a run.
		bool bDigitTerminators = false;
		if (pTerminators)
		{
			for (CTerm const *pTerminator = pTerminators; *pTerminator; ++pTerminator)
				bDigitTerminators = bDigitTerminators || fIsDigit(CData(*pTerminator));
		}

		if (!bDigitTerminators)
		{
			CData const *pParse = pStart;
			bool bNegative = false;
			if (!fIsEnd(pParse) && (*pParse == '-' || *pParse == '+'))
			{
				bNegative = *pParse == '-';
				++pParse;
			}

			uint64 Digits = 0;
			int64 nTaken = 0;
			CData const *pInteger = pParse;
			NPrivate::fg_StrReadDecimalDigits<tf_bUseMaxLen>(pParse, pEnd, Digits, nTaken);
			CData const *pIntegerEnd = pParse;

			// A custom decimal point can also be a sign, an exponent marker or whitespace. Match the precedence in
			// fg_StrToFloatParseGeneral on each side of the first digit.
			CData const *pFraction = pParse;
			CData const *pFractionEnd = pParse;
			if
			(
				!fIsEnd(pParse)
				&& *pParse != 'e'
				&& *pParse != 'E'
				&& (pInteger == pIntegerEnd ? *pParse != '+' && *pParse != '-' : !fg_CharIsWhiteSpace(*pParse))
				&& NPrivate::fg_StrFloatParseIsPoint(*pParse, pPoints)
			)
			{
				++pParse;
				pFraction = pParse;
				NPrivate::fg_StrReadDecimalDigits<tf_bUseMaxLen>(pParse, pEnd, Digits, nTaken);
				pFractionEnd = pParse;
			}

			bool bValid = pInteger != pIntegerEnd || pFraction != pFractionEnd;

			int64 Exponent10 = 0;
			if (bValid && !fIsEnd(pParse) && (*pParse == 'e' || *pParse == 'E'))
			{
				++pParse;
				bool bNegativeExponent = false;
				if (!fIsEnd(pParse) && (*pParse == '-' || *pParse == '+'))
				{
					bNegativeExponent = *pParse == '-';
					++pParse;
				}

				if (fIsEnd(pParse) || !fIsDigit(*pParse))
					bValid = false;
				else
				{
					do
					{
						if (Exponent10 <= NPrivate::gc_StrFloatMaxExponent10 / 10)
							Exponent10 = Exponent10 * 10 + (*pParse - '0');
						else
							Exponent10 = NPrivate::gc_StrFloatMaxExponent10;
						++pParse;
					}
					while ((!tf_bUseMaxLen || pParse < pEnd) && fIsDigit(*pParse));
				}

				if (bNegativeExponent)
					Exponent10 = -Exponent10;
			}

			if (bValid && (fIsEnd(pParse) || fg_CharIsWhiteSpace(*pParse)))
			{
				_pStr = (tf_CData const *)pParse;
				return NPrivate::fg_StrDecimalValueToFloat<tf_CReturn>(Digits, pInteger, pIntegerEnd, pFraction, pFractionEnd, Exponent10, bNegative);
			}
		}

		CData const *pParse = pStart;
		tf_CReturn Value = NPrivate::fg_StrToFloatParseGeneral<tf_bUseMaxLen>(pParse, pEnd, _FailValue, pTerminators, _bDontFail, pPoints, bDigitTerminators);
		_pStr = (tf_CData const *)pParse;
		return Value;
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail, tf_CPoints const *_pPoints)
	{
		return fg_StrToFloatParse<false>(_pStr, 0, _FailValue, _pStrTerminators, _bDontFail, _pPoints);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail, tf_CPoints const *_pPoints)
	{
		return fg_StrToFloatParse<true>(_pStr, _MaxLen, _FailValue, _pStrTerminators, _bDontFail, _pPoints);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, _bDontFail, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, true, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _MaxLen, _FailValue, _pStrTerminators, true, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, (ch8 const *)nullptr, true, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, _bDontFail, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, true, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, (ch8 const *)nullptr, true, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, false, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _MaxLen, _FailValue, _pStrTerminators, false, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, tf_CReturn _FailValue)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, (ch8 const *)nullptr, false, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParseExact(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, _pStrTerminators, false, (ch8 const *)nullptr);
	}

	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatParseExact(tf_CData const * &_pStr, tf_CReturn _FailValue)
	{
		return fg_StrToFloatParse(_pStr, _FailValue, (ch8 const *)nullptr, false, (ch8 const *)nullptr);
	}
}
