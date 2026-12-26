// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NStr
{
	template <typename t_CChar>
	struct TCStrImp_Dynamic_StringData
	{
		DMibUnverified DMibReturnsPart() inline_small t_CChar *f_GetData();
		DMibUnverified DMibReturnsPart() inline_small t_CChar const *f_GetData() const;
		inline_small umint f_GetMemorySize() const;
		inline_small void f_SetLength(umint _MemoryLen);
		inline_small void f_RefCountIncrease();
		inline_small bool f_RefCountDecrease();

		static constexpr umint mc_InvalidStrLen = ((umint(1) << (sizeof(umint) * 8 - 2))) - 1;

		NAtomic::TCAtomicIndeterminate<umint> m_RefCount{1};
		umint m_Len:sizeof(umint) * 8 - 2 = 0;
		umint m_bReserved:1 = 0;
		umint m_bConstant:1 = 0;
		umint m_StrLen:sizeof(umint) * 8 - 2 = mc_InvalidStrLen;
		umint m_UserData:2 = 0;
	};

	template <umint t_nChars, typename t_CChar>
	struct TCStrConstData : public TCStrImp_Dynamic_StringData<t_CChar>
	{
		using CChar = t_CChar;

		constexpr TCStrConstData(t_CChar const (&_String)[t_nChars], uint8 _UserData = 0);

		inline_always constexpr TCStrConstData &f_SetUserData(uint8 _UserData);

		static constexpr umint mc_nChars = t_nChars;

		t_CChar m_Data[t_nChars];
	};

	template <typename t_CChar>
	struct TCStrImp_Dynamic_EmptyStringData : public TCStrImp_Dynamic_StringData<t_CChar>
	{
		constexpr TCStrImp_Dynamic_EmptyStringData();

		DMibUnverified DMibReturnsPart() inline_always constexpr TCStrImp_Dynamic_StringData<t_CChar> *f_MutableData() const;

		t_CChar m_StringData[1] = {0};
	};

	template <typename t_CChar>
	struct TCStrImp_Dynamic_EmptyStringDataImp
	{
		static constexpr TCStrImp_Dynamic_EmptyStringData<t_CChar> const mc_Instance = {};
	};

	extern template struct TCStrImp_Dynamic_StringData<ch8>;
	extern template struct TCStrImp_Dynamic_StringData<ch16>;
	extern template struct TCStrImp_Dynamic_StringData<ch32>;

	extern template struct TCStrImp_Dynamic_EmptyStringData<ch8>;
	extern template struct TCStrImp_Dynamic_EmptyStringData<ch16>;
	extern template struct TCStrImp_Dynamic_EmptyStringData<ch32>;

	extern template struct TCStrImp_Dynamic_EmptyStringDataImp<ch8>;
	extern template struct TCStrImp_Dynamic_EmptyStringDataImp<ch16>;
	extern template struct TCStrImp_Dynamic_EmptyStringDataImp<ch32>;

	template <typename t_CStrTraits>
	struct TCStrImp_Dynamic
	{
		using CChar = typename t_CStrTraits::CChar;
		using CImpParams = typename t_CStrTraits::CParams;
		using CAllocator = typename CImpParams::CAllocator;

		using CData = TCStrImp_Dynamic_StringData<CChar>;

		constexpr TCStrImp_Dynamic() = default;
		inline_medium constexpr TCStrImp_Dynamic(TCStrImp_Dynamic const &_From);
		constexpr TCStrImp_Dynamic(DMibKeepsArgument CData const &_Data);
		inline_medium TCStrImp_Dynamic(TCStrImp_Dynamic &&_From);

		constexpr ~TCStrImp_Dynamic();

		inline_medium void f_Assign(TCStrImp_Dynamic const &_From);
		inline_medium void f_Assign(TCStrImp_Dynamic &&_From);
		constexpr inline_medium void f_Destroy();
		constexpr inline_small void f_Clear();

		inline_small constexpr void f_SetDefault();
		inline_small constexpr bool f_IsDefault();

		inline_always bool f_IsSameWeak(TCStrImp_Dynamic const &_Right) const;
		inline_always bool f_IsConstant() const;
		constexpr inline_small bool f_IsEmpty() const;

		void f_SetUserData(uint8 _Data);
		uint8 f_GetUserData() const;

		DMibReturnsPart() constexpr inline_small CChar const *f_GetStr() const;
		DMibReturnsPart() inline_small CChar *f_GetStrWritable() const;

		inline_small umint f_GetRefCount() const;

		constexpr inline_medium aint f_GetStrLen() const;
		inline_medium void f_SetStrLen(aint _Len);

		constexpr inline_small aint f_GetAllocLength() const;
		static constexpr inline_small bool fs_FastLen();

		void f_Reserve(umint _Len);
		inline_small void f_MakeUnique();
		inline aint f_CreateWritableBuffer(aint _Length, bool _bDiscard);
		inline_small void f_TrimSize(umint _Length, umint _MaxExtraChars = mc_MaxExtraChars);

		inline_never static void fs_ThrowLengthException();

		static constexpr umint mc_MaxAllocChars = (TCLimitsInt<umint>::mc_Max - sizeof(CData)) / sizeof(CChar);
		static constexpr umint mc_MaxStrLen = mc_MaxAllocChars < CData::mc_InvalidStrLen ? mc_MaxAllocChars : CData::mc_InvalidStrLen;
		static constexpr bool mc_bNothrowAssign = true;
		static constexpr bool mc_bAllocatesMemory = true;
		static constexpr bool mc_bInitConstStr = false;
		static constexpr bool mc_bIsNullTerminated = true;
		static constexpr umint mc_MaxExtraChars = CImpParams::mc_MaxExtraChars;

		DMibOwnedPart DMibSharedPart CData *m_pData = TCStrImp_Dynamic_EmptyStringDataImp<CChar>::mc_Instance.f_MutableData();

	private:
		aint fp_CreateWritableBuffer(aint _Length, bool _bDiscard);
		umint fp_CalcNewSize(umint _Length);
		umint fp_GetOldAllocSize();
		void fp_TrimSize(umint _Length, umint _NeededSize);
	};

	template <typename t_CStr>
	struct TCStrConst
	{
		t_CStr const &m_Str;
		t_CStr::CChar const *m_pStr;
	};

	template <umint t_nChars, typename t_CChar>
	struct TCStrConstDataAndStr;

	template <umint t_nChars>
	struct TCStrConstDataAndStr<t_nChars, ch8>
	{
		DMibReturnsPart() constexpr operator NStr::CStr const & () const;
		DMibReturnsPart() constexpr operator TCStrConst<NStr::CStr> () const;

		TCStrConstData<t_nChars, ch8> const m_StrData;
		CStr const m_Str{CStrInitGeneral(), m_StrData};
	};

	template <umint t_nChars>
	struct TCStrConstDataAndStr<t_nChars, ch16>
	{
		constexpr operator NStr::CWStr const & () const;
		constexpr operator TCStrConst<NStr::CWStr> () const;

		TCStrConstData<t_nChars, ch16> const m_StrData;
		CWStr const m_Str{CStrInitGeneral(), m_StrData};
	};

	template <umint t_nChars>
	struct TCStrConstDataAndStr<t_nChars, ch32>
	{
		constexpr operator NStr::CUStr const & () const;
		constexpr operator TCStrConst<NStr::CUStr> () const;

		TCStrConstData<t_nChars, ch32> const m_StrData;
		CUStr const m_Str{CStrInitGeneral(), m_StrData};
	};

	template <TCStrConstData t_Data>
	constexpr TCStrConstDataAndStr<decltype(t_Data)::mc_nChars, typename decltype(t_Data)::CChar> gc_Str{t_Data};
}
