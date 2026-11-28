// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/String/String>

// The finds that walk a string backwards evaluate as constant expressions, which refuse a pointer before the start of a string.

namespace
{
	using namespace NMib;
	using namespace NMib::NStr;

	static_assert(fg_StrEndsWith(u"abc", u"bc"));
	static_assert(fg_StrEndsWith(u"abc", u"abc"));
	static_assert(fg_StrEndsWith(u"abc", u""));
	static_assert(fg_StrEndsWith(u"", u""));
	static_assert(!fg_StrEndsWith(u"", u"a"));
	static_assert(!fg_StrEndsWith(u"abc", u"xabc"));
	static_assert(!fg_StrEndsWith(u"abc", u"ab"));
	static_assert(fg_StrEndsWith(u"abc", u"bc", 3, 2));
	static_assert(fg_StrEndsWith(u"abc", u"abc", 3));
	static_assert(fg_StrEndsWithNoCase(u"aBC", u"Abc"));
	static_assert(fg_StrEndsWithNoCase(u"abc", u""));
	static_assert(!fg_StrEndsWithNoCase(u"abc", u"xABC"));

	static_assert(fg_StrFindCharReverse(u"abca", u'a') == 3);
	static_assert(fg_StrFindCharReverse(u"abc", u'a') == 0);
	static_assert(fg_StrFindCharReverse(u"abc", u'x') == -1);
	static_assert(fg_StrFindCharReverse(u"", u'x') == -1);
	static_assert(fg_StrFindCharReverse("", 'x') == -1);
	static_assert(fg_StrFindCharReverse("xbc", 'x') == 0);
	static_assert(fg_StrFindCharReverseNoCase("Xbc", 'x') == 0);
	static_assert(fg_StrFindCharReverseNoCase("", 'x') == -1);
	static_assert(fg_StrFindCharReverseNoCase(u"Abc", u'a') == 0);
	static_assert(fg_StrFindCharReverseNoCase(u"abc", u'x') == -1);
	static_assert(fg_StrFindCharReverse(u"abc", u'x', 3) == -1);

	static_assert(fg_StrFindReverse(u"abcabc", u"bc") == 4);
	static_assert(fg_StrFindReverse(u"abc", u"abc") == 0);
	static_assert(fg_StrFindReverse(u"abc", u"x") == -1);
	static_assert(fg_StrFindReverse(u"abc", u"xabc") == -1);
	static_assert(fg_StrFindReverse(u"abc", u"") == -1);
	static_assert(fg_StrFindReverse(u"", u"a") == -1);
	static_assert(fg_StrFindReverse(u"abc", u"x", 3) == -1);
	static_assert(fg_StrFindReverse(u"abc", u"x", 3, 1) == -1);
	static_assert(fg_StrFindReverseNoCase(u"aBcAbC", u"BC") == 4);
	static_assert(fg_StrFindReverseNoCase(u"abc", u"x") == -1);

