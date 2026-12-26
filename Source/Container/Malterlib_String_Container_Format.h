// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include "Malterlib_String_Container_FormatPrivate.hpp"

namespace NMib::NStr
{
	template <typename t_CTCStrTraits>
	struct TCStr;

	enum class EStringFormatTypeFlag : uint8
	{
		mc_None           = 0
		, mc_NeedDestruct = fg_Bit(0)
		, mc_NeedDealloc  = fg_Bit(1)
	};

	namespace NPrivate
	{
		template <typename t_CDataToTest, typename t_CClassToTestAgainst>
		struct TCHasFormatClassHelper;
	}

	template <typename t_CDataToTest, typename t_CClassToTestAgainst>
	concept cHasFormatClass = NPrivate::TCHasFormatClassHelper<t_CDataToTest, t_CClassToTestAgainst>::mc_bValue;

	template <typename t_CTCStrTraits>
	struct TCFormat
	{
		using CChar = typename t_CTCStrTraits::CStrTraits::CChar;
		using CAllocator = typename t_CTCStrTraits::CStrTraits::CAllocator;
		using CString = TCStr<t_CTCStrTraits>;
		using CTStrTraits = t_CTCStrTraits;
		using CFomatArgType = TICStrFormatType<TCFormat>;

		TCFormat(TCFormat &&_Other);
		TCFormat(TCFormat const &_Other) = delete;

		explicit inline_medium TCFormat(DMibKeepsArgument CChar const *_pFormatStr);
		template <typename tf_CTCStrTraits>
		explicit inline_medium TCFormat(DMibKeepsArgument TCStr<tf_CTCStrTraits> const &_Format);

		~TCFormat();

		TCFormat &operator = (TCFormat const &_Other) = delete;
		TCFormat &operator = (TCFormat &&_Other);

		void f_MoveFormats(TCFormat &&_Other);
		inline_medium void *f_AllocSpace(umint _Size, EStringFormatTypeFlag &_Flags);

		template <typename tf_CType, typename ...tfp_CParams>
		inline_medium tf_CType *f_Alloc(tfp_CParams && ...p_Params);

		DMibReturnsPart() inline_medium TICStrFormatType<TCFormat> const *f_GetArg(aint _iArgument) const;

		umint f_GetNumArgs() const;
		bool f_IsEmpty() const;

		void f_ClearFormats();

		bool operator == (TCFormat const &_Right) const noexcept;

		inline_small void f_FormatToStr(TCStr<t_CTCStrTraits> &_Str) const;
		inline_small void f_FormatToStrConcat(TCStr<t_CTCStrTraits> &_Str) const;
		inline_small void f_FormatArgumentsToStr(TCStr<t_CTCStrTraits> &_Str) const;
		inline_small void f_FormatArgumentsToStrConcat(TCStr<t_CTCStrTraits> &_Str) const;
		void f_SetFormatStr(DMibKeepsArgument CChar const *_pFormatStr);
		TCStr<t_CTCStrTraits> f_GetStr() const;
		TCStr<t_CTCStrTraits> operator ^ (umint _nCopies) const;

		template <typename tf_CStr>
		void f_Format(tf_CStr &o_FormatInto) const;

		template <typename tf_CType>
		inline_small TCFormat &operator << (tf_CType const &_Type) &
			requires
			( // This type has no formatter defined for it. If you want to use the binary formatter use fg_FormatAsBinary wrapper.
				!cHasFormatClass<tf_CType, EStrTypeClassUntyped>
			)
		;

		template <typename tf_CType>
		inline_small TCFormat &operator << (tf_CType &_Type) &
			requires
			( // This type has no formatter defined for it. If you want to use the binary formatter use fg_FormatAsBinary wrapper.
				!cHasFormatClass<tf_CType, EStrTypeClassUntyped>
			)
		;

		template <typename tf_CType>
		inline_small TCFormat &&operator << (tf_CType const &_Type) &&
			requires
			( // This type has no formatter defined for it. If you want to use the binary formatter use fg_FormatAsBinary wrapper.
				!cHasFormatClass<tf_CType, EStrTypeClassUntyped>
			)
		;

		template <typename tf_CType>
		inline_small TCFormat &&operator << (tf_CType &_Type) &&
			requires
			( // This type has no formatter defined for it. If you want to use the binary formatter use fg_FormatAsBinary wrapper.
				!cHasFormatClass<tf_CType, EStrTypeClassUntyped>
			)
		;

		template <typename tf_CType>
		static auto fs_GetFormatClassifier(tf_CType const &_Type) -> decltype(TCStringFormatterAll<TCFormat, tf_CType>::fs_CreateFormat(*((TCFormat *)0), _Type)); // Only used compile time

