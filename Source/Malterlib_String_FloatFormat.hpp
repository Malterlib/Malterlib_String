// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr::NPrivate
{
	// The table must cover every scale, including the one for the smallest subnormal at maximum precision.
	constexpr CStrFloatType fg_StrFloatType(int64 _MantissaBits, int64 _ExponentBits, int64 _StorageBits)
	{
		CStrFloatType Type;
		Type.m_Shortest = fg_StrFloatShortestTraits(_MantissaBits, _ExponentBits);
		Type.m_DefaultDigits = fg_Max(fg_StrFloorLog10Pow2(_MantissaBits), int64(1));
		Type.m_BigDigits = fg_Max(fg_StrFloorLog10Pow2(_StorageBits), int64(1));

		int64 MaxShortestDigits = ((_MantissaBits + 1) * 30103) / 100000 + 2;
		Type.m_MaxDigits = umint(fg_Max(fg_Max(Type.m_DefaultDigits, Type.m_BigDigits), MaxShortestDigits) + 2);

		if (_MantissaBits < 64 && _ExponentBits <= 11)
		{
			int64 Bias = (int64(1) << (_ExponentBits - 1)) - 1;
			int64 SmallestExponent10 = fg_StrFloorLog10Pow2(1 - Bias - _MantissaBits);
			int64 LargestExponent10 = fg_StrFloorLog10Pow2(Bias + 1);
			Type.m_bFastRounding = -(LargestExponent10 + 1) >= gc_StrSmallestPowerOfFive && gc_StrFloatMaxFastRoundedDigits - 1 - SmallestExponent10 <= gc_StrLargestPowerOfFive;
		}

		return Type;
	}

	static_assert(fg_StrFloatType(52, 11, 64).m_DefaultDigits == 15 && fg_StrFloatType(52, 11, 64).m_BigDigits == 19);
	static_assert(fg_StrFloatType(23, 8, 32).m_DefaultDigits == 6 && fg_StrFloatType(23, 8, 32).m_BigDigits == 9);
	static_assert(fg_StrFloatType(52, 11, 64).m_bFastRounding && fg_StrFloatType(63, 11, 64).m_bFastRounding && !fg_StrFloatType(63, 15, 128).m_bFastRounding);
}
