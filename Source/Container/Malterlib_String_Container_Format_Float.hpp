// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_medium TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::COptionsFloat::COptionsFloat()
		: COptions(COptionsStatic())
	{
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::TCStrFormatType_Float(CFloatIn const &_Value)
		: mp_Value(_Value)
	{
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	umint TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>::f_Destruct()
	{
		if constexpr (mc_bNeedDestruct)
			this->~TCStrFormatType_Float();
		return sizeof(*this);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>::f_Move
		(
			t_CFormatter &_Formatter
		)
	{
		DMibFastCheck(!t_bReference); // Not supported
		if constexpr (!t_bReference)
			_Formatter.template f_Alloc<TCStrFormatType_Float>(mp_Value);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_DefaultValue()
		-> CFloat
	{
		return CFloat(fp32(0.0f));
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_Modulus(CFloat const &_Value, CFloat const &_Modulus)
		-> CFloat
	{
		return _Value.f_Mod(_Modulus);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_BitwiseOr(CFloat const &_Left, CFloat const &_Right)
		-> CFloat
	{
		return _Left;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_BitwiseAnd(CFloat const &_Left, CFloat const &_Right)
		-> CFloat
	{
		return _Left;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_BitwiseXor(CFloat const &_Left, CFloat const &_Right)
		-> CFloat
	{
		return _Left;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_BitwiseNot(CFloat const &_Right)
		-> CFloat
	{
		return _Right;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	template <typename tf_CData, typename tf_CReturn, typename tf_CTerm>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_StrToData(tf_CData const * &_pStr, tf_CReturn _FailValue, tf_CTerm const *_pStrTerminators)
		-> tf_CReturn
	{
		return fg_StrToFloatParseExact(_pStr, _FailValue, _pStrTerminators);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	template <typename tf_CArgument>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::CXprImplementation::fs_GetArgumentValue(tf_CArgument *_pArg)
		-> decltype(_pArg->f_Get_fp64())
	{
		return _pArg->f_Get_fp64();
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	template <typename tf_CData, typename tf_CFormatType, typename tf_COptions>
	inline_small auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::f_ParseOption(TICStrFormatType_ParseOptionsArgs<tf_CData, tf_CFormatType, tf_COptions> &_Args, COption &_Option) const
		-> aint
	{
		switch (_Option.m_FormatTypes.m_Format1)
		{
		case 'F':
			{
				switch (_Option.m_FormatTypes.m_Format2)
				{
				case 'F':
					{
						CChar const *pToCompare = _Option.m_pDataStart;

						switch (*pToCompare)
						{
						case 'E': _Args.m_Options.m_FloatFormat = COptionsFloat::EFloatFormat_Exponent; break;
						case 'e': _Args.m_Options.m_FloatFormat = COptionsFloat::EFloatFormat_ExponentLowerCase; break;
						case 'S': _Args.m_Options.m_FloatFormat = COptionsFloat::EFloatFormat_Shortest; break;
						case 's': _Args.m_Options.m_FloatFormat = COptionsFloat::EFloatFormat_ShortestLowerCase; break;
						case 'F':
						case 'f':
							_Args.m_Options.m_FloatFormat = COptionsFloat::EFloatFormat_Fixed;
							break;
						default: goto ReturnDefault;
						}
					}
					break;
				case 'D':
					{
						CChar const *pToCompare = _Option.m_pDataStart;

						switch (fg_CharUpperCase(*pToCompare))
						{
						case 'B': _Args.m_Options.m_MinDigits = -2; break;
						case 'S': _Args.m_Options.m_MinDigits = -1; break;
						case 'R': _Args.m_Options.m_MinDigits = COptionsFloat::mc_MinDigitsRoundTrip; break;
						default:
							{
								_Args.m_Options.m_MinDigits = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(-1));

								// An indirect fd argument can equal the internal code for fdr. Only the explicit option may select that mode.
								if (_Args.m_Options.m_MinDigits == COptionsFloat::mc_MinDigitsRoundTrip)
									_Args.m_Options.m_MinDigits = -1;
							}
							break;
						}
					}

					break;
				case 'E':
					{
						_Args.m_Options.m_MinDecimals = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(-1));
					}
					break;
				case 'M':
					{
						_Args.m_Options.m_MaxDigits = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(-1));
					}
					break;
				case 'N':
					{
						_Args.m_Options.m_MaxDecimals = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(-1));
					}
					break;
				case 'S':
					{
						CChar const *pToCompare = _Option.m_pDataStart;

						switch (fg_CharUpperCase(*pToCompare))
						{
						case 'I': _Args.m_Options.m_bShowInf = 1; break;
						case 'D': _Args.m_Options.m_bShowDenormalized = 1; break;
						case 'N': _Args.m_Options.m_bShowNaN = 1; break;
						default: goto ReturnDefault; break;
						}
					}
					break;
				case 'H':
					{
						CChar const *pToCompare = _Option.m_pDataStart;

						switch (fg_CharUpperCase(*pToCompare))
						{
						case 'I': _Args.m_Options.m_bShowInf = 0; break;
						case 'D': _Args.m_Options.m_bShowDenormalized = 0; break;
						case 'N': _Args.m_Options.m_bShowNaN = 0; break;
						default: goto ReturnDefault; break;
						}
					}
					break;
				case 'R':
					{
						_Args.m_Options.m_bFractionOnly = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(0)) != 0;
					}
					break;
				case 'A':
					{
						_Args.m_Options.m_bAutoRemoveDigits = _Option.f_GetData_aint_NotSigned(_Args.m_Formatter, aint(0)) != 0;
					}
					break;
				default: goto ReturnDefault; break;
				}
				return true;
			}
			break;
		case 'N':
			{
				switch (_Option.m_FormatTypes.m_Format2)
				{
				case '+': _Args.m_Options.m_bSign = true; break;
				default: goto ReturnDefault; break;
				}
				return true;
			}
			break;
		case 'X':
			{
				switch (_Option.m_FormatTypes.m_Format2)
				{
				case 'P':
					CChar const *pParse = _Option.m_pDataStart;
					if (fg_CharUpperCase(*pParse) == 'R')
					{
						CSuper::template fp_EvalExpression<CXprImplementation>(_Args, pParse + 1);
						return true;
					}
					break;
				}
			}
		}
	ReturnDefault:
		return TICStrFormatType<t_CFormatter>::f_ParseOption(_Args, _Option);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_always void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::fsp_AddToStr(CString &_String, aint &_CurrentStrLen, COptionsFloat const &_Options, CFloat const &_Number)
	{
		static_assert(int(COptionsFloat::EFloatFormat_Fixed) == int(NPrivate::EStrFloatNotation_Fixed));
		static_assert(int(COptionsFloat::EFloatFormat_Exponent) == int(NPrivate::EStrFloatNotation_Exponent));
		static_assert(int(COptionsFloat::EFloatFormat_ExponentLowerCase) == int(NPrivate::EStrFloatNotation_ExponentLowerCase));
		static_assert(int(COptionsFloat::EFloatFormat_Shortest) == int(NPrivate::EStrFloatNotation_Shortest));
		static_assert(int(COptionsFloat::EFloatFormat_ShortestLowerCase) == int(NPrivate::EStrFloatNotation_ShortestLowerCase));
		static_assert(COptionsFloat::mc_MinDigitsRoundTrip == NPrivate::CStrFloatFormat::mc_MinDigitsRoundTrip);

		NPrivate::CStrFloatValue Value;
		if constexpr (NPrivate::gc_bStrFloatBigSignificand<CFloat>)
		{
			NPrivate::CStrBigUnsigned Significand;
			NPrivate::fg_StrFloatValue(_Number, &Significand, Value);
			fsp_AddValueToStr(_String, _CurrentStrLen, _Options, Value);
		}
		else
		{
			NPrivate::fg_StrFloatValue(_Number, nullptr, Value);
			fsp_AddValueToStr(_String, _CurrentStrLen, _Options, Value);
		}
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	inline_always void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::fsp_AddValueToStr(CString &_String, aint &_CurrentStrLen, COptionsFloat const &_Options, NPrivate::CStrFloatValue const &_Value)
	{
		constexpr NPrivate::CStrFloatType const &c_Type = NPrivate::gc_StrFloatType<CFloat>;

		NPrivate::CStrFloatFormat Format;
		Format.m_MinDigits = _Options.m_MinDigits;
		Format.m_MaxDigits = _Options.m_MaxDigits;
		Format.m_MinDecimals = _Options.m_MinDecimals;
		Format.m_MaxDecimals = _Options.m_MaxDecimals;
		Format.m_Notation = _Options.m_FloatFormat;
		Format.m_bSign = _Options.m_bSign;
		Format.m_bShowInfinity = _Options.m_bShowInf;
		Format.m_bShowNaN = _Options.m_bShowNaN;
		Format.m_bShowSubnormal = _Options.m_bShowDenormalized;
		Format.m_bFractionOnly = _Options.m_bFractionOnly;
		Format.m_bRemoveTrailingZeros = _Options.m_bAutoRemoveDigits;

		// The buffer fits even the smallest fp64 subnormal in fixed notation with the default precision.
		constexpr umint c_StackCapacity = 512;
		ch8 Digits[c_Type.m_MaxDigits];
		ch8 StackText[c_StackCapacity];
		aint SubStrStart = 0;
		umint Length = NPrivate::fg_StrFloatFormat(_Value, c_Type, Format, Digits, StackText, c_StackCapacity, SubStrStart);

		ch8 *pText = StackText;
		ch8 *pAllocated = nullptr;
		if (Length > c_StackCapacity)
		{
			pAllocated = pText = DMibNew ch8[Length];
			Length = NPrivate::fg_StrFloatFormat(_Value, c_Type, Format, Digits, pText, Length, SubStrStart);
		}

		auto Cleanup = g_OnScopeExit / [&]
			{
				if (pAllocated)
					delete [] pAllocated;
			}
		;

		auto fAdd = [&](CChar const *_pText) inline_always_lambda
			{
				if (_Options.m_bSimpleAlign)
					CSuper::fs_AddSubStrToStrSimple(_String, _CurrentStrLen, _Options, _pText, Length);
				else
					CSuper::fs_AddSubStrToStr(_String, _CurrentStrLen, _Options, _pText, Length, SubStrStart);
			}
		;

		if constexpr (sizeof(CChar) == sizeof(ch8))
			fAdd(reinterpret_cast<CChar const *>(pText));
		else
		{
			CChar StackCharacters[c_StackCapacity];
			CChar *pCharacters = StackCharacters;
			CChar *pAllocatedCharacters = nullptr;
			if (Length > c_StackCapacity)
				pAllocatedCharacters = pCharacters = DMibNew CChar[Length];

			auto CleanupCharacters = g_OnScopeExit / [&]
				{
					if (pAllocatedCharacters)
						delete [] pAllocatedCharacters;
				}
			;

			for (umint iCharacter = 0; iCharacter < Length; ++iCharacter)
				pCharacters[iCharacter] = CChar(pText[iCharacter]);

			fAdd(pCharacters);
		}
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>::f_AddToStr
		(
			CString &_String
			, aint &_CurrentStrLen
			, CChar const *_pFormat
			, t_CFormatter const &_ArgData
		)
		const
	{
		COptionsFloat Options;

		CFloat Number = mp_Value;

		if (_pFormat)
		{
			TICStrFormatType_ParseOptionsArgs<CFloat, TCStrFormatType_Float, COptionsFloat> Args(Number, *this, _String, _CurrentStrLen, Options, _ArgData);
			CSuper::fs_ParseOptions(Args, _pFormat);
		}

		fsp_AddToStr(_String, _CurrentStrLen, Options, Number);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::fs_AddToStrStatic(CString &_String, aint &_CurrentStrLen, CFloat const &_Value)
	{
		COptionsFloat Options;
		fsp_AddToStr(_String, _CurrentStrLen, Options, _Value);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::fs_AddToStrStatic(CString &_String, aint &_CurrentStrLen, CFloat const &_Value, COptionsFloat &_Options)
	{
		fsp_AddToStr(_String, _CurrentStrLen, _Options, _Value);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::f_Get_aint() const
		-> aint
	{
		return fg_Convert<aint>(mp_Value.f_ToInt());
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::f_Get_fp32() const
		-> fp32
	{
		return fp32(mp_Value);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::f_Get_fp64() const
		-> fp64
	{
		return fp64(mp_Value);
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	void TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>::f_Visit
		(
			CVisitor &_Extractor
		)
		const
	{
		if (sizeof(mp_Value) > sizeof(fp32))
			_Extractor(fp64(mp_Value));
		else
			_Extractor(fp32(mp_Value));
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>
		::f_GetTypeID() const
		-> void const *
	{
		return &mcp_bTypeID;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
		, bool t_bReference
	>
	auto TCStrFormatType_Float<t_CFormatter, t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage, t_bReference>::f_IsSame
		(
			void const *_pRight
		)
		const
		-> bool
	{
		auto pRight = static_cast<TCStrFormatType_Float const *>(_pRight);
		return mp_Value == pRight->mp_Value;
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
	>
	template <typename tf_CTypeWithConst>
	inline_large auto TCStringFormatter
		<
			t_CFormatter
			, NMib::NNumeric::TCFloat<t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage>
		>
		::fs_CreateFormat(t_CFormatter &_Formatter, CFloat const &_Data)
		-> typename CFormatType::CStrFormatTypeClassifier
	{
		_Formatter.template f_Alloc<CFormatType>(_Data);
		return typename CFormatType::CStrFormatTypeClassifier();
	}

	template
	<
		typename t_CFormatter
		, aint t_SignBits
		, aint t_ExponentBits
		, aint t_MantissaBits
		, aint t_PaddingBits
		, typename t_CImplicitFloat
		, bool t_bDummyOptimize
		, typename t_CIntegerStorage
	>
	template <typename tf_CTypeWithConst>
	inline_large auto TCStringFormatter
		<
			t_CFormatter
			, TCByValue<NMib::NNumeric::TCFloat<t_SignBits, t_ExponentBits, t_MantissaBits, t_PaddingBits, t_CImplicitFloat, t_bDummyOptimize, t_CIntegerStorage>>
		>
		::fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<CFloat> const &_Data)
		-> typename CFormatType::CStrFormatTypeClassifier
	{
		_Formatter.template f_Alloc<CFormatType>(*_Data);
		return typename CFormatType::CStrFormatTypeClassifier();
	}

#ifdef DMibPCanDo_fp32
	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, pfp32>::fs_CreateFormat(t_CFormatter &_Formatter, pfp32 const &_Data)
		-> decltype(TCStringFormatter<t_CFormatter, fp32>::template fs_CreateFormat<fp32>(_Formatter, _Data))
	{
		return TCStringFormatter<t_CFormatter, fp32>::template fs_CreateFormat<fp32>(_Formatter, reinterpret_cast<fp32 const &>(_Data));
	}

	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, TCByValue<pfp32>>::fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<pfp32> const &_Data)
	{
		return TCStringFormatter<t_CFormatter, TCByValue<fp32>>::template fs_CreateFormat<fp32>(_Formatter, reinterpret_cast<TCByValue<fp32> const &>(_Data));
	}
#endif
#ifdef DMibPCanDo_fp64
	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, pfp64>::fs_CreateFormat(t_CFormatter &_Formatter, pfp64 const &_Data)
		-> decltype(TCStringFormatter<t_CFormatter, fp64>::template fs_CreateFormat<fp64>(_Formatter, _Data))
	{
		return TCStringFormatter<t_CFormatter, fp64>::template fs_CreateFormat<fp64>(_Formatter, reinterpret_cast<fp64 const &>(_Data));
	}

	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, TCByValue<pfp64>>::fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<pfp64> const &_Data)
	{
		return TCStringFormatter<t_CFormatter, TCByValue<fp64>>::template fs_CreateFormat<fp64>(_Formatter, reinterpret_cast<TCByValue<fp64> const &>(_Data));
	}
#endif
#ifdef DMibPCanDo_fp80
	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, pfp80>::fs_CreateFormat(t_CFormatter &_Formatter, pfp80 const &_Data)
		-> decltype(TCStringFormatter<t_CFormatter, fp80>::template fs_CreateFormat<fp80>(_Formatter, _Data))
	{
		return TCStringFormatter<t_CFormatter, fp80>::template fs_CreateFormat<fp80>(_Formatter, reinterpret_cast<fp80 const &>(_Data));
	}

	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, TCByValue<pfp80>>::fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<pfp80> const &_Data)
	{
		return TCStringFormatter<t_CFormatter, TCByValue<fp80>>::template fs_CreateFormat<fp80>(_Formatter, reinterpret_cast<TCByValue<fp80> const &>(_Data));
	}
#endif
#ifdef DMibPCanDo_fp128
	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, pfp128>::fs_CreateFormat(t_CFormatter &_Formatter, pfp128 const &_Data)
		-> decltype(TCStringFormatter<t_CFormatter, fp128>::template fs_CreateFormat<fp128>(_Formatter, _Data))
	{
		return TCStringFormatter<t_CFormatter, fp128>::template fs_CreateFormat<fp128>(_Formatter, reinterpret_cast<fp128 const &>(_Data));
	}

	template <typename t_CFormatter>
	template <typename tf_CTypeWithConst>
	auto TCStringFormatter<t_CFormatter, TCByValue<pfp128>>::fs_CreateFormat(t_CFormatter &_Formatter, pfp128 const &_Data)
	{
		return TCStringFormatter<t_CFormatter, TCByValue<fp128>>::template fs_CreateFormat<fp128>(_Formatter, reinterpret_cast<TCByValue<fp128> const &>(_Data));
	}
#endif
}