		static constexpr EStrType mc_Type = t_CTCStrTraits::CStrTraits::mc_Type;

	private:
		void fp_AddFormat(TICStrFormatType<TCFormat> *_pFormat, EStringFormatTypeFlag _Flags);
		inline_small TICStrFormatType<TCFormat> **fp_GetFormatList() const;
		DMibUnverified DMibReturnsPart() inline_small TICStrFormatType<TCFormat> const *fp_GetFormatEntry(aint _iEntry) const;
		void *fp_AllocSpace(int _Bytes);

		template <bool tf_bConcat>
		static void fsp_FormatArguments(TCFormat const &_Format, TCStr<t_CTCStrTraits> &_ToStr);

		template <bool tf_bConcat>
		static void fsp_FormatArgList(TCFormat const &_Format, CChar const *_pFormat, TCStr<t_CTCStrTraits> &_ToStr);

		static constexpr umint mcp_StaticFormats = 16;
		static constexpr umint mcp_StaticSpace = mcp_StaticFormats * 4;

		uaint mp_nFormats;
		mutable aint mp_iCurrentArgument;
		TICStrFormatType<TCFormat> **mp_pFormats;
		CChar const *mp_pFormatStr;

		TICStrFormatType<TCFormat> *mp_StaticFormatStorage[mcp_StaticFormats];
		NContainer::TCVector<TICStrFormatType<TCFormat> *, CAllocator> mp_DynamicFormatStorage;

		aint mp_AllocSpace[mcp_StaticSpace];
		int mp_iCurrentAlloc;
	};

	struct CStrFormatBinaryWrapper
	{
		template <typename tf_CType>
		CStrFormatBinaryWrapper(DMibKeepsArgument tf_CType const &_Data);
		CStrFormatBinaryWrapper(DMibKeepsArgument void const *_pData, umint _Size);

		void const *f_GetArray() const;
		umint f_GetSize() const;

	private:
		void const *mp_pData;
		umint mp_Size;
	};

	struct CStrFormatBinaryWrapperUntyped : public CStrFormatBinaryWrapper
	{
		template <typename tf_CType>
		CStrFormatBinaryWrapperUntyped(DMibKeepsArgument tf_CType &_Data);
	};

	template <typename t_CFormatter, typename t_CToFormat, bool t_bByReference>
	struct TCStrFormatType_Inline;

	template <typename t_CFormatter, typename t_CData>
	struct TCStringFormatter : public NPrivate::TCStringFormatterHelper<t_CFormatter, t_CData>
	{
	};

	template <typename t_CFormatter, typename t_CData, typename t_CTypeWithConst>
	struct TCStringFormatterAll
	{
		using CStringFormatter = typename NPrivate::TCDetermineStringFormatter<t_CFormatter, t_CData>::CType;
		using CFormatType = typename CStringFormatter::CFormatType;

		static auto fs_CreateFormat(t_CFormatter &_Formatter, t_CData const &_Data) -> decltype(CStringFormatter::template fs_CreateFormat<t_CTypeWithConst>(_Formatter, _Data));
	};

	template <typename tf_CData>
	CStrFormatBinaryWrapper fg_FormatAsBinary(tf_CData const &_Data);

	template <typename tf_CFormatter, typename tf_CData>
	inline_small typename TCStringFormatterAll<tf_CFormatter, tf_CData>::CFormatType fg_GetStringFormatType(tf_CFormatter &_Formatter, tf_CData const &_Data);

	template <typename tf_CFormatter, typename tf_CData>
	inline_small typename NPrivate::TCDetermineStringFormatterReturnType<tf_CFormatter, tf_CData>::CType fg_CreateStringFormatter(tf_CFormatter &_Formatter, tf_CData const &_Data);

	template <typename tf_CFormat>
	inline_always void fg_AddFormatParams(tf_CFormat &_Format);

	template <typename tf_CFormat, typename tf_CFirst, typename ...tfp_CParams>
	inline_always void fg_AddFormatParams(tf_CFormat &_Format, tf_CFirst &&_First);

	template <typename tf_CFormat, typename tf_CFirst, typename ...tfp_CParams>
	inline_always void fg_AddFormatParams(tf_CFormat &_Format, tf_CFirst &&_First, tfp_CParams && ...p_Params);

	template <typename tf_CReturnString, typename tf_CFormat, typename ...tfp_CParams>
	tf_CReturnString fg_Format(tf_CFormat const &_Format, tfp_CParams && ...p_Params);

	template <typename tf_CReturnString, typename tf_CFormat, typename ...tfp_CParams>
	void fg_AppendFormat(tf_CReturnString &_String, tf_CFormat const &_Format, tfp_CParams && ...p_Params);
}

#include "Malterlib_String_Container_Format.hpp"
