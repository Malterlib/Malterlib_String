// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NStr
{
	template <typename t_CStrTraits, aint t_DataLen>
	struct TCStrImp_Fixed
	{
		using CChar = typename t_CStrTraits::CChar;

		inline_small constexpr TCStrImp_Fixed();
		inline_small TCStrImp_Fixed(TCStrImp_Fixed const &_Str);
		inline_small constexpr TCStrImp_Fixed(CChar const *_pString, umint _Len);

		inline_medium void f_Assign(TCStrImp_Fixed const &_Str);
		inline_small constexpr void f_Destroy();
		inline_small void f_Clear();

		DMibReturnsPart() inline_small CChar const *f_GetStr() const;
		DMibReturnsPart() inline_small CChar *f_GetStrWritable();
		constexpr inline_small bool f_IsEmpty() const;

		inline_medium aint f_GetStrLen() const;
		inline_small void f_SetStrLen(aint _Len);

		inline_small aint f_GetAllocLength() const;
		static inline_small bool fs_FastLen();

		inline_small void f_MakeUnique();
		inline_small aint f_CreateWritableBuffer(aint _Length, bool _bDiscard);

		static constexpr bool mc_bInitConstStr = false;
		static constexpr bool mc_bNothrowAssign = true;
		static constexpr bool mc_bIsNullTerminated = true;
		static constexpr umint mc_InvalidStrLen = ((umint(1) << (sizeof(umint) * 8 - 2))) - 1;
		static constexpr bool mc_bAllocatesMemory = false;

		mutable umint m_Len;
		CChar m_Data[t_DataLen];
	};
}

#include "Malterlib_String_Container_ImpFixed.hpp"
