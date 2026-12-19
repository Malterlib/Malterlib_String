// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NStr
{
	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	inline_small TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::COptionsStr::COptionsStr()
		: COptions(COptionsStatic())
		, m_Case(ECase_Default)
	{
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	inline_medium TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::TCStrFormatType_String(DMibKeepsArgument t_CStrDataType const *_pStr)
		: mp_pStr(_pStr)
		, mp_StrLen(_pStr ? CTStrTraits::CStrTraits::fs_StrLen(_pStr) : 0)
	{
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	inline_small TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::TCStrFormatType_String(DMibKeepsArgument t_CStrDataType const *_pStr, aint _StrLen)
		: mp_pStr(_pStr)
		, mp_StrLen(_StrLen)
	{
		DMibFastCheck(CTStrTraits::CStrTraits::fs_StrLen(_pStr, _StrLen) == _StrLen);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	inline_small TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::TCStrFormatType_String(DMibKeepsArgument t_CStrDataType const *_pStr, aint _StrLen, bool _bCheckSize)
		: mp_pStr(_pStr)
		, mp_StrLen(CTStrTraits::CStrTraits::fs_StrLen(_pStr, _StrLen))
	{
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	umint TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Destruct()
	{
		if constexpr (mc_bNeedDestruct)
			this->~TCStrFormatType_String();
		return sizeof(*this);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Move(t_CFormatter &_Formatter)
	{
		_Formatter.template f_Alloc<TCStrFormatType_String>(mp_pStr, mp_StrLen);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_AddToStr
		(
			TCStr<CTStrTraits> &_String
			, aint &_CurrentStrLen
			, CChar const *_pFormat
			, t_CFormatter const &_ArgData
		)
		const
	{
		COptionsStr Options;

		if (_pFormat)
		{
			using CStrType = decltype((mp_pStr));

			TICStrFormatType_ParseOptionsArgs<CStrType, TCStrFormatType_String, COptionsStr> Args(mp_pStr, *this, _String, _CurrentStrLen, Options, _ArgData);
			CSuper::fs_ParseOptions(Args, _pFormat);
		}
		fsp_AddToStr<CTStrTraits::CStrTraits::mc_Type, t_Type>(_String, _CurrentStrLen, Options, mp_pStr, mp_StrLen);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	aint TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Get_aint() const
	{
		return CTStrTraits::CStrTraits::fs_StrToInt(mp_pStr, mp_StrLen, (aint)0);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	fp32 TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Get_fp32() const
	{
		return CTStrTraits::CStrTraits::fs_StrToFloatExact(mp_pStr, mp_StrLen, fp32::fs_Zero());
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	fp64 TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Get_fp64() const
	{
		return CTStrTraits::CStrTraits::fs_StrToFloatExact(mp_pStr, mp_StrLen, fp64::fs_Zero());
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_Visit(CVisitor &_Extractor) const
	{
		if constexpr (sizeof(t_CStrDataType) == sizeof(CChar))
			_Extractor((CChar const *)mp_pStr);
		else
		{
			TCStr<CTStrTraits> Temp = mp_pStr;

			_Extractor(Temp.f_GetStr());
		}
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void const *TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_GetTypeID() const
	{
		return &mcp_bTypeID;
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	bool TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_IsSame(void const *_pRight) const
	{
		auto pRight = static_cast<TCStrFormatType_String const *>(_pRight);

		if (mp_StrLen != pRight->mp_StrLen)
			return false;

		if (fg_StrCmp(mp_pStr, pRight->mp_pStr, mp_StrLen) != 0)
			return false;

		return true;
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	template <typename tf_CData, typename tf_CFormatType, typename tf_COptions>
	inline_small auto TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::f_ParseOption
		(
			TICStrFormatType_ParseOptionsArgs<tf_CData, tf_CFormatType, tf_COptions> &_Args
			, COption &_Option
		)
		const
		-> aint
	{
		switch (_Option.m_FormatTypes.m_Format1)
		{
		case 'C':
			{
				switch (_Option.m_FormatTypes.m_Format2)
				{
				case 'U': _Args.m_Options.m_Case = COptionsStr::ECase_Upper; break;
				case 'L': _Args.m_Options.m_Case = COptionsStr::ECase_Lower; break;
				case 'C': _Args.m_Options.m_Case = COptionsStr::ECase_Capitalize; break;
				case 'D': _Args.m_Options.m_Case = COptionsStr::ECase_Decapitalize; break;
				default: return CSuper::f_ParseOption(_Args, _Option); break;
				}
				return true;
			}
			break;
		}
		return CSuper::f_ParseOption(_Args, _Option);
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::fs_AddToStrStatic(TCStr<CTStrTraits> &_String, aint &_CurrentStrLen, t_CStrDataType const *_pValue)
	{
		COptionsStr Options;
		fsp_AddToStr<CTStrTraits::CStrTraits::mc_Type, t_Type>(_String, _CurrentStrLen, Options, _pValue, CTStrTraits::CStrTraits::fs_StrLen(_pValue));
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::fs_AddToStrStatic
		(
			TCStr<CTStrTraits> &_String
			, aint &_CurrentStrLen
			, t_CStrDataType const *_pValue
			, COptionsStr &_Options
		)
	{
		fsp_AddToStr<CTStrTraits::CStrTraits::mc_Type, t_Type>(_String, _CurrentStrLen, _Options, _pValue, CTStrTraits::CStrTraits::fs_StrLen(_pValue));
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	template <CStrTypeUnderlying tf_DestinationType, CStrTypeUnderlying tf_SourceType, typename tf_COptions>
	inline_small auto TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::fsp_AddToStr
		(
			TCStr<CTStrTraits> &_String
			, aint &_CurrentStrLen
			, tf_COptions &_Options
			, CChar const *_pValue
			, umint _StrLen
		)
		-> TCEnableIf<tf_DestinationType == tf_SourceType, void>
	{
		if (_Options.m_Case)
		{
			auto fAddStr = [&](CChar *_pTemp)
				{
					switch (_Options.m_Case)
					{
					case COptionsStr::ECase_Upper: CTStrTraits::CStrTraits::fs_StrUpperCase(_pTemp, _pValue, _StrLen); break;
					case COptionsStr::ECase_Lower: CTStrTraits::CStrTraits::fs_StrLowerCase(_pTemp, _pValue, _StrLen); break;
					case COptionsStr::ECase_Capitalize:
						CTStrTraits::CStrTraits::fs_StrUpperCase(_pTemp, _pValue, 1);
						NMemory::fg_ObjectCopy(_pTemp + 1, _pValue + 1, _StrLen - 1);
						break;
					case COptionsStr::ECase_Decapitalize:
						CTStrTraits::CStrTraits::fs_StrLowerCase(_pTemp, _pValue, 1);
						NMemory::fg_ObjectCopy(_pTemp + 1, _pValue + 1, _StrLen - 1);
						break;
					default: DMibSafeCheck(0, "Case is wrong"); break;
					}

					if (_Options.m_bSimpleAlign)
						CSuper::fs_AddSubStrToStrSimple(_String, _CurrentStrLen, _Options, _pTemp, _StrLen);
					else
						CSuper::fs_AddSubStrToStr(_String, _CurrentStrLen, _Options, _pTemp, _StrLen, 0);
				}
			;
			if ((_StrLen + 1) < (512 / sizeof(CChar)))
			{
				CChar TempStr[512 / sizeof(CChar)];
				fAddStr(TempStr);
			}
			else
			{
				umint AllocLen = sizeof(CChar) * (_StrLen + 1);
				CChar *pTempStr = (CChar *)CTStrTraits::CStrTraits::CAllocator::f_Alloc(AllocLen);
				if (!pTempStr)
					return;
				fAddStr(pTempStr);
				CTStrTraits::CStrTraits::CAllocator::f_Free(pTempStr, AllocLen);
			}
		}
		else
		{
			if (_Options.m_bSimpleAlign)
				CSuper::fs_AddSubStrToStrSimple(_String, _CurrentStrLen, _Options, _pValue, _StrLen);
			else
				CSuper::fs_AddSubStrToStr(_String, _CurrentStrLen, _Options, _pValue, _StrLen, 0);
		}
	}

	template <typename t_CFormatter, typename t_CStrDataType, CStrTypeUnderlying t_Type>
	template <CStrTypeUnderlying tf_DestinationType, CStrTypeUnderlying tf_SourceType, typename tf_COptions, typename tf_CStrDataType>
	inline_small void TCStrFormatType_String<t_CFormatter, t_CStrDataType, t_Type>::fsp_AddToStr
		(
			TCStr<CTStrTraits> &_String
			, aint &_CurrentStrLen
			, tf_COptions &_Options
			, tf_CStrDataType const *_pValue
			, umint _StrLen
		)
	{
		TCStr<CTStrTraits> Converted;

		aint Size = 0;
		Converted.f_AddFromUnicodeIterator(Size, fg_GetUnicodeIterator(_pValue, _StrLen));
		Converted.f_SetStrLen(Size);

		fsp_AddToStr<tf_DestinationType, tf_DestinationType>(_String, _CurrentStrLen, _Options, Converted.f_GetStr(), Converted.f_GetLen());

		//t_Type;
	}

#define DMibStrStringFormatterImplementStr(d_Type, d_StrType) \
	template <typename t_CFormatter> \
	struct TCStringFormatter<t_CFormatter, d_Type *> \
	{ \
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, d_Type * const &_pData) \
		{ \
			_Formatter.template f_Alloc<CFormatType>(_pData);\
			return typename CFormatType::CStrFormatTypeClassifier();\
		} \
	};\
	template <typename t_CFormatter> \
	struct TCStringFormatter<t_CFormatter, TCByValue<d_Type *>> \
	{ \
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<d_Type *> const &_Data) \
		{ \
			_Formatter.template f_Alloc<CFormatType>(*_Data);\
			return typename CFormatType::CStrFormatTypeClassifier();\
		} \
	};

#define DMibStrStringFormatterImplementStrArray(d_Type, d_StrType) \
	template <typename t_CFormatter, aint t_Size> \
	struct TCStringFormatter<t_CFormatter, d_Type [t_Size] > \
	{ \
		using CData = d_Type[t_Size];\
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, CData const &_Data) \
		{ \
			if constexpr (NMib::NTraits::cIsConst<tf_CTypeWithConst>) \
				_Formatter.template f_Alloc<CFormatType>(_Data, t_Size - 1); \
			else \
				_Formatter.template f_Alloc<CFormatType>(_Data, t_Size - 1, true); \
			return typename CFormatType::CStrFormatTypeClassifier(); \
		} \
	};\
	template <typename t_CFormatter, aint t_Size> \
	struct TCStringFormatter<t_CFormatter, TCByValue<d_Type [t_Size]> > \
	{ \
		using CData = d_Type[t_Size];\
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<CData> const &_Data) \
		{ \
			_Formatter.template f_Alloc<CFormatType>(*_Data, t_Size - 1, true); \
			return typename CFormatType::CStrFormatTypeClassifier();\
		} \
	};\
	template <typename t_CFormatter> \
	struct TCStringFormatter<t_CFormatter, d_Type [] > \
	{ \
	public: \
		using CData = d_Type[];\
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, CData const &_Data) \
		{ \
			_Formatter.template f_Alloc<CFormatType>(_Data);\
			return typename CFormatType::CStrFormatTypeClassifier();\
		} \
	}; \
	template <typename t_CFormatter> \
	struct TCStringFormatter<t_CFormatter, TCByValue<d_Type []> > \
	{ \
	public: \
		using CData = d_Type[];\
		using CFormatType = TCStrFormatType_String<t_CFormatter, d_Type, d_StrType>; \
		template <typename tf_CTypeWithConst> \
		static inline_large typename CFormatType::CStrFormatTypeClassifier fs_CreateFormat(t_CFormatter &_Formatter, TCByValue<CData> const &_Data) \
		{ \
			_Formatter.template f_Alloc<CFormatType>(*_Data);\
			return typename CFormatType::CStrFormatTypeClassifier();\
		} \
	};
}