	// Arrays without a terminator, as a CStrPtr gives the bounded finds with its length. A read past the end isn't a constant
	// expression, so these pass only when the finds stay within the limit.
	constexpr char16_t gc_Unterminated[] = {u'a', u'b', u'C'};
	constexpr char16_t gc_UnterminatedSet[] = {u'x', u'c'};
	static_assert(fg_StrLen(gc_Unterminated, 3) == 3);
	static_assert(fg_StrFindChar(gc_Unterminated, u'x', 3) == -1);
	static_assert(fg_StrFindChar(gc_Unterminated, u'C', 3) == 2);
	static_assert(fg_StrFindCharNoCase(gc_Unterminated, u'x', 3) == -1);
	static_assert(fg_StrFindCharNoCase(gc_Unterminated, u'c', 3) == 2);
	static_assert(fg_StrFindCharReverse(gc_Unterminated, u'a', 3) == 0);
	static_assert(fg_StrFindCharReverseNoCase(gc_Unterminated, u'x', 3) == -1);
	static_assert(fg_StrFindChars(gc_Unterminated, u"xy", 3) == -1);
	static_assert(fg_StrFindChars(gc_Unterminated, u"x", 3) == -1);
	static_assert(fg_StrFindCharsNoCase(gc_Unterminated, u"xc", 3) == 2);
	static_assert(fg_StrFindCharsReverse(gc_Unterminated, u"xy", 3) == -1);
	static_assert(fg_StrFindCharsReverseNoCase(gc_Unterminated, u"xA", 3) == 0);
	static_assert(fg_StrFindChars(gc_Unterminated, gc_UnterminatedSet, 3, 2) == -1);
	static_assert(fg_StrFindChars(gc_Unterminated, gc_UnterminatedSet, 3, 1) == -1);
	static_assert(fg_StrFindCharsNoCase(gc_Unterminated, gc_UnterminatedSet, 3, 2) == 2);
	static_assert(fg_StrFindCharsNoCase(gc_Unterminated, gc_UnterminatedSet + 1, 3, 1) == 2);
	static_assert(fg_StrFindCharsReverse(gc_Unterminated, gc_UnterminatedSet, 3, 2) == -1);
	static_assert(fg_StrFindCharsReverseNoCase(gc_Unterminated, gc_UnterminatedSet, 3, 2) == 2);
	static_assert(fg_StrFindChars(gc_Unterminated, 3, gc_UnterminatedSet, 2) == -1);
	static_assert(fg_StrFindCharsReverseNoCase(gc_Unterminated, 3, gc_UnterminatedSet, 2) == 2);
	static_assert(fg_StrFindReverse(gc_Unterminated, u"bC", 3) == 1);
	static_assert(fg_StrFindReverse(gc_Unterminated, gc_UnterminatedSet, 3, 2) == -1);
	static_assert(fg_StrEndsWith(gc_Unterminated, u"bC", 3));
	static_assert(fg_StrEndsWithNoCase(gc_Unterminated, gc_UnterminatedSet + 1, 3, 1));

	// Not readable in a constant expression, so these pass only when the finds don't read the set with nothing to search
	constinit ch8 g_SetUnreadWithNothingToSearch[] = "x";
	static_assert(fg_StrFindChars("abc", g_SetUnreadWithNothingToSearch, 0, 1) == -1);
	static_assert(fg_StrFindChars("", g_SetUnreadWithNothingToSearch, 3, 1) == -1);
	static_assert(fg_StrFindCharsNoCase(u"abc", g_SetUnreadWithNothingToSearch, 0, 1) == -1);
	static_assert(fg_StrFindCharsNoCase(u"", g_SetUnreadWithNothingToSearch, 3, 1) == -1);

	static_assert(fg_StrFindCharsReverse(u"abca", u"xa") == 3);
	static_assert(fg_StrFindCharsReverse(u"abc", u"xa") == 0);
	static_assert(fg_StrFindCharsReverse(u"abc", u"x") == -1);
	static_assert(fg_StrFindCharsReverse(u"", u"a") == -1);
	static_assert(fg_StrFindCharsReverse(u"abc", u"x", 3) == -1);
	static_assert(fg_StrFindCharsReverseNoCase(u"abc", u"XA") == 0);
	static_assert(fg_StrFindCharsReverseNoCase(u"abc", u"x") == -1);
	static_assert(fg_StrFindCharsReverseNoCase(u"", u"a") == -1);
	static_assert(fg_StrFindCharsReverseNoCase(u"abc", u"x", 3) == -1);

	// A limit beyond the string, as callers pass the largest umint for none, bounds a count but forms no pointer.
	static_assert(fg_StrLen(u"abc", 100) == 3);
	static_assert(fg_StrLen(u"abc", 2) == 2);
	static_assert(fg_StrFindCharsReverse(u"abca", u"a", 100) == 3);
	static_assert(fg_StrFindCharsReverseNoCase(u"abc", u"A", 100) == 0);
	static_assert(fg_StrEndsWith(u"abc", u"bc", 100));
	static_assert(fg_StrEndsWith(u"abc", u"bc", 100, 100));

