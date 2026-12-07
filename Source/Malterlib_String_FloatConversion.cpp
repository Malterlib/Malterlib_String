// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

namespace NMib::NStr::NPrivate
{
	namespace
	{
		// Return limb _iLimb of the shifted number. The shift counts whole limbs plus _BitShift bits.
		template <typename tf_CLimb>
		inline_always tf_CLimb fg_ShiftedLimb(tf_CLimb const *_pLimbs, umint _nLimbs, umint _iLimb, umint _LimbShift, umint _BitShift)
		{
			constexpr umint c_LimbBits = sizeof(tf_CLimb) * 8;

			if (_iLimb < _LimbShift)
				return 0;

			umint iSource = _iLimb - _LimbShift;
			tf_CLimb Limb = iSource < _nLimbs ? tf_CLimb(_pLimbs[iSource] << _BitShift) : tf_CLimb(0);
			if (_BitShift != 0 && iSource >= 1 && iSource - 1 < _nLimbs)
				Limb |= _pLimbs[iSource - 1] >> (c_LimbBits - _BitShift);

			return Limb;
		}

		constexpr uint64 gc_PowersOfFive64[] =
			{
				1ull
				, 5ull
				, 25ull
				, 125ull
				, 625ull
				, 3125ull
				, 15625ull
				, 78125ull
				, 390625ull
				, 1953125ull
				, 9765625ull
				, 48828125ull
				, 244140625ull
				, 1220703125ull
				, 6103515625ull
				, 30517578125ull
				, 152587890625ull
				, 762939453125ull
				, 3814697265625ull
				, 19073486328125ull
				, 95367431640625ull
				, 476837158203125ull
				, 2384185791015625ull
				, 11920928955078125ull
				, 59604644775390625ull
				, 298023223876953125ull
				, 1490116119384765625ull
				, 7450580596923828125ull
			}
		;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::TCStrBigUnsigned()
		: mp_pLimbs(mp_InlineLimbs)
	{
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::TCStrBigUnsigned(TCStrBigUnsigned const &_Other)
		: mp_pLimbs(mp_InlineLimbs)
	{
		*this = _Other;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::~TCStrBigUnsigned()
	{
		if (mp_pLimbs != mp_InlineLimbs)
			delete [] mp_pLimbs;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	auto TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::operator = (TCStrBigUnsigned const &_Other) -> TCStrBigUnsigned &
	{
		if (this == &_Other)
			return *this;

		fp_Reserve(_Other.mp_nLimbs);
		for (umint iLimb = 0; iLimb < _Other.mp_nLimbs; ++iLimb)
			mp_pLimbs[iLimb] = _Other.mp_pLimbs[iLimb];
		mp_nLimbs = _Other.mp_nLimbs;

		return *this;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::fp_Reserve(umint _nLimbs)
	{
		if (_nLimbs <= mp_Capacity)
			return;

		umint NewCapacity = fg_Max(_nLimbs, mp_Capacity * 2);
		t_CLimb *pNewLimbs = DMibNew t_CLimb[NewCapacity];
		for (umint iLimb = 0; iLimb < mp_nLimbs; ++iLimb)
			pNewLimbs[iLimb] = mp_pLimbs[iLimb];

		if (mp_pLimbs != mp_InlineLimbs)
			delete [] mp_pLimbs;

		mp_pLimbs = pNewLimbs;
		mp_Capacity = NewCapacity;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::fp_Trim()
	{
		while (mp_nLimbs != 0 && mp_pLimbs[mp_nLimbs - 1] == 0)
			--mp_nLimbs;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_Set(uint64 _Value)
	{
		mp_nLimbs = 0;
		for (umint iLimb = 0; iLimb < 64 / mc_LimbBits; ++iLimb)
			mp_pLimbs[mp_nLimbs++] = t_CLimb(_Value >> (iLimb * mc_LimbBits));

		fp_Trim();
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_Multiply(t_CLimb _Factor)
	{
		t_CDoubleLimb Carry = 0;
		for (umint iLimb = 0; iLimb < mp_nLimbs; ++iLimb)
		{
			t_CDoubleLimb Product = t_CDoubleLimb(mp_pLimbs[iLimb]) * _Factor + Carry;
			mp_pLimbs[iLimb] = t_CLimb(Product);
			Carry = Product >> mc_LimbBits;
		}

		if (Carry != 0)
		{
			fp_Reserve(mp_nLimbs + 1);
			mp_pLimbs[mp_nLimbs++] = t_CLimb(Carry);
		}

		fp_Trim();
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_Add(t_CLimb _Value)
	{
		t_CDoubleLimb Carry = _Value;
		for (umint iLimb = 0; Carry != 0 && iLimb < mp_nLimbs; ++iLimb)
		{
			t_CDoubleLimb Sum = t_CDoubleLimb(mp_pLimbs[iLimb]) + Carry;
			mp_pLimbs[iLimb] = t_CLimb(Sum);
			Carry = Sum >> mc_LimbBits;
		}

		if (Carry != 0)
		{
			fp_Reserve(mp_nLimbs + 1);
			mp_pLimbs[mp_nLimbs++] = t_CLimb(Carry);
		}
	}

	// The shifted subtrahend must not exceed the current value.
	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_SubtractShifted(TCStrBigUnsigned const &_Value, umint _Shift)
	{
		umint LimbShift = _Shift / mc_LimbBits;
		umint BitShift = _Shift % mc_LimbBits;
		umint nShiftedLimbs = _Value.mp_nLimbs + LimbShift + 1;

		t_CDoubleLimb Borrow = 0;
		for (umint iLimb = LimbShift; iLimb < mp_nLimbs; ++iLimb)
		{
			if (iLimb >= nShiftedLimbs && Borrow == 0)
				break;

			t_CLimb Subtrahend = fg_ShiftedLimb(_Value.mp_pLimbs, _Value.mp_nLimbs, iLimb, LimbShift, BitShift);
			t_CDoubleLimb Difference = t_CDoubleLimb(mp_pLimbs[iLimb]) - t_CDoubleLimb(Subtrahend) - Borrow;
			mp_pLimbs[iLimb] = t_CLimb(Difference);
			Borrow = (Difference >> mc_LimbBits) & 1;
		}

		DMibFastCheck(Borrow == 0);
		fp_Trim();
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_MultiplyPow5(uint64 _Power)
	{
		// Use the largest power of five that fits in one limb for each full group.
		static constexpr uint64 c_MaxLimbPower = mc_LimbBits == 64 ? 27 : 13;

		while (_Power >= c_MaxLimbPower)
		{
			f_Multiply(t_CLimb(gc_PowersOfFive64[c_MaxLimbPower]));
			_Power -= c_MaxLimbPower;
		}

		if (_Power != 0)
			f_Multiply(t_CLimb(gc_PowersOfFive64[_Power]));
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_MultiplyPow10(uint64 _Power)
	{
		f_MultiplyPow5(_Power);
		f_ShiftLeft(umint(_Power));
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_ShiftLeft(umint _nBits)
	{
		if (mp_nLimbs == 0 || _nBits == 0)
			return;

		umint LimbShift = _nBits / mc_LimbBits;
		umint BitShift = _nBits % mc_LimbBits;
		fp_Reserve(mp_nLimbs + LimbShift + 1);

		if (BitShift == 0)
		{
			for (umint iLimb = mp_nLimbs; iLimb-- > 0;)
				mp_pLimbs[iLimb + LimbShift] = mp_pLimbs[iLimb];
			mp_nLimbs += LimbShift;
		}
		else
		{
			mp_pLimbs[mp_nLimbs + LimbShift] = mp_pLimbs[mp_nLimbs - 1] >> (mc_LimbBits - BitShift);
			for (umint iLimb = mp_nLimbs - 1; iLimb > 0; --iLimb)
				mp_pLimbs[iLimb + LimbShift] = t_CLimb(mp_pLimbs[iLimb] << BitShift) | (mp_pLimbs[iLimb - 1] >> (mc_LimbBits - BitShift));
			mp_pLimbs[LimbShift] = t_CLimb(mp_pLimbs[0] << BitShift);
			mp_nLimbs += LimbShift + 1;
		}

		for (umint iLimb = 0; iLimb < LimbShift; ++iLimb)
			mp_pLimbs[iLimb] = 0;

		fp_Trim();
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_ShiftRight(umint _nBits)
	{
		umint LimbShift = _nBits / mc_LimbBits;
		umint BitShift = _nBits % mc_LimbBits;
		if (LimbShift >= mp_nLimbs)
		{
			mp_nLimbs = 0;
			return;
		}

		umint nLimbs = mp_nLimbs - LimbShift;
		for (umint iLimb = 0; iLimb < nLimbs; ++iLimb)
		{
			t_CLimb Limb = mp_pLimbs[iLimb + LimbShift] >> BitShift;
			if (BitShift != 0 && iLimb + LimbShift + 1 < mp_nLimbs)
				Limb |= t_CLimb(mp_pLimbs[iLimb + LimbShift + 1] << (mc_LimbBits - BitShift));
			mp_pLimbs[iLimb] = Limb;
		}

		mp_nLimbs = nLimbs;
		fp_Trim();
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_SetBit(umint _iBit)
	{
		umint iLimb = _iBit / mc_LimbBits;
		if (iLimb >= mp_nLimbs)
		{
			fp_Reserve(iLimb + 1);
			for (umint iNew = mp_nLimbs; iNew <= iLimb; ++iNew)
				mp_pLimbs[iNew] = 0;
			mp_nLimbs = iLimb + 1;
		}

		mp_pLimbs[iLimb] |= t_CLimb(1) << (_iBit % mc_LimbBits);
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	bool TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_GetBit(umint _iBit) const
	{
		umint iLimb = _iBit / mc_LimbBits;
		return iLimb < mp_nLimbs && ((mp_pLimbs[iLimb] >> (_iBit % mc_LimbBits)) & 1) != 0;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	bool TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_HasBitsBelow(umint _iBit) const
	{
		umint iLimb = _iBit / mc_LimbBits;
		for (umint iLower = 0; iLower < iLimb && iLower < mp_nLimbs; ++iLower)
		{
			if (mp_pLimbs[iLower] != 0)
				return true;
		}

		if (iLimb < mp_nLimbs && _iBit % mc_LimbBits != 0)
			return (mp_pLimbs[iLimb] & ((t_CLimb(1) << (_iBit % mc_LimbBits)) - 1)) != 0;

		return false;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	uint64 TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_GetBits64(umint _iBit) const
	{
		umint iLimb = _iBit / mc_LimbBits;
		umint BitShift = _iBit % mc_LimbBits;
		t_CDoubleLimb Low = t_CDoubleLimb(f_GetLimb(iLimb)) | (t_CDoubleLimb(f_GetLimb(iLimb + 1)) << mc_LimbBits);
		uint64 Result = uint64(Low >> BitShift);
		if constexpr (mc_LimbBits < 64)
		{
			if (BitShift != 0)
				Result |= uint64(f_GetLimb(iLimb + 2)) << (64 - BitShift);
		}

		return Result;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	umint TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_GetBitLength() const
	{
		if (mp_nLimbs == 0)
			return 0;

		return (mp_nLimbs - 1) * mc_LimbBits + umint(fg_GetHighestBitSet(mp_pLimbs[mp_nLimbs - 1])) + 1;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	bool TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_IsZero() const
	{
		return mp_nLimbs == 0;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	umint TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_GetLimbCount() const
	{
		return mp_nLimbs;
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	t_CLimb TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::f_GetLimb(umint _iLimb) const
	{
		return _iLimb < mp_nLimbs ? mp_pLimbs[_iLimb] : t_CLimb(0);
	}

	template <typename t_CLimb, typename t_CDoubleLimb>
	aint TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::fs_Compare(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right)
	{
		if (_Left.mp_nLimbs != _Right.mp_nLimbs)
			return _Left.mp_nLimbs < _Right.mp_nLimbs ? -1 : 1;

		for (umint iLimb = _Left.mp_nLimbs; iLimb-- > 0;)
		{
			if (_Left.mp_pLimbs[iLimb] != _Right.mp_pLimbs[iLimb])
				return _Left.mp_pLimbs[iLimb] < _Right.mp_pLimbs[iLimb] ? -1 : 1;
		}

		return 0;
	}

	// _RightShift counts bits to shift _Right to the left.
	template <typename t_CLimb, typename t_CDoubleLimb>
	aint TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::fs_CompareShifted(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right, umint _RightShift)
	{
		if (_Right.mp_nLimbs == 0)
			return _Left.mp_nLimbs == 0 ? 0 : 1;

		umint LeftBits = _Left.f_GetBitLength();
		umint RightBits = _Right.f_GetBitLength() + _RightShift;
		if (LeftBits != RightBits)
			return LeftBits < RightBits ? -1 : 1;

		umint LimbShift = _RightShift / mc_LimbBits;
		umint BitShift = _RightShift % mc_LimbBits;
		for (umint iLimb = _Left.mp_nLimbs; iLimb-- > 0;)
		{
			t_CLimb RightLimb = fg_ShiftedLimb(_Right.mp_pLimbs, _Right.mp_nLimbs, iLimb, LimbShift, BitShift);
			if (_Left.mp_pLimbs[iLimb] != RightLimb)
				return _Left.mp_pLimbs[iLimb] < RightLimb ? -1 : 1;
		}

		return 0;
	}

	// o_Product must not alias either factor because the multiplication clears the output first.
	template <typename t_CLimb, typename t_CDoubleLimb>
	void TCStrBigUnsigned<t_CLimb, t_CDoubleLimb>::fs_Multiply(TCStrBigUnsigned const &_Left, TCStrBigUnsigned const &_Right, TCStrBigUnsigned &o_Product)
	{
		DMibFastCheck(&o_Product != &_Left && &o_Product != &_Right);

		umint nLimbs = _Left.mp_nLimbs + _Right.mp_nLimbs;
		o_Product.mp_nLimbs = 0;
		o_Product.fp_Reserve(nLimbs);
		for (umint iLimb = 0; iLimb < nLimbs; ++iLimb)
			o_Product.mp_pLimbs[iLimb] = 0;

		for (umint iLeft = 0; iLeft < _Left.mp_nLimbs; ++iLeft)
		{
			t_CDoubleLimb Carry = 0;
			for (umint iRight = 0; iRight < _Right.mp_nLimbs; ++iRight)
			{
				t_CDoubleLimb Product = t_CDoubleLimb(_Left.mp_pLimbs[iLeft]) * _Right.mp_pLimbs[iRight] + o_Product.mp_pLimbs[iLeft + iRight] + Carry;
				o_Product.mp_pLimbs[iLeft + iRight] = t_CLimb(Product);
				Carry = Product >> mc_LimbBits;
			}
			o_Product.mp_pLimbs[iLeft + _Right.mp_nLimbs] = t_CLimb(Carry);
		}

		o_Product.mp_nLimbs = nLimbs;
		o_Product.fp_Trim();
	}

	template struct TCStrBigUnsigned<uint32, uint64>;
#ifdef DMibPCanDo_uint128
	template struct TCStrBigUnsigned<uint64, uint128>;
#endif

	namespace
	{
		// Round (_Numerator / _Denominator) * 2^_Exponent2 to nearest with ties to even. A nonzero remainder or _bInexact sets the
		// sticky bit, so a half with discarded nonzero digits rounds up.
		template <typename tf_CBig>
		void fg_QuotientToFloat
			(
				CStrFloatFormatTraits const &_Format
				, tf_CBig &&_Numerator
				, tf_CBig &&_Denominator
				, int64 _Exponent2
				, bool _bInexact
				, int64 _nGuardBits
				, TCStrFloatBits<tf_CBig> &o_Bits
			)
		{
			int64 const MantissaBits = _Format.m_MantissaBits;
			int64 const Bias = (int64(1) << (_Format.m_ExponentBits - 1)) - 1;
			int64 const InfiniteExponent = Bias * 2 + 1;

			tf_CBig &Numerator = _Numerator;
			tf_CBig &Denominator = _Denominator;
			int64 Exponent2 = _Exponent2;

			int64 nQuotientBits = MantissaBits + 1 + _nGuardBits;
			int64 Scale = nQuotientBits + int64(Denominator.f_GetBitLength()) - int64(Numerator.f_GetBitLength());
			if (Scale > 0)
				Numerator.f_ShiftLeft(umint(Scale));
			else
				Denominator.f_ShiftLeft(umint(-Scale));
			Exponent2 -= Scale;

			tf_CBig Quotient;
			for (int64 iBit = nQuotientBits; iBit >= 0; --iBit)
			{
				if (tf_CBig::fs_CompareShifted(Numerator, Denominator, umint(iBit)) >= 0)
				{
					Numerator.f_SubtractShifted(Denominator, umint(iBit));
					Quotient.f_SetBit(umint(iBit));
				}
			}

			bool bSticky = !Numerator.f_IsZero() || _bInexact;

			int64 QuotientBits = int64(Quotient.f_GetBitLength());
			int64 MinLsbExponent = 1 - Bias - MantissaBits;
			int64 LsbExponent = fg_Max(QuotientBits - 1 + Exponent2 - MantissaBits, MinLsbExponent);
			int64 nDropBits = LsbExponent - Exponent2;
			DMibFastCheck(nDropBits >= 1);

			tf_CBig &Mantissa = o_Bits.m_Mantissa;
			if (nDropBits <= QuotientBits)
			{
				bool bRoundBit = Quotient.f_GetBit(umint(nDropBits - 1));
				bool bBelowRoundBit = bSticky || Quotient.f_HasBitsBelow(umint(nDropBits - 1));
				Mantissa = Quotient;
				Mantissa.f_ShiftRight(umint(nDropBits));
				if (bRoundBit && (bBelowRoundBit || Mantissa.f_GetBit(0)))
					Mantissa.f_Add(typename tf_CBig::CLimb(1));
			}

			if (int64(Mantissa.f_GetBitLength()) > MantissaBits + 1)
			{
				Mantissa.f_ShiftRight(1);
				++LsbExponent;
			}

			if (Mantissa.f_IsZero())
				return;

			if (int64(Mantissa.f_GetBitLength()) == MantissaBits + 1)
			{
				// Compare before adding the bias. With a 63-bit exponent field, the biased result can overflow int64.
				int64 UnbiasedExponent = LsbExponent + MantissaBits;
				if (UnbiasedExponent > Bias)
				{
					o_Bits.m_Exponent = InfiniteExponent;
					Mantissa.f_Set(0);
					return;
				}

				o_Bits.m_Exponent = UnbiasedExponent + Bias;

				tf_CBig ImplicitBit;
				ImplicitBit.f_Set(1);
				Mantissa.f_SubtractShifted(ImplicitBit, umint(MantissaBits));
			}
		}
	}

	// _Magnitude10 places the nonzero magnitude in [10^(_Magnitude10 - 1), 10^_Magnitude10).
	EStrDecimalConversion fg_StrDecimalConversion(CStrFloatFormatTraits const &_Format, int64 _Magnitude10)
	{
		int64 const MantissaBits = _Format.m_MantissaBits;
		int64 const Bias = (int64(1) << (_Format.m_ExponentBits - 1)) - 1;

		// Leave a margin for the error in the range estimate. The conversion itself handles values near overflow and underflow.
		pfp64 MaxMagnitude10 = pfp64(Bias + 1) * 0.30102999566398120;
		pfp64 MinMagnitude10 = -pfp64(Bias + MantissaBits) * 0.30102999566398120;
		pfp64 Margin = 2.0 - MinMagnitude10 * 0x1p-48;
		if (pfp64(_Magnitude10 - 1) > MaxMagnitude10 + Margin)
			return EStrDecimalConversion_Infinite;

		if (pfp64(_Magnitude10) < MinMagnitude10 - Margin)
			return EStrDecimalConversion_Zero;

		// The limit on the magnitude keeps the powers of five within about gc_StrFloatMaxExactExponent2 bits plus the bits of the digits. It covers
		// every value within binary exponents of gc_StrFloatMaxExactExponent2 plus the significand bits, and every value of formats with fewer
		// than 20 exponent bits.
		pfp64 MaxExactMagnitude10 = pfp64(gc_StrFloatMaxExactExponent2 + MantissaBits + 1) * 0.30102999566398120 + 2.0;
		if (pfp64(_Magnitude10) > MaxExactMagnitude10 || pfp64(_Magnitude10) < -MaxExactMagnitude10)
			return EStrDecimalConversion_Approximate;

		return EStrDecimalConversion_Exact;
	}

	// Count from the first nonzero digit. Beyond this limit the parser records only whether any discarded digit is nonzero.
	int64 fg_StrDecimalSignificantDigits(CStrFloatFormatTraits const &_Format, int64 _Magnitude10)
	{
		int64 const MantissaBits = _Format.m_MantissaBits;
		int64 const Bias = (int64(1) << (_Format.m_ExponentBits - 1)) - 1;

		if (fg_StrDecimalConversion(_Format, _Magnitude10) != EStrDecimalConversion_Exact)
		{
			// Keep enough decimal digits to cover the working precision even when the first digit is 1.
			return int64(pfp64(MantissaBits + 1 + gc_StrFloatApproximateExtraBits) * 0.30102999566398120) + 2;
		}

		// Use a lower bound on the exponent of the last significand bit. Every nearby midpoint is a multiple of 2^(LsbExponent2 - 1)
		// and therefore of 10^Position. No midpoint can fall strictly between successive multiples of 10^Position. If the prefix lands
		// on a midpoint, a single nonzero digit anywhere in the tail breaks the tie.
		int64 SmallestExponent2 = int64(pfp64(_Magnitude10 - 1) * 3.3219280948873623) - 2;
		int64 LsbExponent2 = fg_Max(SmallestExponent2 - MantissaBits, 1 - Bias - MantissaBits);
		int64 Position = fg_Min(LsbExponent2 - 1, int64(0));

		return _Magnitude10 - Position;
	}

	// _Digits holds _nDigits decimal digits with a unit of 10^_Exponent10. Set _bInexactDigits if the discarded suffix contains a
	// nonzero digit. The exact path rounds to nearest with ties to even. At extreme magnitudes, fg_StrBigDecimalToFloatApproximate
	// limits the size of the integers.
	template <typename tf_CBig>
	void fg_StrBigDecimalToFloat(CStrFloatFormatTraits const &_Format, tf_CBig &&_Digits, bool _bInexactDigits, int64 _nDigits, int64 _Exponent10, TCStrFloatBits<tf_CBig> &o_Bits)
	{
		int64 const Bias = (int64(1) << (_Format.m_ExponentBits - 1)) - 1;

		o_Bits.m_Mantissa.f_Set(0);
		o_Bits.m_Exponent = 0;

		if (_Digits.f_IsZero())
			return;

		switch (fg_StrDecimalConversion(_Format, _nDigits + _Exponent10))
		{
		case EStrDecimalConversion_Zero: return;
		case EStrDecimalConversion_Infinite:
			{
				o_Bits.m_Exponent = Bias * 2 + 1;
				return;
			}
		case EStrDecimalConversion_Approximate:
			{
				fg_StrBigDecimalToFloatApproximate(_Format, fg_Move(_Digits), _bInexactDigits, _Exponent10, o_Bits);
				return;
			}
		case EStrDecimalConversion_Exact: break;
		}

		// The power of two in 10^_Exponent10 goes directly into the binary exponent.
		tf_CBig Numerator = fg_Move(_Digits);
		tf_CBig Denominator;
		Denominator.f_Set(1);
		if (_Exponent10 >= 0)
			Numerator.f_MultiplyPow5(uint64(_Exponent10));
		else
			Denominator.f_MultiplyPow5(uint64(-_Exponent10));

		fg_QuotientToFloat(_Format, fg_Move(Numerator), fg_Move(Denominator), _Exponent10, _bInexactDigits, 3, o_Bits);
	}

	// Sets o_Power * 2^o_Exponent2 to 5^_Power, which must be at least 0 and below 2^61, keeping _nBits bits, from the highest bit of _Power
	// down. Each truncation is off by less than 2^(1 - _nBits) of the value, and each squaring doubles the error before it, which leaves the
	// power off by less than 2^(Bits + 3 - _nBits) of it, where Bits is the bit length of _Power. Returns whether the power is exact.
	template <typename tf_CBig>
	bool fg_StrBigPowerOfFive(int64 _Power, umint _nBits, tf_CBig &o_Power, int64 &o_Exponent2)
	{
		DMibFastCheck(_Power >= 0 && _Power < (int64(1) << 61));

		uint64 Magnitude = uint64(_Power);
		bool bInexact = false;

		o_Power.f_Set(1);
		o_Exponent2 = 0;
		for (umint iBit = Magnitude != 0 ? umint(fg_GetHighestBitSetNoZero(Magnitude)) + 1 : 0; iBit-- > 0;)
		{
			tf_CBig Square;
			tf_CBig::fs_Multiply(o_Power, o_Power, Square);
			o_Power = Square;
			o_Exponent2 *= 2;
			fg_StrBigTruncateBits(o_Power, _nBits, o_Exponent2, bInexact);

			if (((Magnitude >> iBit) & 1) != 0)
			{
				o_Power.f_Multiply(5);
				fg_StrBigTruncateBits(o_Power, _nBits, o_Exponent2, bInexact);
			}
		}

		return !bInexact;
	}

	// Use repeated squaring for |_Exponent10| < 2^61 so that the number of steps grows with the bit length of the exponent.
	// Even with the extra precision, a decimal near a midpoint can round to the other neighbor.
	template <typename tf_CBig>
	void fg_StrBigDecimalToFloatApproximate(CStrFloatFormatTraits const &_Format, tf_CBig &&_Digits, bool _bInexactDigits, int64 _Exponent10, TCStrFloatBits<tf_CBig> &o_Bits)
	{
		o_Bits.m_Mantissa.f_Set(0);
		o_Bits.m_Exponent = 0;

		if (_Digits.f_IsZero())
			return;

		umint nWorkingBits = umint(_Format.m_MantissaBits + 1 + gc_StrFloatApproximateExtraBits);
		bool bInexact = _bInexactDigits;

		tf_CBig Digits = fg_Move(_Digits);
		int64 Exponent2 = _Exponent10;
		fg_StrBigTruncateBits(Digits, nWorkingBits, Exponent2, bInexact);

		tf_CBig PowerOfFive;
		int64 PowerExponent2 = 0;
		if (!fg_StrBigPowerOfFive(_Exponent10 >= 0 ? _Exponent10 : -_Exponent10, nWorkingBits, PowerOfFive, PowerExponent2))
			bInexact = true;

		constexpr int64 c_nGuardBits = 128;
		tf_CBig One;
		One.f_Set(1);
		if (_Exponent10 >= 0)
		{
			tf_CBig Product;
			tf_CBig::fs_Multiply(Digits, PowerOfFive, Product);
			fg_QuotientToFloat(_Format, fg_Move(Product), fg_Move(One), Exponent2 + PowerExponent2, bInexact, c_nGuardBits, o_Bits);
		}
		else
			fg_QuotientToFloat(_Format, fg_Move(Digits), fg_Move(PowerOfFive), Exponent2 - PowerExponent2, bInexact, c_nGuardBits, o_Bits);
	}

	namespace
	{
		struct CConstantInteger
		{
			constexpr umint f_GetBitLength() const;
			constexpr void f_Multiply(uint32 _Factor);
			constexpr void f_Divide(uint32 _Divisor);
			constexpr void f_AddOne();
			constexpr CConstantInteger f_ShiftRight(umint _nBits) const;
			constexpr CConstantInteger f_ShiftLeft(umint _nBits) const;
			constexpr void f_Store(uint64 *o_pHigh, uint64 *o_pLow) const;

			static constexpr umint mc_nLimbs = 60;

			uint32 m_Limbs[mc_nLimbs] = {};
		};

		constexpr umint CConstantInteger::f_GetBitLength() const
		{
			for (umint iLimb = mc_nLimbs; iLimb-- > 0;)
			{
				if (m_Limbs[iLimb] != 0)
					return iLimb * 32 + umint(fg_GetHighestBitSetNoZero(m_Limbs[iLimb])) + 1;
			}
			return 0;
		}

		constexpr void CConstantInteger::f_Multiply(uint32 _Factor)
		{
			uint64 Carry = 0;
			for (umint iLimb = 0; iLimb < mc_nLimbs; ++iLimb)
			{
				uint64 Product = uint64(m_Limbs[iLimb]) * _Factor + Carry;
				m_Limbs[iLimb] = uint32(Product);
				Carry = Product >> 32;
			}
		}

		constexpr void CConstantInteger::f_Divide(uint32 _Divisor)
		{
			uint64 Remainder = 0;
			for (umint iLimb = mc_nLimbs; iLimb-- > 0;)
			{
				uint64 Current = (Remainder << 32) | m_Limbs[iLimb];
				m_Limbs[iLimb] = uint32(Current / _Divisor);
				Remainder = Current % _Divisor;
			}
		}

		constexpr void CConstantInteger::f_AddOne()
		{
			for (umint iLimb = 0; iLimb < mc_nLimbs; ++iLimb)
			{
				if (++m_Limbs[iLimb] != 0)
					break;
			}
		}

		constexpr CConstantInteger CConstantInteger::f_ShiftRight(umint _nBits) const
		{
			CConstantInteger Result;
			umint LimbShift = _nBits / 32;
			umint BitShift = _nBits % 32;
			for (umint iLimb = 0; iLimb + LimbShift < mc_nLimbs; ++iLimb)
			{
				uint32 Limb = m_Limbs[iLimb + LimbShift] >> BitShift;
				if (BitShift != 0 && iLimb + LimbShift + 1 < mc_nLimbs)
					Limb |= m_Limbs[iLimb + LimbShift + 1] << (32 - BitShift);
				Result.m_Limbs[iLimb] = Limb;
			}
			return Result;
		}

		constexpr CConstantInteger CConstantInteger::f_ShiftLeft(umint _nBits) const
		{
			CConstantInteger Result;
			umint LimbShift = _nBits / 32;
			umint BitShift = _nBits % 32;
			for (umint iLimb = LimbShift; iLimb < mc_nLimbs; ++iLimb)
			{
				uint32 Limb = m_Limbs[iLimb - LimbShift] << BitShift;
				if (BitShift != 0 && iLimb - LimbShift >= 1)
					Limb |= m_Limbs[iLimb - LimbShift - 1] >> (32 - BitShift);
				Result.m_Limbs[iLimb] = Limb;
			}
			return Result;
		}

		constexpr void CConstantInteger::f_Store(uint64 *o_pHigh, uint64 *o_pLow) const
		{
			*o_pHigh = (uint64(m_Limbs[3]) << 32) | m_Limbs[2];
			*o_pLow = (uint64(m_Limbs[1]) << 32) | m_Limbs[0];
		}

		// For negative q, compute the reciprocal by repeated division. For -27 <= q < 0, round up at the stored precision so the
		// product can preserve the high bits of an exact tie. For larger reciprocal powers, increment before narrowing to the
		// stored precision. Normalize and truncate nonnegative powers directly.
		constexpr CStrPowersOfFive fg_GeneratePowersOfFive()
		{
			CStrPowersOfFive Table{};

			constexpr umint c_ReciprocalBits = 1792;
			CConstantInteger Reciprocal;
			Reciprocal.m_Limbs[c_ReciprocalBits / 32] = 1;

			CConstantInteger Power;
			Power.m_Limbs[0] = 1;

			for (int64 iPower = 1; iPower <= -gc_StrSmallestPowerOfFive; ++iPower)
			{
				Reciprocal.f_Divide(5);
				Power.f_Multiply(5);

				umint PowerBits = Power.f_GetBitLength();
				umint Bits = iPower <= 27 ? PowerBits + 127 : 2 * PowerBits + 128;

				CConstantInteger Entry = Reciprocal.f_ShiftRight(c_ReciprocalBits - Bits);
				Entry.f_AddOne();
				umint EntryBits = Entry.f_GetBitLength();
				if (EntryBits > 128)
					Entry = Entry.f_ShiftRight(EntryBits - 128);

				umint iEntry = umint(-iPower - gc_StrSmallestPowerOfFive);
				Entry.f_Store(&Table.m_Values[iEntry * 2], &Table.m_Values[iEntry * 2 + 1]);
			}

			Power = CConstantInteger();
			Power.m_Limbs[0] = 1;
			for (int64 iPower = 0; iPower <= gc_StrLargestPowerOfFive; ++iPower)
			{
				if (iPower != 0)
					Power.f_Multiply(5);

				umint PowerBits = Power.f_GetBitLength();
				CConstantInteger Entry = PowerBits < 128 ? Power.f_ShiftLeft(128 - PowerBits) : Power.f_ShiftRight(PowerBits - 128);

				umint iEntry = umint(iPower - gc_StrSmallestPowerOfFive);
				Entry.f_Store(&Table.m_Values[iEntry * 2], &Table.m_Values[iEntry * 2 + 1]);
			}

			return Table;
		}
	}

	constexpr CStrPowersOfFive gc_StrPowersOfFive = fg_GeneratePowersOfFive();

	static_assert(gc_StrPowersOfFive.m_Values[2 * 0] == 0xeef453d6923bd65a && gc_StrPowersOfFive.m_Values[2 * 0 + 1] == 0x113faa2906a13b3f); // q = -342
	static_assert(gc_StrPowersOfFive.m_Values[2 * 42] == 0xab70fe17c79ac6ca && gc_StrPowersOfFive.m_Values[2 * 42 + 1] == 0x6dbd630a48aaf406); // q = -300
	static_assert(gc_StrPowersOfFive.m_Values[2 * 314] == 0xfd87b5f28300ca0d && gc_StrPowersOfFive.m_Values[2 * 314 + 1] == 0x8bca9d6e188853fc); // q = -28
	static_assert(gc_StrPowersOfFive.m_Values[2 * 315] == 0x9e74d1b791e07e48 && gc_StrPowersOfFive.m_Values[2 * 315 + 1] == 0x775ea264cf55347e); // q = -27
	static_assert(gc_StrPowersOfFive.m_Values[2 * 332] == 0xdbe6fecebdedd5be && gc_StrPowersOfFive.m_Values[2 * 332 + 1] == 0xb573440e5a884d1c); // q = -10
	static_assert(gc_StrPowersOfFive.m_Values[2 * 341] == 0xcccccccccccccccc && gc_StrPowersOfFive.m_Values[2 * 341 + 1] == 0xcccccccccccccccd); // q = -1
	static_assert(gc_StrPowersOfFive.m_Values[2 * 342] == 0x8000000000000000 && gc_StrPowersOfFive.m_Values[2 * 342 + 1] == 0x0); // q = 0
	static_assert(gc_StrPowersOfFive.m_Values[2 * 397] == 0xd0cf4b50cfe20765 && gc_StrPowersOfFive.m_Values[2 * 397 + 1] == 0xfff4b4e3f741cf6d); // q = 55
	static_assert(gc_StrPowersOfFive.m_Values[2 * 398] == 0x82818f1281ed449f && gc_StrPowersOfFive.m_Values[2 * 398 + 1] == 0xbff8f10e7a8921a4); // q = 56
	static_assert(gc_StrPowersOfFive.m_Values[2 * 542] == 0xa738c6bebb12d16c && gc_StrPowersOfFive.m_Values[2 * 542 + 1] == 0xb428f8ac016561db); // q = 200
	static_assert(gc_StrPowersOfFive.m_Values[2 * 650] == 0x8e679c2f5e44ff8f && gc_StrPowersOfFive.m_Values[2 * 650 + 1] == 0x570f09eaa7ea7648); // q = 308
	static_assert(gc_StrPowersOfFive.m_Values[2 * 692] == 0xcc573c2a0eccdaa6 && gc_StrPowersOfFive.m_Values[2 * 692 + 1] == 0xdfacec6f21e0bfff); // q = 350

	namespace
	{
		// A carry into the high word would leave a zero low word. The formatter compares powers of ten using the high word alone.
		constexpr bool fg_NegativePowersKeepHighWord()
		{
			for (int64 iPower = gc_StrSmallestPowerOfFive; iPower < 0; ++iPower)
			{
				if (gc_StrPowersOfFive.m_Values[umint(iPower - gc_StrSmallestPowerOfFive) * 2 + 1] == 0)
					return false;
			}
			return true;
		}

		static_assert(fg_NegativePowersKeepHighWord());
	}

	template void fg_StrBigDecimalToFloat<CStrBigUnsigned32>(CStrFloatFormatTraits const &, CStrBigUnsigned32 &&, bool, int64, int64, TCStrFloatBits<CStrBigUnsigned32> &);
	template void fg_StrBigDecimalToFloatApproximate<CStrBigUnsigned32>(CStrFloatFormatTraits const &, CStrBigUnsigned32 &&, bool, int64, TCStrFloatBits<CStrBigUnsigned32> &);
	template bool fg_StrBigPowerOfFive<CStrBigUnsigned32>(int64, umint, CStrBigUnsigned32 &, int64 &);
#ifdef DMibPCanDo_uint128
	template void fg_StrBigDecimalToFloat<CStrBigUnsigned64>(CStrFloatFormatTraits const &, CStrBigUnsigned64 &&, bool, int64, int64, TCStrFloatBits<CStrBigUnsigned64> &);
	template void fg_StrBigDecimalToFloatApproximate<CStrBigUnsigned64>(CStrFloatFormatTraits const &, CStrBigUnsigned64 &&, bool, int64, TCStrFloatBits<CStrBigUnsigned64> &);
	template bool fg_StrBigPowerOfFive<CStrBigUnsigned64>(int64, umint, CStrBigUnsigned64 &, int64 &);
#endif

	template CStrDecimalMantissa fg_StrDecimalMantissa<uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *);
	template fp64 fg_StrDecimalDigitsToFloat<fp64, uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *, int64, bool);
	template fp32 fg_StrDecimalDigitsToFloat<fp32, uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *, int64, bool);
#ifdef DMibPSignedType_ch8 // When ch8 is unsigned, the uch8 instantiations also cover ch8.
	template CStrDecimalMantissa fg_StrDecimalMantissa<ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *);
	template fp64 fg_StrDecimalDigitsToFloat<fp64, ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *, int64, bool);
	template fp32 fg_StrDecimalDigitsToFloat<fp32, ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *, int64, bool);
#endif
	template fp64 fg_StrToFloatParseGeneral<false, uch8, fp64, uch8, uch8>(uch8 const * &, uch8 const *, fp64, uch8 const *, bool, uch8 const *, bool);
	template fp64 fg_StrToFloatParseGeneral<true, uch8, fp64, uch8, uch8>(uch8 const * &, uch8 const *, fp64, uch8 const *, bool, uch8 const *, bool);
	template fp32 fg_StrToFloatParseGeneral<false, uch8, fp32, uch8, uch8>(uch8 const * &, uch8 const *, fp32, uch8 const *, bool, uch8 const *, bool);
	template fp32 fg_StrToFloatParseGeneral<true, uch8, fp32, uch8, uch8>(uch8 const * &, uch8 const *, fp32, uch8 const *, bool, uch8 const *, bool);
}
