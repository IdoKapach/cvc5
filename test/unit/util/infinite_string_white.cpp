/******************************************************************************
 * This file is part of the cvc5 project.
 *
 * Copyright (c) 2009-2026 by the authors listed in the file AUTHORS
 * in the top-level source directory and their institutional affiliations.
 * All rights reserved.  See the file COPYING in the top-level source
 * directory for licensing information.
 * ****************************************************************************
 *
 * White box testing of cvc5::InfiniteString (its private methods).
 *
 * White box unit tests are compiled with -fno-access-control, so the private
 * members of InfiniteString are accessible here.
 */

#include "test.h"
#include "util/inf_string.h"

namespace cvc5::internal {
namespace test {

using CmpRes = std::pair<short, size_t>;
using SuffixesVec = std::vector<std::pair<size_t, short>>;

class TestUtilWhiteInfiniteString : public TestInternal
{
 protected:
  // a^w
  InfiniteString d_a{String("a")};
  // b^w
  InfiniteString d_b{String("b")};
  // a + b^w
  InfiniteString d_ab{String("a"), String("b")};
  static constexpr size_t npos = std::string::npos;
};

TEST_F(TestUtilWhiteInfiniteString, canonicalForm)
{
  // "b" + "ab"^w = "babab..." = "ba"^w
  InfiniteString x(String("b"), String("ab"));
  ASSERT_EQ(x.d_prefix, String(""));
  ASSERT_EQ(x.d_suffix, String("ba"));

  // the suffix is shortened to its shortest repeating unit
  InfiniteString y(String("x"), String("abab"));
  ASSERT_EQ(y.d_prefix, String("x"));
  ASSERT_EQ(y.d_suffix, String("ab"));

  // the end of the prefix that is part of the repetition is removed
  InfiniteString z(String("ba"), String("a"));
  ASSERT_EQ(z.d_prefix, String("b"));
  ASSERT_EQ(z.d_suffix, String("a"));

  InfiniteString w(String("abab"), String("ab"));
  ASSERT_EQ(w.d_prefix, String(""));
  ASSERT_EQ(w.d_suffix, String("ab"));

  // already canonical
  InfiniteString v(String("aab"), String("a"));
  ASSERT_EQ(v.d_prefix, String("aab"));
  ASSERT_EQ(v.d_suffix, String("a"));
}

TEST_F(TestUtilWhiteInfiniteString, cmp)
{
  // "abbb..." vs "aaaa...": first mismatch at index 1
  ASSERT_EQ(d_ab.cmp(d_a), CmpRes(1, 1));
  ASSERT_EQ(d_a.cmp(d_ab), CmpRes(-1, 1));
  ASSERT_EQ(d_ab.cmp(InfiniteString(String("a"), String("bb"))),
            CmpRes(0, npos));

  // compare from index i of this: "abbb...".substr(1) = "bbb..."
  ASSERT_EQ(d_ab.cmp(d_b, 1), CmpRes(0, npos));

  // "xabcabc...".substr(1) = "abcabc..." vs "abdabd...": mismatch at index 2
  InfiniteString s(String("x"), String("abc"));
  InfiniteString abd(String("abd"));
  ASSERT_EQ(s.cmp(abd, 1), CmpRes(-1, 2));
  // j = 2: the first 2 characters are known to be equal
  ASSERT_EQ(s.cmp(abd, 1, 2), CmpRes(-1, 2));

  // "abababab..." vs "abaabaab...": mismatch after the first suffix block
  InfiniteString abw(String("ab"));
  InfiniteString t(String("ab"), String("aab"));
  ASSERT_EQ(abw.cmp(t), CmpRes(1, 3));
  ASSERT_EQ(t.cmp(abw), CmpRes(-1, 3));
}

TEST_F(TestUtilWhiteInfiniteString, naiveCmp)
{
  // naiveCmp returns the same results as cmp
  InfiniteString s(String("x"), String("abc"));
  InfiniteString abd(String("abd"));
  InfiniteString abw(String("ab"));
  InfiniteString t(String("ab"), String("aab"));

  ASSERT_EQ(d_ab.naiveCmp(d_a), d_ab.cmp(d_a));
  ASSERT_EQ(d_a.naiveCmp(d_ab), d_a.cmp(d_ab));
  ASSERT_EQ(d_ab.naiveCmp(d_b, 1), CmpRes(0, npos));
  ASSERT_EQ(s.naiveCmp(abd, 1), CmpRes(-1, 2));
  ASSERT_EQ(s.naiveCmp(abd, 1, 2), CmpRes(-1, 2));
  ASSERT_EQ(abw.naiveCmp(t), CmpRes(1, 3));
}

TEST_F(TestUtilWhiteInfiniteString, cmpStr)
{
  ASSERT_EQ(InfiniteString::cmpStr(String("abc"), String("abd")),
            CmpRes(-1, 2));
  ASSERT_EQ(InfiniteString::cmpStr(String("abd"), String("abc")),
            CmpRes(1, 2));
  // equal strings: the last index is returned
  ASSERT_EQ(InfiniteString::cmpStr(String("abc"), String("abc")),
            CmpRes(0, 2));
  ASSERT_EQ(InfiniteString::cmpStr(String(""), String("")), CmpRes(0, npos));
}

TEST_F(TestUtilWhiteInfiniteString, cmpPartInfStr)
{
  // "abb" vs "aaa"
  ASSERT_EQ(InfiniteString::cmpPartInfStr(d_ab, d_a, 3), CmpRes(1, 1));
  // "abbb...".substr(1) vs "bbb...": equal for 3 characters
  ASSERT_EQ(InfiniteString::cmpPartInfStr(d_ab, d_b, 3, 1, 0), CmpRes(0, 2));
  // skip the first (equal) character
  ASSERT_EQ(InfiniteString::cmpPartInfStr(d_ab, d_a, 3, 0, 0, 1),
            CmpRes(1, 1));
  ASSERT_EQ(InfiniteString::cmpPartInfStr(d_ab, d_a, 0), CmpRes(0, npos));
}

TEST_F(TestUtilWhiteInfiniteString, buildSuffixesVec)
{
  // entry i: (index of the last checked character, sign of s[i..] vs s)
  ASSERT_EQ(InfiniteString::buildSuffixesVec(String("aab")),
            (SuffixesVec{{0, 0}, {1, 1}, {0, 1}}));
  // "ab" (from index 2) matches the start of "abab" until the end
  ASSERT_EQ(InfiniteString::buildSuffixesVec(String("abab")),
            (SuffixesVec{{0, 0}, {0, 1}, {1, 0}, {0, 1}}));
  ASSERT_TRUE(InfiniteString::buildSuffixesVec(String("")).empty());
}

TEST_F(TestUtilWhiteInfiniteString, suffixSuffixesVec)
{
  // entry i: (first mismatch index, sign of the suffix rotated by i vs the
  // suffix)
  // "ba" vs "ab"
  InfiniteString abw(String("ab"));
  ASSERT_EQ(abw.d_suffixSuffixesVec, (SuffixesVec{{0, 0}, {0, 1}}));
  // "baa" vs "aba" and "aab" vs "aba"
  InfiniteString aba(String("aba"));
  ASSERT_EQ(aba.d_suffixSuffixesVec, (SuffixesVec{{0, 0}, {0, 1}, {1, -1}}));
}

TEST_F(TestUtilWhiteInfiniteString, fullSuffixesVec)
{
  // one entry for each character of the prefix and of the suffix
  InfiniteString s(String("x"), String("abc"));
  ASSERT_EQ(s.d_fullSuffixesVec.size(), 4u);
  ASSERT_EQ(d_ab.d_fullSuffixesVec.size(), 2u);
}

TEST_F(TestUtilWhiteInfiniteString, findAux)
{
  InfiniteString t(String("aba"), String("c"));

  ASSERT_EQ(d_ab.findAux(String("b"), true), (std::vector<size_t>{1}));
  ASSERT_EQ(t.findAux(String("a"), true), (std::vector<size_t>{0, 2}));
  ASSERT_EQ(t.findAux(String("a"), false), (std::vector<size_t>{0}));
  ASSERT_EQ(d_ab.findAux(d_b, true), (std::vector<size_t>{1}));
  ASSERT_TRUE(d_a.findAux(d_b, true).empty());
}

TEST_F(TestUtilWhiteInfiniteString, rotate)
{
  ASSERT_EQ(InfiniteString::rotate(String("abc"), 0), String("abc"));
  ASSERT_EQ(InfiniteString::rotate(String("abc"), 1), String("bca"));
  ASSERT_EQ(InfiniteString::rotate(String("abc"), 2), String("cab"));
}

TEST_F(TestUtilWhiteInfiniteString, expandSuffix)
{
  // repeat s until there are at least newSize characters (at least once)
  ASSERT_EQ(InfiniteString::expandSuffix(String("ab"), 3), String("abab"));
  ASSERT_EQ(InfiniteString::expandSuffix(String("ab"), 4), String("abab"));
  ASSERT_EQ(InfiniteString::expandSuffix(String("ab"), 0), String("ab"));
}

}  // namespace test
}  // namespace cvc5::internal
