// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

#include "Malterlib_String_FloatConversion.h"

namespace NMib::NStr::NPrivate
{
	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CTerm>
	inline_always bool fg_StrFloatParseIsEnd(tf_CData const *_pCharacter, tf_CData const *_pEnd, tf_CTerm const *_pTerminators);
	template <typename tf_CData, typename tf_CPoints>
	inline_always bool fg_StrFloatParseIsPoint(tf_CData _Character, tf_CPoints const *_pPoints);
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
	;
}

namespace NMib::NStr::NPrivate
{
	extern template CStrDecimalMantissa fg_StrDecimalMantissa<uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *);
	extern template fp64 fg_StrDecimalDigitsToFloat<fp64, uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *, int64, bool);
	extern template fp32 fg_StrDecimalDigitsToFloat<fp32, uch8>(uch8 const *, uch8 const *, uch8 const *, uch8 const *, int64, bool);
#ifdef DMibPSignedType_ch8 // When ch8 is unsigned, the uch8 instantiations also cover ch8.
	extern template CStrDecimalMantissa fg_StrDecimalMantissa<ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *);
	extern template fp64 fg_StrDecimalDigitsToFloat<fp64, ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *, int64, bool);
	extern template fp32 fg_StrDecimalDigitsToFloat<fp32, ch8>(ch8 const *, ch8 const *, ch8 const *, ch8 const *, int64, bool);
#endif
	extern template fp64 fg_StrToFloatParseGeneral<false, uch8, fp64, uch8, uch8>(uch8 const * &, uch8 const *, fp64, uch8 const *, bool, uch8 const *, bool);
	extern template fp64 fg_StrToFloatParseGeneral<true, uch8, fp64, uch8, uch8>(uch8 const * &, uch8 const *, fp64, uch8 const *, bool, uch8 const *, bool);
	extern template fp32 fg_StrToFloatParseGeneral<false, uch8, fp32, uch8, uch8>(uch8 const * &, uch8 const *, fp32, uch8 const *, bool, uch8 const *, bool);
	extern template fp32 fg_StrToFloatParseGeneral<true, uch8, fp32, uch8, uch8>(uch8 const * &, uch8 const *, fp32, uch8 const *, bool, uch8 const *, bool);
}

namespace NMib::NStr
{
	template <bool tf_bUseMaxLen, typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail, tf_CPoints const *_pPoints);

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always auto fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail = false, tf_CPoints const *_pPoints = nullptr)
		-> tf_CReturn
	;
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm, typename tf_CPoints>
	inline_always auto fg_StrToFloatParse
		(
			tf_CData const * &_pStr
			, umint _MaxLen
			, tf_CReturn _FailValue
			, tf_CTerm const *_pStrTerminators
			, bool _bDontFail = false
			, tf_CPoints const *_pPoints = nullptr
		)
		-> tf_CReturn
	;

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail);
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloat(tf_CData const *_pStr, tf_CReturn _FailValue);

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators, bool _bDontFail);
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatParse(tf_CData const * &_pStr, tf_CReturn _FailValue);

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, umint _MaxLen, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatExact(tf_CData const *_pStr, tf_CReturn _FailValue);

	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_always tf_CReturn fg_StrToFloatParseExact(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators);
	template <typename tf_CData, typename tf_CReturn>
	inline_always tf_CReturn fg_StrToFloatParseExact(tf_CData const * &_pStr, tf_CReturn _FailValue);
}

#include "Malterlib_String_Parse_Float.hpp"
