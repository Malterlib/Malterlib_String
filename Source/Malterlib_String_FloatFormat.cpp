// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

namespace NMib::NStr::NPrivate
{
	namespace
	{
		constexpr int64 gc_MinInt64 = TCLimitsInt<int64>::mc_Min;
		constexpr int64 gc_MaxInt64 = TCLimitsInt<int64>::mc_Max;

		// The absolute margin around one half counts units of 2^-64 in the fractional part.
		constexpr uint64 gc_RoundedDigitsMargin = 8;

		// Within the exact range we can resolve an uncertain result by comparing integers, so a single working precision suffices.
		constexpr int64 gc_BigRoundingGuardBits = 96;

		constexpr int64 gc_FixedNotationMinExponent10 = -10000;

		void fg_SetZero(int64 _Position, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
		{
			o_pDigits[0] = '0';
			o_Digits.m_nDigits = 1;
			o_Digits.m_Exponent10 = _Position;
			o_Digits.m_bZero = true;
		}

		// The caller has already narrowed the scaled value to a neighborhood of a half. Test whether twice that value is an integer.
		bool fg_IsHalfway(uint64 _Significand, int64 _Exponent2, int64 _Power)
		{
			if (_Exponent2 + 1 + _Power + int64(fg_GetLowestBitSet(_Significand)) < 0)
				return false;

			if (_Power >= 0)
				return true;

			if (-_Power >= int64(CStrPowersOfFiveInverse64::mc_nPowers))
				return false;

			return _Significand * gc_StrPowersOfFiveInverse64.m_Inverses[-_Power] <= gc_StrPowersOfFiveInverse64.m_MaxQuotients[-_Power];
		}

		// Compare _Significand * 2^_Exponent2 with (_Integer + 1/2) * 10^_Position without rounding either side.
		template <typename tf_CBig>
		aint fg_CompareWithMidpoint(tf_CBig const &_Significand, int64 _Exponent2, tf_CBig const &_Integer, int64 _Position)
		{
			using CLimb = typename tf_CBig::CLimb;

			tf_CBig Left = _Significand;
			tf_CBig Right = _Integer;
			Right.f_ShiftLeft(1);
			Right.f_Add(CLimb(1));

			if (_Position >= 0)
				Right.f_MultiplyPow5(uint64(_Position));
			else
				Left.f_MultiplyPow5(uint64(-_Position));

			int64 Exponent2 = _Exponent2 + 1 - _Position;
			if (Exponent2 >= 0)
				Left.f_ShiftLeft(umint(Exponent2));
			else
				Right.f_ShiftLeft(umint(-Exponent2));

			return tf_CBig::fs_Compare(Left, Right);
		}

		// Write exactly _nDigits characters, including leading zeros. The caller must allow for a carry.
		template <typename tf_CBig>
		void fg_WriteDecimalDigits(tf_CBig &&_Value, ch8 *o_pDigits, umint _nDigits)
		{
			ch8 *pDigit = o_pDigits + _nDigits;
			while (pDigit != o_pDigits)
			{
				uint32 Chunk = _Value.f_DivideSmall(1000000000);
				for (umint iDigit = 0; iDigit < 9 && pDigit != o_pDigits; ++iDigit)
				{
					*--pDigit = ch8('0' + Chunk % 10);
					Chunk /= 10;
				}
			}
		}

		// The highest set bit narrows the decimal exponent to two candidates. At the boundary, equality with the high word suffices
		// only when the power of ten is exact in 64 bits. Negative powers and powers above 10^27 have a nonzero tail.
		inline_always int64 fg_Exponent10(uint64 _Normalized, int64 _TopExponent2)
		{
			int64 Exponent10 = fg_StrFloorLog10Pow2(_TopExponent2);
			int64 Above = Exponent10 + 1;
			int64 AboveExponent2 = fg_StrFloorLog2Pow10(Above);
			bool bAbove = _TopExponent2 > AboveExponent2;
			if (_TopExponent2 == AboveExponent2)
			{
				uint64 AboveHigh = gc_StrPowersOfFive.m_Values[umint(Above - gc_StrSmallestPowerOfFive) * 2];
				bAbove = (Above >= 0 && Above <= 27) ? _Normalized >= AboveHigh : _Normalized > AboveHigh;
			}
			return Exponent10 + (bAbove ? 1 : 0);
		}
	}

	namespace
	{
		// Round the nonzero magnitude _Significand * 2^_Exponent2 to at most _nDigits significant digits, stopping at _MinPosition if
		// that is coarser. Ties round away from zero. The caller must check the table range and request between 1 and 19 digits. If
		// the approximation leaves rounding uncertain, check for an exact tie. Return false without writing digits if that check fails.
		template <bool tf_bNativeProducts>
		inline_always bool fg_RoundedDigits64(uint64 _Significand, int64 _Exponent2, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
		{
			auto fMultiply = [](uint64 _Left, uint64 _Right) inline_always_lambda
				{
					if constexpr (tf_bNativeProducts)
						return fg_StrMultiply128(_Left, _Right);
					else
						return fg_StrMultiply128Pieces(_Left, _Right);
				}
			;

			int LeadingZeros = 63 - int(fg_GetHighestBitSet(_Significand));
			uint64 Normalized = _Significand << LeadingZeros;
			int64 TopExponent2 = _Exponent2 + 63 - LeadingZeros;

			int64 Exponent10 = fg_Exponent10(Normalized, TopExponent2);

			int64 Position = fg_Max(Exponent10 - _nDigits + 1, _MinPosition);
			int64 nDigits = Exponent10 - Position + 1;
			if (nDigits < 0)
			{
				fg_SetZero(Position, o_pDigits, o_Digits);
				return true;
			}

			int64 Power = -Position;
			uint64 const *pPower = gc_StrPowersOfFive.m_Values + umint(Power - gc_StrSmallestPowerOfFive) * 2;
			CStrProduct128 High = fMultiply(Normalized, pPower[0]);
			CStrProduct128 Low = fMultiply(Normalized, pPower[1]);
			uint64 Word0 = Low.m_Low;
			uint64 Word1 = High.m_Low + Low.m_High;
			uint64 Word2 = High.m_High + (Word1 < Low.m_High ? 1 : 0);

			// Use the exponent of the normalizing shift and of the table entry to locate the binary point in the product.
			int64 Shift = 190 - TopExponent2 - fg_StrFloorLog2Pow10(Power);
			uint64 Integer;
			uint64 Fraction;
			if (Shift >= 128)
			{
				int Bits = int(Shift - 128);
				if (Bits >= 64)
				{
					Integer = 0;
					Fraction = Word2 >> (Bits - 64);
				}
				else
				{
					Integer = Word2 >> Bits;
					Fraction = Bits == 0 ? Word1 : (Word2 << (64 - Bits)) | (Word1 >> Bits);
				}
			}
			else
			{
				// Only a shift of 127 reaches the low word of the product.
				Integer = (Word2 << 1) | (Word1 >> 63);
				Fraction = (Word1 << 1) | (Word0 >> 63);
			}

			// The margin covers table error and truncation of the fractional part. Near a half, use the exact tie check before falling back.
			constexpr uint64 c_Half = uint64(1) << 63;
			bool bRoundUp;
			if (Fraction > c_Half + gc_RoundedDigitsMargin)
				bRoundUp = true;
			else if (Fraction < c_Half - gc_RoundedDigitsMargin)
				bRoundUp = false;
			else if (fg_IsHalfway(_Significand, _Exponent2, Power))
				bRoundUp = true;
			else
				return false;

			uint64 Rounded = Integer + (bRoundUp ? 1 : 0);
			if (Rounded == 0)
			{
				fg_SetZero(Position, o_pDigits, o_Digits);
				return true;
			}

			if (Rounded >= gc_StrPowersOfTen64[nDigits])
			{
				if (nDigits == _nDigits)
				{
					Rounded /= 10;
					++Position;
				}
				else
					++nDigits;
			}

			fg_StrWriteDecimalDigits(Rounded, o_pDigits + nDigits);
			o_Digits.m_nDigits = aint(nDigits);
			o_Digits.m_Exponent10 = Position + nDigits - 1;
			o_Digits.m_bZero = false;
			return true;
		}
	}