	static_assert(fg_StrFindChar(u"abc", u'c', 100) == 2);
	static_assert(fg_StrFindChar(u"abc", u'x', 100) == -1);
	static_assert(fg_StrFindChar(u"abc", u'c', 2) == -1);
	static_assert(fg_StrFindCharNoCase(u"abC", u'c', 100) == 2);
	static_assert(fg_StrFindCharNoCase(u"abc", u'x', 100) == -1);
	static_assert(fg_StrFindChar("abc", 'c', 100) == 2);
	static_assert(fg_StrFindChar("abc", 'x', 100) == -1);
	static_assert(fg_StrFindChar("abc", 'c', 2) == -1);
	static_assert(fg_StrFindChar("abc", 'a', 0) == -1);
	static_assert(fg_StrFindCharNoCase("abC", 'c', 100) == 2);
	static_assert(fg_StrFindChar(u"\u00e9", '\xe9', 100) == 0);
	static_assert(fg_StrFindChars(u"abc", u"xc", 100) == 2);
	static_assert(fg_StrFindChars(u"abc", u"x", 100) == -1);
	static_assert(fg_StrFindChars(u"abc", u"c", 2) == -1);
	static_assert(fg_StrFindCharsNoCase(u"abC", u"xc", 100) == 2);
	static_assert(fg_StrFindCharsNoCase(u"abc", u"x", 100) == -1);

	// Compared by value, so narrow strings evaluate as well.
	static_assert(fg_StrEndsWith("abc", "bc"));
	static_assert(fg_StrEndsWith("abc", ""));
	static_assert(fg_StrEndsWith("", ""));
	static_assert(!fg_StrEndsWith("", "a"));
	static_assert(!fg_StrEndsWith("abc", "xabc"));
	static_assert(fg_StrEndsWithNoCase("aBC", "Abc"));
	static_assert(fg_StrFindReverse("abcabc", "bc") == 4);
	static_assert(fg_StrFindReverse("abc", "abc") == 0);
	static_assert(fg_StrFindReverse("abc", "xabc") == -1);
	static_assert(fg_StrFindReverseNoCase("aBcAbC", "BC") == 4);
	static_assert(fg_StrFindCharsReverse("abca", "xa") == 3);
	static_assert(fg_StrFindCharsReverse("", "a") == -1);
	static_assert(fg_StrFindCharsReverseNoCase("abc", "XA") == 0);

	// A character of a set compares as unsigned, so a narrow 0xE9, which is negative, is U+00E9.
	static_assert(fg_StrFindCharsReverse(u"\u00e9x", "\xe9") == 0);
	static_assert(fg_StrFindCharsReverse(u"\u00e9x", "\xe9", 10) == 0);
	static_assert(fg_StrFindChars(u"x\u00e9", "\xe9", 10, 1) == 1);

	// A run of characters, its last one given, which the searches below take as a string.
	template <umint t_nChars>
	struct TCRun
	{
		constexpr TCRun(char16_t _Char, char16_t _Last);

		char16_t m_Data[t_nChars + 1] = {};
	};

	template <umint t_nChars>
	constexpr TCRun<t_nChars>::TCRun(char16_t _Char, char16_t _Last)
	{
		for (umint iChar = 0; iChar < t_nChars; ++iChar)
			m_Data[iChar] = _Char;

		m_Data[t_nChars - 1] = _Last;
	}

	// The reverse search rejects each end at the pattern's last character. Comparing every end from the front would reread the shared
	// run of the pattern at each end, which exceeds the steps a constant expression is allowed.
	constexpr TCRun<16384> gc_LongRun(u'a', u'a');
	constexpr TCRun<64> gc_RunEndingInB(u'a', u'b');
	static_assert(fg_StrFindReverse(gc_LongRun.m_Data, gc_RunEndingInB.m_Data) == -1);

	// Lengths are authoritative: an embedded NUL is a character.
	static_assert(fg_StrFindReverse(u"ab\0bc", u"b", 5, 1) == 3);
	static_assert(fg_StrFindReverse(u"ab\0bc", u"\0b", 5, 2) == 2);
	static_assert(fg_StrEndsWith<false, true, true, true, true>(u"a\0b", u"\0b", 3, 2));
	static_assert(!fg_StrEndsWith<false, true, true, true, true>(u"a\0b", u"x\0b", 3, 3));
	static_assert(!fg_StrEndsWith<false, true, true, true, true>(u"ab\0", u"\0b", 3, 2));

	// An explicitly const character type: the searches convert each character into a local of their own.
	static_assert(fg_StrFindCharLengthAware<true, char16_t const>(u"abC", u'c', 3) == 2);
	static_assert(fg_StrFindCharReverseLengthAware<true, char16_t const>(u"Cab", u'c', 3) == 0);
	static_assert(fg_StrIsCharInSet<true, char16_t const>(u"xC", 2, u'c'));
}
