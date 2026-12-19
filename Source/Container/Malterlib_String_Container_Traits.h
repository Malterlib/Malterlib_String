// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename t_CChar, CStrTypeUnderlying t_Type>
	struct TCStrTraitsTypes
	{
		using CChar = t_CChar;
		static constexpr EStrType const mc_Type = (EStrType)t_Type;
	};

	template <typename t_CChar, CStrTypeUnderlying t_Type, typename t_CParams>
	struct TCStrTraits
	{
		using CChar = t_CChar;
		using CTypes = TCStrTraitsTypes<t_CChar, t_Type>;
		using CParams = t_CParams;
		using CAllocator = typename t_CParams::CAllocator;

		template <typename tf_CData>
		static inline_small bool fs_CharIsNumber(tf_CData const _Character);
		template <typename tf_CData>
		static inline_small tf_CData fs_CharUpperCase(tf_CData _Character);
		template <typename tf_CData>
		static inline_small tf_CData fs_CharLowerCase(tf_CData _Character);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntBase10ParseNoSign(DMibAdvancesWithin tf_CData const * &_pStr, tf_CReturn _FailValue);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntBase10NoSign(tf_CData const *_pStr, tf_CReturn _FailValue);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntBase10(tf_CData const *_pStr, tf_CReturn _FailValue);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small auto fs_StrToIntParse
			(
				DMibAdvancesWithin tf_CData const * &_pStr
				, tf_CReturn _FailValue
				, tf_CData const *_pStrTerminators = nullptr
				, bool _bDontFail = false
				, int32 _ParseMode = EStrToIntParseMode_Base10
			)
			-> tf_CReturn
		;
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntParseHex(DMibAdvancesWithin tf_CData const * &_pStr, tf_CReturn _FailValue);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntParseHex(DMibAdvancesWithin tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CData _Terminator);
		template <typename tf_CData>
		static inline_small umint fs_StrLen(tf_CData const *_pStr);
		template <typename tf_CData>
		static inline_small umint fs_StrLen(tf_CData const *_pStr, umint _MaxLen);
		template <typename tf_CData1, typename tf_CData2>
		static inline_small tf_CData1 *fs_StrUpperCase(tf_CData1 *_pDest, tf_CData2 const *_pSource, aint _SourceLen);
		template <typename tf_CData1, typename tf_CData2>
		static inline_small tf_CData1 *fs_StrLowerCase(tf_CData1 *_pDest, tf_CData2 const *_pSource, aint _SourceLen);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToInt(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CData const *_pStrTerminators = nullptr);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToIntExact(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CData const *_pStrTerminators = nullptr);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToFloat(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CData const *_pStrTerminators = nullptr);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToFloatExactNullTerminated(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CData const *_pStrTerminators = nullptr);
		template <typename tf_CData, typename tf_CReturn>
		static inline_small tf_CReturn fs_StrToFloatExact(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CData const *_pStrTerminators = nullptr);

		static constexpr EStrType mc_Type = (EStrType)t_Type;
	};
}

#include "Malterlib_String_Container_Traits.hpp"