	template <bool tf_bNativeProducts>
	bool fg_StrFloatRoundedDigits64(uint64 _Significand, int64 _Exponent2, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
	{
		return fg_RoundedDigits64<tf_bNativeProducts>(_Significand, _Exponent2, _nDigits, _MinPosition, o_pDigits, o_Digits);
	}

	template bool fg_StrFloatRoundedDigits64<true>(uint64, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &);
	template bool fg_StrFloatRoundedDigits64<false>(uint64, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &);

	// Round a positive magnitude to the coarser of the significant digit limit and _MinPosition. Reserve _nDigits + 1 characters
	// for a possible carry. Within the exact range, compare against the midpoint directly if the approximation leaves any doubt.
	// Beyond that range, double the guard bits on each retry. If the first attempt at or above gc_StrFloatApproximateMaxExtraBits
	// still leaves the comparison uncertain, use the approximation and set *o_pDecided to false when supplied.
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
	{
		using CLimb = typename tf_CBig::CLimb;

		if (o_pDecided)
			*o_pDecided = true;

		int64 TopExponent2 = _Exponent2 + int64(_Significand.f_GetBitLength()) - 1;
		bool bExactRange = TopExponent2 <= gc_StrFloatMaxExactExponent2 && TopExponent2 >= -gc_StrFloatMaxExactExponent2;

		// The estimate can be up to two below the true decimal exponent. Allow room for the extra digits until the scale is corrected.
		int64 Exponent10 = fg_StrFloorLog10Pow2Estimate(TopExponent2);
		int64 const ScaledPosition = Exponent10 - _nDigits + 1 >= _MinPosition ? Exponent10 - _nDigits + 1 : _MinPosition;
		if (Exponent10 - ScaledPosition + 1 < -2)
		{
			fg_SetZero(ScaledPosition, o_pDigits, o_Digits);
			return;
		}

		int64 nIntegerBits = ((_nDigits + 3) * 10) / 3 + 1;
		tf_CBig Limit;
		Limit.f_Set(1);
		Limit.f_MultiplyPow10(uint64(_nDigits));

		tf_CBig Scaled;
		int64 Position = ScaledPosition;
		int64 nFractionBits = 0;
		bool bDecided = false;
		for (int64 nGuardBits = bExactRange ? gc_BigRoundingGuardBits : _nGuardBits;; nGuardBits *= 2)
		{
			nFractionBits = nGuardBits + 2;
			TCStrBigPowerOfTen<tf_CBig> PowerOfTen;
			PowerOfTen.f_Set(-ScaledPosition, nIntegerBits + nGuardBits + 2);
			int64 ErrorBits = PowerOfTen.f_Scale(_Significand, _Exponent2, nFractionBits, Scaled);

			// Correct the decimal position before rounding. Each division by ten also divides the previous error by ten and may discard a
			// fraction of one unit.
			Position = ScaledPosition;
			while (tf_CBig::fs_CompareShifted(Scaled, Limit, umint(nFractionBits)) >= 0)
			{
				uint32 Remainder = Scaled.f_DivideSmall(10);
				if (ErrorBits >= 0)
					ErrorBits = fg_Max(ErrorBits, int64(1));
				else if (Remainder != 0)
					ErrorBits = 0;
				++Position;
			}

			bDecided = ErrorBits < 0 || Scaled.f_HasMixedBits(umint(ErrorBits), umint(nFractionBits - 1));
			if (bDecided || bExactRange || nGuardBits >= gc_StrFloatApproximateMaxExtraBits)
				break;
		}

		tf_CBig Integer = Scaled;
		Integer.f_ShiftRight(umint(nFractionBits));

		bool bRoundUp;
		if (bDecided || !bExactRange)
			bRoundUp = Scaled.f_GetBit(umint(nFractionBits - 1));
		else
			bRoundUp = fg_CompareWithMidpoint(_Significand, _Exponent2, Integer, Position) >= 0;

		if (o_pDecided)
			*o_pDecided = bDecided || bExactRange;

		if (bRoundUp)
			Integer.f_Add(CLimb(1));

		if (Integer.f_IsZero())
		{
			fg_SetZero(Position, o_pDigits, o_Digits);
			return;
		}

		// A carry can produce 10^_nDigits. Leave space for the leading one before removing any excess trailing zero.
		umint nMaxDigits = umint(_nDigits) + 1;
		fg_WriteDecimalDigits(fg_Move(Integer), o_pDigits, nMaxDigits);
		umint iFirst = 0;
		while (o_pDigits[iFirst] == '0')
			++iFirst;

		umint nDigits = nMaxDigits - iFirst;
		for (umint iDigit = 0; iDigit < nDigits; ++iDigit)
			o_pDigits[iDigit] = o_pDigits[iFirst + iDigit];

		if (int64(nDigits) > _nDigits)
		{
			--nDigits;
			++Position;
		}

		o_Digits.m_nDigits = aint(nDigits);
		o_Digits.m_Exponent10 = Position + int64(nDigits) - 1;
		o_Digits.m_bZero = false;
	}

	template void fg_StrBigRoundedDigits<CStrBigUnsigned32>(CStrBigUnsigned32 const &, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &, int64, bool *);
#ifdef DMibPCanDo_uint128
	template void fg_StrBigRoundedDigits<CStrBigUnsigned64>(CStrBigUnsigned64 const &, int64, int64, int64, ch8 *, CStrFloatDecimalDigits &, int64, bool *);
#endif

	namespace
	{
		inline_never void fg_BigRoundedDigits(CStrFloatValue const &_Value, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
		{
			if (_Value.m_pSignificand)
			{
				fg_StrBigRoundedDigits(*_Value.m_pSignificand, _Value.m_Exponent2, _nDigits, _MinPosition, o_pDigits, o_Digits, gc_StrFloatApproximateExtraBits, nullptr);
				return;
			}

			CStrBigUnsigned Significand;
			Significand.f_Set(_Value.m_Significand);
			fg_StrBigRoundedDigits(Significand, _Value.m_Exponent2, _nDigits, _MinPosition, o_pDigits, o_Digits, gc_StrFloatApproximateExtraBits, nullptr);
		}

		inline_always void fg_RoundedDigits(CStrFloatValue const &_Value, CStrFloatType const &_Type, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
		{
			if (!_Value.m_pSignificand && _Type.m_bFastRounding && _nDigits <= gc_StrFloatMaxFastRoundedDigits)
			{
				if (fg_RoundedDigits64<true>(_Value.m_Significand, _Value.m_Exponent2, _nDigits, _MinPosition, o_pDigits, o_Digits))
					return;
			}

			fg_BigRoundedDigits(_Value, _nDigits, _MinPosition, o_pDigits, o_Digits);
		}
	}

	// _Value must be finite and nonzero. Allow _nDigits + 1 characters for the result.
	void fg_StrFloatRoundedDigits(CStrFloatValue const &_Value, CStrFloatType const &_Type, int64 _nDigits, int64 _MinPosition, ch8 *o_pDigits, CStrFloatDecimalDigits &o_Digits)
	{
		fg_RoundedDigits(_Value, _Type, _nDigits, _MinPosition, o_pDigits, o_Digits);
	}

	namespace
	{
		struct CDigitOptions
		{
			int64 m_MinDigits = -1;
			int64 m_MaxDigits = -1;
			int64 m_MinDecimals = -1;
			int64 m_MaxDecimals = -1;
			bool m_bBigDigits = false;
			bool m_bRemoveTrailingZeros = true;
		};

		struct CDigits
		{
			ch8 const *m_pDigits = nullptr;
			int64 m_nDigits = 0;
			int64 m_DecimalPlacement = 0; // If negative, its magnitude counts zeros between the decimal point and the first stored digit.
			int64 m_RoundingPosition = 0; // Rounding these digits again requires this position or a coarser one.
			bool m_bRoundTrip = false;
			bool m_bZero = false;
		};

		// Constant copy sizes let the compiler inline short copies. The first and last blocks may overlap because each writes the same
		// source bytes to the overlap.
		inline_always void fg_CopyText(ch8 *o_pDestination, ch8 const *_pSource, umint _Length)
		{
			if (_Length > 32)
				NMemory::fg_MemCopy(o_pDestination, _pSource, _Length);
			else if (_Length > 16)
			{
				NMemory::fg_MemCopy(o_pDestination, _pSource, 8);
				NMemory::fg_MemCopy(o_pDestination + 8, _pSource + 8, 8);
				NMemory::fg_MemCopy(o_pDestination + _Length - 16, _pSource + _Length - 16, 8);
				NMemory::fg_MemCopy(o_pDestination + _Length - 8, _pSource + _Length - 8, 8);
			}
			else if (_Length >= 8)
			{
				NMemory::fg_MemCopy(o_pDestination, _pSource, 8);
				NMemory::fg_MemCopy(o_pDestination + _Length - 8, _pSource + _Length - 8, 8);
			}
			else if (_Length >= 4)
			{
				NMemory::fg_MemCopy(o_pDestination, _pSource, 4);
				NMemory::fg_MemCopy(o_pDestination + _Length - 4, _pSource + _Length - 4, 4);
			}
			else if (_Length >= 2)
			{
				NMemory::fg_MemCopy(o_pDestination, _pSource, 2);
				NMemory::fg_MemCopy(o_pDestination + _Length - 2, _pSource + _Length - 2, 2);
			}
			else if (_Length == 1)
				*o_pDestination = *_pSource;
		}

		constexpr ch8 gc_Zeros[32] =
			{
				'0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
				, '0'
			}
		;

		void fg_FillLongZeros(ch8 *o_pDestination, umint _Length)
		{
			for (umint iCharacter = 0; iCharacter < _Length; ++iCharacter)
				o_pDestination[iCharacter] = '0';
		}

		inline_always void fg_FillZeros(ch8 *o_pDestination, umint _Length)
		{
			if (_Length <= 32)
				fg_CopyText(o_pDestination, gc_Zeros, _Length);
			else
				fg_FillLongZeros(o_pDestination, _Length);
		}

		// The writer counts the full length even when a block does not fit. The count saturates at the largest umint.
		struct CTextWriter
		{
			inline_always void f_Add(ch8 _Character);
			inline_always void f_AddText(ch8 const *_pText, int64 _Length);
			inline_always void f_AddZeros(int64 _Count);
			void f_AddInteger(uint64 _Value);
			void f_KeepFraction();

			ch8 *m_pText = nullptr;
			umint m_Capacity = 0;
			umint m_Length = 0;
			umint m_iPoint = TCLimitsInt<umint>::mc_Max; // Only fixed notation records the position of the point.
		};

		inline_always void CTextWriter::f_Add(ch8 _Character)
		{
			if (m_Length < m_Capacity)
				m_pText[m_Length] = _Character;
			if (m_Length != TCLimitsInt<umint>::mc_Max)
				++m_Length;
		}

		inline_always void CTextWriter::f_AddText(ch8 const *_pText, int64 _Length)
		{
			if (_Length <= 0)
				return;

			umint Length = uint64(_Length) > uint64(TCLimitsInt<umint>::mc_Max) ? TCLimitsInt<umint>::mc_Max : umint(_Length);
			if (m_Length <= m_Capacity && Length <= m_Capacity - m_Length)
			{
				if (_pText)
					fg_CopyText(m_pText + m_Length, _pText, Length);
				else
					fg_FillZeros(m_pText + m_Length, Length);
			}

			m_Length = Length <= TCLimitsInt<umint>::mc_Max - m_Length ? m_Length + Length : TCLimitsInt<umint>::mc_Max;
		}

		inline_always void CTextWriter::f_AddZeros(int64 _Count)
		{
			f_AddText(nullptr, _Count);
		}

		void CTextWriter::f_AddInteger(uint64 _Value)
		{
			aint nDigits = _Value != 0 ? fg_StrDecimalDigitCount(_Value) : 1;
			if (m_Length <= m_Capacity && umint(nDigits) <= m_Capacity - m_Length)
				fg_StrWriteDecimalDigits(_Value, m_pText + m_Length + nDigits);
			m_Length = umint(nDigits) <= TCLimitsInt<umint>::mc_Max - m_Length ? m_Length + umint(nDigits) : TCLimitsInt<umint>::mc_Max;
		}

		// When the full text does not fit, keep its length so the caller can retry with room for the integer part and the point. Only
		// then can we move the fraction to the start of the buffer.
		void CTextWriter::f_KeepFraction()
		{
			if (m_Length > m_Capacity)
				return;

			umint nSkipped = m_iPoint == TCLimitsInt<umint>::mc_Max ? m_Length : m_iPoint + 1;
			NMemory::fg_MemMove(m_pText, m_pText + nSkipped, m_Length - nSkipped);
			m_Length -= nSkipped;
		}

		int64 fg_SaturatingIncrement(int64 _Value)
		{
			return _Value < gc_MaxInt64 ? _Value + 1 : _Value;
		}

		// The mantissa has one digit before the point. Convert fn to a significant digit limit and keep the tighter of fn and fm.
		void fg_CountExponentDecimals(CDigitOptions &o_Options)
		{
			if (o_Options.m_MaxDecimals < 0)
				return;

			if (o_Options.m_MaxDigits <= 0 || o_Options.m_MaxDecimals < o_Options.m_MaxDigits - 1)
				o_Options.m_MaxDigits = fg_SaturatingIncrement(o_Options.m_MaxDecimals);
			o_Options.m_MaxDecimals = -1;
		}

		bool fg_IsExponentNotation(CDigits const &_Digits)
		{
			if (_Digits.m_bZero)
				return false;

			return _Digits.m_DecimalPlacement < 0 || _Digits.m_DecimalPlacement > _Digits.m_nDigits + 3;
		}

		// Compare a finite nonzero magnitude with 10^_Exponent10. The exponent must be negative.
		inline_never bool fg_IsBelowPowerOfTen(CStrFloatValue const &_Value, int64 _Exponent10)
		{
			CStrBigUnsigned Scaled;
			if (_Value.m_pSignificand)
				Scaled = *_Value.m_pSignificand;
			else
				Scaled.f_Set(_Value.m_Significand);

			Scaled.f_MultiplyPow5(uint64(-_Exponent10));
			int64 Exponent2 = _Value.m_Exponent2 - _Exponent10;
			if (Exponent2 >= 0)
				return false;

			return uint64(Scaled.f_GetBitLength()) <= uint64(-Exponent2);
		}

		// In exponent notation, fe counts places after the first digit. Keep the original count for padding even when a maximum
		// overrides the precision.
		void fg_RoundingRequest(CStrFloatType const &_Type, CDigitOptions &o_Options, bool _bExponentNotation, int64 &o_nDigits, int64 &o_MinPosition)
		{
			int64 MinDecimals = o_Options.m_MinDecimals;
			if (_bExponentNotation && MinDecimals >= 0)
			{
				o_Options.m_MinDigits = fg_SaturatingIncrement(MinDecimals);
				MinDecimals = -1;
			}

			o_nDigits = o_Options.m_bBigDigits ? _Type.m_BigDigits : _Type.m_DefaultDigits;
			int64 DigitCap = o_Options.m_MaxDigits >= 0 ? o_Options.m_MaxDigits : o_Options.m_MinDigits;
			if (DigitCap > 0 && DigitCap < o_nDigits)
				o_nDigits = DigitCap;

			int64 DecimalCap = o_Options.m_MaxDecimals >= 0 ? o_Options.m_MaxDecimals : MinDecimals;
			o_MinPosition = DecimalCap >= 0 ? -DecimalCap : gc_MinInt64;
		}

		bool fg_RoundTripFits(CDigitOptions const &_Options, int64 _nDigits, int64 _DecimalPlacement)
		{
			if (_Options.m_MaxDigits > 0 && _nDigits > _Options.m_MaxDigits)
				return false;
			if (_Options.m_MaxDecimals >= 0 && _nDigits - _DecimalPlacement > _Options.m_MaxDecimals)
				return false;
			return true;
		}

		inline_always void fg_ZeroDigits(CDigitOptions &o_Options, bool _bExponentNotation, ch8 *o_pDigits, CDigits &o_Digits)
		{
			o_pDigits[0] = '0';
			o_Digits.m_pDigits = o_pDigits;
			o_Digits.m_nDigits = 1;
			o_Digits.m_DecimalPlacement = 1;
			o_Digits.m_bZero = true;
			o_Digits.m_bRoundTrip = o_Options.m_MinDigits == CStrFloatFormat::mc_MinDigitsRoundTrip;
			if (!o_Digits.m_bRoundTrip && _bExponentNotation && o_Options.m_MinDecimals >= 0)
				o_Options.m_MinDigits = fg_SaturatingIncrement(o_Options.m_MinDecimals);
		}

		// In round-trip mode, keep the shortest decimal if it fits the requested limits. Otherwise round the input directly. Rounding
		// the intervening decimal can give a different result near a midpoint.
		inline_always void fg_SelectDigits(CStrFloatValue const &_Value, CStrFloatType const &_Type, CDigitOptions &o_Options, bool _bExponentNotation, ch8 *o_pDigits, CDigits &o_Digits)
		{
			o_Digits.m_pDigits = o_pDigits;
			o_Digits.m_bRoundTrip = false;
			o_Digits.m_bZero = false;

			if (_Value.m_Class == EStrFloatClass_Zero)
			{
				fg_ZeroDigits(o_Options, _bExponentNotation, o_pDigits, o_Digits);
				return;
			}

			if (o_Options.m_MinDigits == CStrFloatFormat::mc_MinDigitsRoundTrip)
			{
				CStrFloatDecimalDigits Shortest;
				bool bShortest;
				CStrFloatShortestDecimal Decimal;
				if
				(
					!_Value.m_pSignificand
					&& _Type.m_Shortest.m_bApplies
					&& fg_StrFloatShortestDecimal<true, false>(_Type.m_Shortest, _Value.m_Significand, _Value.m_Exponent2, _Value.m_bLowerGapHalf, Decimal)
				)
				{
					// Trim the written digits to skip the inverse multiplications that strip zeros from the integer.
					aint nShortestDigits = fg_StrDecimalDigitCount(Decimal.m_Digits);
					fg_StrWriteDecimalDigits(Decimal.m_Digits, o_pDigits + nShortestDigits);
					Shortest.m_Exponent10 = Decimal.m_Exponent10 + nShortestDigits - 1;
					while (nShortestDigits > 1 && o_pDigits[nShortestDigits - 1] == '0')
						--nShortestDigits;
					Shortest.m_nDigits = nShortestDigits;
					bShortest = true;
				}
				else
					bShortest = fg_StrFloatShortestDigits(_Value, _Type.m_Shortest, _Type.m_MaxDigits, o_pDigits, Shortest);

				if (bShortest && fg_RoundTripFits(o_Options, Shortest.m_nDigits, Shortest.m_Exponent10 + 1))
				{
					o_Digits.m_nDigits = Shortest.m_nDigits;
					o_Digits.m_DecimalPlacement = Shortest.m_Exponent10 + 1;
					o_Digits.m_bRoundTrip = true;
					return;
				}

				o_Options.m_MinDigits = -1;
			}

			int64 nDigits;
			int64 MinPosition;
			fg_RoundingRequest(_Type, o_Options, _bExponentNotation, nDigits, MinPosition);

			CStrFloatDecimalDigits Rounded;
			fg_RoundedDigits(_Value, _Type, nDigits, MinPosition, o_pDigits, Rounded);

			o_Digits.m_nDigits = Rounded.m_nDigits;
			o_Digits.m_DecimalPlacement = Rounded.m_Exponent10 + 1;
			o_Digits.m_RoundingPosition = Rounded.m_Exponent10 - Rounded.m_nDigits + 1;
			if (Rounded.m_bZero)
			{
				// Keep the rounding position for fa0 so the layout can restore the requested zeros.
				o_Digits.m_bZero = true;
				if (o_Options.m_bRemoveTrailingZeros)
					o_Digits.m_DecimalPlacement = 1;
				return;
			}

			if (o_Options.m_bRemoveTrailingZeros)
			{
				while (o_Digits.m_nDigits > 1 && o_pDigits[o_Digits.m_nDigits - 1] == '0')
					--o_Digits.m_nDigits;
			}
		}

		bool fg_IsPowerOfTen(CDigits const &_Digits)
		{
			if (_Digits.m_pDigits[0] != '1')
				return false;

			for (int64 iDigit = 1; iDigit < _Digits.m_nDigits; ++iDigit)
			{
				if (_Digits.m_pDigits[iDigit] != '0')
					return false;
			}

			return true;
		}

		// Reuse the digits already in o_pDigits only when they determine the result at the requested precision. A discarded suffix of
		// exactly one half can hide an original value on either side of the midpoint. Return false in that case so the caller rounds
		// the original value. A round-trip decimal can only be reused unchanged.
		bool fg_RoundDigitsAgain(CStrFloatType const &_Type, CDigits const &_Digits, CDigitOptions &o_Options, bool _bExponentNotation, ch8 *o_pDigits, CDigits &o_Digits)
		{
			if (_Digits.m_bZero)
				return false;

			if (_Digits.m_bRoundTrip)
			{
				if (!fg_RoundTripFits(o_Options, _Digits.m_nDigits, _Digits.m_DecimalPlacement))
					return false;

				o_Digits = _Digits;
				return true;
			}

			int64 nDigits;
			int64 MinPosition;
			fg_RoundingRequest(_Type, o_Options, _bExponentNotation, nDigits, MinPosition);

			int64 Exponent10 = _Digits.m_DecimalPlacement - 1;
			int64 Position = fg_Max(Exponent10 - nDigits + 1, MinPosition);
			if (Position < _Digits.m_RoundingPosition)
				return false;

			// A carry can hide a smaller original exponent. The same digit count could then require one more decimal place.
			if (Position == _Digits.m_RoundingPosition && Position > MinPosition && fg_IsPowerOfTen(_Digits))
				return false;

			int64 nKept = Exponent10 - Position + 1;

			o_Digits = _Digits;
			o_Digits.m_RoundingPosition = Position;
			if (nKept >= _Digits.m_nDigits)
			{
				if (!o_Options.m_bRemoveTrailingZeros)
					o_Digits.m_nDigits = nKept;
				return true;
			}

			if (nKept < 0)
			{
				o_Digits.m_nDigits = 0;
				o_Digits.m_bZero = true;
				if (o_Options.m_bRemoveTrailingZeros)
					o_Digits.m_DecimalPlacement = 1;
				else
					o_Digits.m_DecimalPlacement = Position + 1;
				o_pDigits[0] = '0';
				o_Digits.m_nDigits = 1;
				return true;
			}

			ch8 const *pDropped = _Digits.m_pDigits + nKept;
			int64 nDropped = _Digits.m_nDigits - nKept;
			bool bRoundUp = pDropped[0] >= '5';
			if (pDropped[0] == '5')
			{
				bool bAboveHalf = false;
				for (int64 iDigit = 1; iDigit < nDropped; ++iDigit)
				{
					if (pDropped[iDigit] != '0')
					{
						bAboveHalf = true;
						break;
					}
				}
				if (!bAboveHalf)
					return false;
			}

			if (!bRoundUp)
			{
				if (nKept == 0)
				{
					o_pDigits[0] = '0';
					o_Digits.m_nDigits = 1;
					o_Digits.m_bZero = true;
					o_Digits.m_DecimalPlacement = o_Options.m_bRemoveTrailingZeros ? 1 : Position + 1;
					return true;
				}

				o_Digits.m_nDigits = nKept;
			}
			else
			{
				int64 iDigit = nKept;
				while (iDigit > 0 && o_pDigits[iDigit - 1] == '9')
				{
					o_pDigits[iDigit - 1] = '0';
					--iDigit;
				}

				o_Digits.m_nDigits = nKept;
				if (iDigit > 0)
					++o_pDigits[iDigit - 1];
				else
				{
					o_pDigits[0] = '1';
					for (int64 iZero = 1; iZero <= nKept; ++iZero)
						o_pDigits[iZero] = '0';
					++o_Digits.m_DecimalPlacement;
					if (nKept < nDigits)
						++o_Digits.m_nDigits;
				}
			}

			if (o_Options.m_bRemoveTrailingZeros)
			{
				while (o_Digits.m_nDigits > 1 && o_pDigits[o_Digits.m_nDigits - 1] == '0')
					--o_Digits.m_nDigits;
			}

			return true;
		}

		void fg_LayoutExponent(CTextWriter &o_Writer, CDigits const &_Digits, CDigitOptions const &_Options, bool _bLowerCase, bool _bExponentSign, bool _bNegative)
		{
			ch8 const *pDigits = _Digits.m_pDigits;
			int64 nDigits = _Digits.m_nDigits;

			int64 nPadDecimals = 0;
			if (_Options.m_MinDecimals > nDigits - 1)
			{
				int64 nPaddedDecimals = _Options.m_MinDecimals;
				if (_Options.m_MaxDigits > 0)
					nPaddedDecimals = fg_Min(nPaddedDecimals, _Options.m_MaxDigits - 1);
				if (nPaddedDecimals > nDigits - 1)
					nPadDecimals = nPaddedDecimals - (nDigits - 1);
			}

			o_Writer.f_Add(pDigits[0]);
			if (nDigits > 1 || nPadDecimals > 0)
			{
				o_Writer.f_Add('.');
				o_Writer.f_AddText(pDigits + 1, nDigits - 1);
				o_Writer.f_AddZeros(nPadDecimals);
			}

			o_Writer.f_Add(_bLowerCase ? 'e' : 'E');

			int64 Exponent10 = _Digits.m_DecimalPlacement - 1;
			if (Exponent10 == 0)
			{
				o_Writer.f_Add('0');
				return;
			}

			// A negative mantissa also requests an explicit plus sign on positive exponents.
			if (Exponent10 < 0)
				o_Writer.f_Add('-');
			else if (_bExponentSign || _bNegative)
				o_Writer.f_Add('+');

			o_Writer.f_AddInteger(Exponent10 < 0 ? uint64(0) - uint64(Exponent10) : uint64(Exponent10));
		}

		// Fixed notation pads after rounding, even beyond fm and fn. Use the default .0 suffix when the digits leave no fraction
		// and both minimum counts are unset.
		void fg_LayoutFixed(CTextWriter &o_Writer, CDigits const &_Digits, CDigitOptions const &_Options)
		{
			ch8 const *pDigits = _Digits.m_pDigits;
			int64 nDigits = _Digits.m_nDigits;
			int64 DecimalPlacement = _Digits.m_DecimalPlacement;
			int64 MinDigits = _Options.m_MinDigits;
			int64 MinDecimals = _Options.m_MinDecimals;

			auto fAddPoint = [&]() inline_always_lambda
				{
					o_Writer.m_iPoint = o_Writer.m_Length;
					o_Writer.f_Add('.');
				}
			;

			if (DecimalPlacement > nDigits)
			{
				o_Writer.f_AddText(pDigits, nDigits);
				o_Writer.f_AddZeros(DecimalPlacement - nDigits);

				if (MinDecimals > 0)
				{
					fAddPoint();
					o_Writer.f_AddZeros(MinDecimals);
				}
				else if (MinDigits > 0)
				{
					if (MinDigits > DecimalPlacement)
					{
						fAddPoint();
						o_Writer.f_AddZeros(MinDigits - DecimalPlacement);
					}
				}
				else if (MinDecimals < 0 && MinDigits < 0)
				{
					fAddPoint();
					o_Writer.f_Add('0');
				}
			}
			else if (DecimalPlacement < 0)
			{
				o_Writer.f_Add('0');
				fAddPoint();
				o_Writer.f_AddZeros(-DecimalPlacement);
				o_Writer.f_AddText(pDigits, nDigits);

				int64 nDecimals = nDigits - DecimalPlacement;
				if (MinDecimals >= 0)
					o_Writer.f_AddZeros(MinDecimals - nDecimals);
				else if (MinDigits >= 0)
					o_Writer.f_AddZeros(MinDigits - nDigits);
			}
			else
			{
				o_Writer.f_AddText(pDigits, DecimalPlacement);
				if (DecimalPlacement == 0)
					o_Writer.f_Add('0');

				int64 nDecimals = nDigits - DecimalPlacement;
				if (MinDecimals > 0)
				{
					fAddPoint();
					o_Writer.f_AddText(pDigits + DecimalPlacement, nDecimals);
					o_Writer.f_AddZeros(MinDecimals - nDecimals);
				}
				else if (MinDigits > 0)
				{
					if (nDecimals > 0 || MinDigits > nDigits)
					{
						fAddPoint();
						o_Writer.f_AddText(pDigits + DecimalPlacement, nDecimals);
						o_Writer.f_AddZeros(MinDigits - nDigits);
					}
				}
				else if (nDecimals == 0)
				{
					if (MinDecimals < 0 && MinDigits < 0)
					{
						fAddPoint();
						o_Writer.f_Add('0');
					}
				}
				else
				{
					fAddPoint();
					o_Writer.f_AddText(pDigits + DecimalPlacement, nDecimals);
				}
			}
		}
	}

	namespace
	{
		// In the shortest formats, the digits before applying fm and fn determine where to count decimal places. Preserve fn so the
		// caller can check the final notation against the same limit.
		inline_never void fg_SelectCountedDigits
			(
				CStrFloatValue const &_Value
				, CStrFloatType const &_Type
				, CDigitOptions &o_Options
				, ch8 *o_pDigits
				, CDigits &o_Digits
				, bool &o_bExponentNotation
			)
		{
			CDigitOptions Uncapped = o_Options;
			Uncapped.m_MaxDigits = -1;
			Uncapped.m_MaxDecimals = -1;

			CDigits UncappedDigits;
			fg_SelectDigits(_Value, _Type, Uncapped, false, o_pDigits, UncappedDigits);
			o_bExponentNotation = fg_IsExponentNotation(UncappedDigits);

			int64 MaxDecimals = o_Options.m_MaxDecimals;
			if (o_bExponentNotation)
				fg_CountExponentDecimals(o_Options);

			CDigitOptions Capped = o_Options;
			if (fg_RoundDigitsAgain(_Type, UncappedDigits, Capped, o_bExponentNotation, o_pDigits, o_Digits))
				o_Options = Capped;
			else
				fg_SelectDigits(_Value, _Type, o_Options, o_bExponentNotation, o_pDigits, o_Digits);

			o_Options.m_MaxDecimals = MaxDecimals;
		}

		inline_always void fg_FormatFinite(CTextWriter &o_Writer, CStrFloatValue const &_Value, CStrFloatType const &_Type, CStrFloatFormat const &_Format, ch8 *o_pDigits)
		{
			CTextWriter &Writer = o_Writer;

			uint32 Notation = _Format.m_Notation;
			bool bShortest = Notation == EStrFloatNotation_Shortest || Notation == EStrFloatNotation_ShortestLowerCase;
			bool bLowerCase = Notation == EStrFloatNotation_ExponentLowerCase || Notation == EStrFloatNotation_ShortestLowerCase;

			CDigitOptions Options;
			Options.m_MinDigits = _Format.m_MinDigits;
			Options.m_MaxDigits = _Format.m_MaxDigits;
			Options.m_MinDecimals = _Format.m_MinDecimals;
			Options.m_MaxDecimals = _Format.m_MaxDecimals;
			Options.m_bRemoveTrailingZeros = _Format.m_bRemoveTrailingZeros;

			// Only positive minima are ignored. In particular, fe0 can affect rounding.
			if (bShortest)
			{
				if (Options.m_MinDigits > 0)
					Options.m_MinDigits = -1;
				if (Options.m_MinDecimals > 0)
					Options.m_MinDecimals = -1;
			}

			Options.m_bBigDigits = Options.m_MinDigits == CStrFloatFormat::mc_MinDigitsBig;

			// When fn is set, choose the notation for counting places before applying the maxima. Rounding can change the final notation
			// only if the digits also fit fn there.
			bool bExponentDigits = !bShortest && Notation != EStrFloatNotation_Fixed;
			bool bCountedDecimals = bShortest && Options.m_MaxDecimals >= 0;
			bool bSelected = false;
			bool bTentativeFixed = false;
			CDigits Digits;
			if (bCountedDecimals)
			{
				CDigitOptions Uncapped = Options;
				Uncapped.m_MaxDigits = -1;
				Uncapped.m_MaxDecimals = -1;

				// Avoid generating the unrestricted digits if the decimal point can only fall in one notation. Allow for error in the exponent
				// estimate and for a carry. With fe0 the unrestricted value may round to zero, which always uses fixed notation here.
				int64 nMaxUncappedDigits
					= Uncapped.m_MinDigits == CStrFloatFormat::mc_MinDigitsRoundTrip ? int64(_Type.m_MaxDigits) : (Uncapped.m_bBigDigits ? _Type.m_BigDigits : _Type.m_DefaultDigits)
				;
				int64 MinPlacement;
				int64 MaxPlacement;
				if (!_Value.m_pSignificand && _Type.m_bFastRounding)
				{
					// Account for a possible carry to the next power of ten.
					int LeadingZeros = 63 - int(fg_GetHighestBitSet(_Value.m_Significand));
					MinPlacement = fg_Exponent10(_Value.m_Significand << LeadingZeros, _Value.m_Exponent2 + 63 - LeadingZeros) + 1;
					MaxPlacement = MinPlacement + 1;
				}
				else
				{
					int64 TopExponent2
						= _Value.m_Exponent2 + int64(_Value.m_pSignificand ? _Value.m_pSignificand->f_GetBitLength() : umint(fg_GetHighestBitSet(_Value.m_Significand)) + 1) - 1
					;
					MinPlacement = fg_StrFloorLog10Pow2Estimate(TopExponent2) + 1;
					MaxPlacement = MinPlacement + (TopExponent2 >= -5000 && TopExponent2 <= 5000 ? 2 : 3);
				}

				if (Uncapped.m_MinDecimals < 0 && (MaxPlacement < 0 || MinPlacement > nMaxUncappedDigits + 3))
					bExponentDigits = true;
				else if (Uncapped.m_MinDecimals < 0 && MinPlacement >= 0 && MaxPlacement <= 4)
					bExponentDigits = false;
				else if (Uncapped.m_MinDecimals < 0 && Uncapped.m_MinDigits != CStrFloatFormat::mc_MinDigitsRoundTrip && Uncapped.m_bRemoveTrailingZeros && MinPlacement >= 1)
				{
					// For values at least one, rounding more coarsely and trimming zeros cannot turn a result that needs exponent notation into one
					// that fits fixed notation. Try fixed notation first and check the unrestricted digits if the result needs an exponent.
					bExponentDigits = false;
					bTentativeFixed = true;
				}
				else
				{
					fg_SelectCountedDigits(_Value, _Type, Options, o_pDigits, Digits, bExponentDigits);
					bSelected = true;
				}
			}

			int64 MaxDecimals = Options.m_MaxDecimals;
			if (!bSelected)
			{
				if (bExponentDigits)
					fg_CountExponentDecimals(Options);

				fg_SelectDigits(_Value, _Type, Options, bExponentDigits, o_pDigits, Digits);

				if (bTentativeFixed && fg_IsExponentNotation(Digits))
					fg_SelectCountedDigits(_Value, _Type, Options, o_pDigits, Digits, bExponentDigits);
			}

			bool bExponentNotation = bExponentDigits;
			if (bCountedDecimals)
			{
				bool bRoundedExponentNotation = fg_IsExponentNotation(Digits);
				int64 nRoundedDecimals = bRoundedExponentNotation ? Digits.m_nDigits - 1 : Digits.m_nDigits - Digits.m_DecimalPlacement;
				if (bRoundedExponentNotation != bExponentDigits && nRoundedDecimals <= MaxDecimals)
					bExponentNotation = bRoundedExponentNotation;
			}
			else if (bShortest)
				bExponentNotation = fg_IsExponentNotation(Digits);
			else if (!bExponentDigits && !Digits.m_bZero && Digits.m_DecimalPlacement - 1 <= gc_FixedNotationMinExponent10 && fg_IsBelowPowerOfTen(_Value, gc_FixedNotationMinExponent10))
			{
				// Magnitudes on either side of 10^-10000 can round to the same digits. Compare the magnitude before decimal rounding.
				bExponentNotation = true;
				fg_CountExponentDecimals(Options);
			}

			if (bExponentNotation)
				fg_LayoutExponent(Writer, Digits, Options, bLowerCase, _Format.m_bSign, _Value.m_bNegative);
			else
			{
				fg_LayoutFixed(Writer, Digits, Options);

				if (_Format.m_bFractionOnly)
					Writer.f_KeepFraction();
			}

			if (_Format.m_bShowSubnormal && _Value.m_bSubnormal)
				Writer.f_AddText("#denorm", 7);
		}

		inline_always void fg_FormatZero(CTextWriter &o_Writer, CStrFloatFormat const &_Format)
		{
			uint32 Notation = _Format.m_Notation;
			int64 MinDigits = _Format.m_MinDigits;
			int64 MinDecimals = _Format.m_MinDecimals;
			if (Notation == EStrFloatNotation_Exponent || Notation == EStrFloatNotation_ExponentLowerCase)
			{
				int64 nPadDecimals = 0;
				if (MinDecimals > 0)
				{
					CDigitOptions Options;
					Options.m_MaxDigits = _Format.m_MaxDigits;
					Options.m_MaxDecimals = _Format.m_MaxDecimals;
					fg_CountExponentDecimals(Options);
					nPadDecimals = Options.m_MaxDigits > 0 ? fg_Min(MinDecimals, Options.m_MaxDigits - 1) : MinDecimals;
				}

				o_Writer.f_Add('0');
				if (nPadDecimals > 0)
				{
					o_Writer.f_Add('.');
					o_Writer.f_AddZeros(nPadDecimals);
				}
				o_Writer.f_Add(Notation == EStrFloatNotation_ExponentLowerCase ? 'e' : 'E');
				o_Writer.f_Add('0');
				return;
			}

			if (Notation != EStrFloatNotation_Fixed)
			{
				if (MinDigits > 0)
					MinDigits = -1;
				if (MinDecimals > 0)
					MinDecimals = -1;
			}

			// Keep the padding rules in sync with fg_LayoutFixed.
			o_Writer.f_Add('0');
			if (MinDecimals > 0)
			{
				o_Writer.m_iPoint = o_Writer.m_Length;
				o_Writer.f_Add('.');
				o_Writer.f_AddZeros(MinDecimals);
			}
			else if (MinDigits > 1)
			{
				o_Writer.m_iPoint = o_Writer.m_Length;
				o_Writer.f_Add('.');
				o_Writer.f_AddZeros(MinDigits - 1);
			}
			else if (MinDecimals < 0 && MinDigits < 0)
			{
				o_Writer.m_iPoint = o_Writer.m_Length;
				o_Writer.f_Add('.');
				o_Writer.f_Add('0');
			}

			if (_Format.m_bFractionOnly)
				o_Writer.f_KeepFraction();
		}
	}

	namespace
	{
		inline_never umint fg_FormatNotFinite(CStrFloatValue const &_Value, CStrFloatFormat const &_Format, ch8 *o_pText, umint _Capacity)
		{
			CTextWriter Writer;
			Writer.m_pText = o_pText;
			Writer.m_Capacity = _Capacity;

			if (_Format.m_bSign || _Value.m_bNegative)
				Writer.f_Add(_Value.m_bNegative ? '-' : '+');

			switch (_Value.m_Class)
			{
			case EStrFloatClass_QuietNaN:
			case EStrFloatClass_SignalingNaN:
				{
					if (!_Format.m_bShowNaN)
						Writer.f_AddText("0.0", 3);
					else
						Writer.f_AddText(_Value.m_Class == EStrFloatClass_QuietNaN ? "QNaN" : "SNaN", 4);
					break;
				}
			case EStrFloatClass_Infinity:
				{
					if (!_Format.m_bShowInfinity)
						Writer.f_AddText("0.0", 3);
					else
						Writer.f_AddText("Inf", 3);
					break;
				}
			case EStrFloatClass_Zero:
				{
					fg_FormatZero(Writer, _Format);
					break;
				}
			case EStrFloatClass_Finite: break;
			}

			return Writer.m_Length;
		}
	}

	// Supply _Type.m_MaxDigits characters of scratch space at o_pDigits. If the returned length exceeds _Capacity, discard the
	// partial output and retry with that much space. Fraction-only output needs room for the whole number on the retry. Use the
	// length returned by the successful call. o_SubStrStart is one for negative inputs and zero otherwise.
	umint fg_StrFloatFormat(CStrFloatValue const &_Value, CStrFloatType const &_Type, CStrFloatFormat const &_Format, ch8 *o_pDigits, ch8 *o_pText, umint _Capacity, aint &o_SubStrStart)
	{
		o_SubStrStart = _Value.m_bNegative ? 1 : 0;

		if (_Value.m_Class != EStrFloatClass_Finite)
			return fg_FormatNotFinite(_Value, _Format, o_pText, _Capacity);

		CTextWriter Writer;
		Writer.m_pText = o_pText;
		Writer.m_Capacity = _Capacity;

		if (_Format.m_bSign || _Value.m_bNegative)
			Writer.f_Add(_Value.m_bNegative ? '-' : '+');

		fg_FormatFinite(Writer, _Value, _Type, _Format, o_pDigits);
		return Writer.m_Length;
	}
}
