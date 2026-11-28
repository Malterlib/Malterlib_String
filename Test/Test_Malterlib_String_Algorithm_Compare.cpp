// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/String/String>

namespace
{
	using namespace NMib;
	using namespace NMib::NStr;

	// Use a named array so the equal-string case exercises the comparison instead of the same-pointer shortcut.
	constexpr char16_t gc_Abc[] = u"abc";
	static_assert(fg_StrCmp(u"abc", u"abd", 100) < 0);
	static_assert(fg_StrCmp(gc_Abc, u"abc", 100) == 0);
	static_assert(fg_StrCmp(u"abc", u"ab", 100) > 0);
	static_assert(fg_StrCmp(u"abc", u"abd", 2) == 0);
	static_assert(fg_StrCmpNoCase(u"ABC", u"abc", 100) == 0);
	static_assert(fg_StrCmpNoCase(u"abc", u"ABD", 100) < 0);
	static_assert(fg_StrCmpNoCase(u"abc", u"ABD", 2) == 0);

	// CStrPtr can pass a bounded buffer without a terminator. Constant evaluation catches reads past the supplied length.
	constexpr char16_t gc_UnterminatedAbc[] = {u'a', u'b', u'c'};
	constexpr char16_t gc_UnterminatedAbcCopy[] = {u'a', u'b', u'c'};
	constexpr char16_t gc_UnterminatedAbd[] = {u'a', u'b', u'd'};
	static_assert(fg_StrCmp(gc_UnterminatedAbc, gc_UnterminatedAbcCopy, 3) == 0);
	static_assert(fg_StrCmp(gc_UnterminatedAbc, gc_UnterminatedAbd, 3) < 0);
	static_assert(fg_StrCmp(gc_UnterminatedAbc, gc_UnterminatedAbd, 0) == 0);
	static_assert(fg_StrCmpNoCase(gc_UnterminatedAbc, gc_UnterminatedAbcCopy, 3) == 0);
	static_assert(fg_StrCmpNoCase(gc_UnterminatedAbc, gc_UnterminatedAbd, 3) < 0);

	struct CCompare_Tests : public NMib::NTest::CTest
	{
		void f_DoTests();

	private:
		void fp_UnsignedOrderingTests();
		void fp_Utf8OrderingTests();
	};

	void CCompare_Tests::f_DoTests()
	{
		DMibTestSuite("Compare")
		{
			fp_UnsignedOrderingTests();
			fp_Utf8OrderingTests();
		};
	}

	void CCompare_Tests::fp_UnsignedOrderingTests()
	{
		// ch8 is a signed character type on most platforms, so a byte with
		// the high bit set reads back as negative. fg_StrCmp must still
		// order bytes as unsigned values, otherwise non-ASCII (UTF-8) text
		// sorts incorrectly. This is a regression guard for the signed-byte
		// comparison bug.
		ch8 const High[] = {(ch8)0xff, 0};
		ch8 const HighCopy[] = {(ch8)0xff, 0};
		ch8 const Low[] = {(ch8)0x01, 0};

		DMibTestCategory("UnsignedOrdering")
		{
			{
				DMibTestPath("HighByteGreaterThanLow");
				DMibExpect(fg_StrCmp(High, Low), >, 0);
			}
			{
				DMibTestPath("LowByteLessThanHigh");
				DMibExpect(fg_StrCmp(Low, High), <, 0);
			}
			{
				DMibTestPath("HighByteEqual");
				DMibExpect(fg_StrCmp(High, HighCopy), ==, 0);
			}
		};
	}

	void CCompare_Tests::fp_Utf8OrderingTests()
	{
		DMibTestCategory("Utf8Ordering")
		{
			// "é" (U+00E9) encodes as the bytes 0xC3 0xA9 in UTF-8. Its
			// leading byte is greater than 'A' (0x41) as an unsigned value,
			// so the accented string must sort after the ASCII one.
			ch8 const Accented[] = {(ch8)0xc3, (ch8)0xa9, 0};
			ch8 const Ascii[] = {(ch8)0x41, 0};

			{
				DMibTestPath("AccentedAfterAscii");
				DMibExpect(fg_StrCmp(Accented, Ascii), >, 0);
			}
			{
				DMibTestPath("AsciiBeforeAccented");
				DMibExpect(fg_StrCmp(Ascii, Accented), <, 0);
			}
		};
	}

	// char8_t has no widening traits. char16_t and wchar_t exercise the platform-dependent traits.
	static_assert(NTraits::cIsSigned<TCChooseStrCompareType<char8_t, char8_t>::CType>);
	static_assert(sizeof(TCChooseStrCompareType<char8_t, char8_t>::CType) > sizeof(char8_t));
	static_assert(NTraits::cIsSigned<TCChooseStrCompareType<char16_t, char16_t>::CType>);
	static_assert(sizeof(TCChooseStrCompareType<char16_t, char16_t>::CType) > sizeof(char16_t));
	static_assert(NTraits::cIsSigned<TCChooseStrCompareType<wchar_t, wchar_t>::CType>);
	static_assert(sizeof(TCChooseStrCompareType<wchar_t, wchar_t>::CType) > sizeof(wchar_t));
	static_assert(fg_StrCmp(u8"abc", u8"abd") < 0);
	static_assert(fg_StrCmp(u8"abd", u8"abc") > 0);
	static_assert(fg_StrCmp(u8"abc", u8"abd", 3) < 0);
	static_assert(fg_StrCmpNoCase(u8"abc", u8"ABD") < 0);
	static_assert(fg_StrCmpNoCase(u8"abc", u8"ABD", 3) < 0);
	static_assert(fg_StrCmpMaxLengthAware<false, true, true>(u8"abc", 3, u8"abd", 3, 3) < 0);
	static_assert(fg_StrCmp(u"abc", u"abd") < 0);
	static_assert(fg_StrCmp(u"abc", u"abd", 3) < 0);

	DMibTestRegister(CCompare_Tests, Malterlib::String::Algorithm::Compare);
}
