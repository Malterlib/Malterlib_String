// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	inline_always CStr::CFormat operator ""_f (DMibReturnsPart() char const *_pStr, std::size_t _Len);
	inline_always CWStr::CFormat operator ""_f (DMibReturnsPart() ch16 const *_pStr, std::size_t _Len);
	inline_always CUStr::CFormat operator ""_f (DMibReturnsPart() ch32 const *_pStr, std::size_t _Len);
}

#include "Malterlib_String_FormatLiteral.hpp"
