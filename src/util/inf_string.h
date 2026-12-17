/******************************************************************************
 * This file is part of the cvc5 project.
 *
 * Copyright (c) 2009-2026 by the authors listed in the file AUTHORS
 * in the top-level source directory and their institutional affiliations.
 * All rights reserved.  See the file COPYING in the top-level source
 * directory for licensing information.
 * ****************************************************************************
 *
 * The infinite string data type.
 */

#include "cvc5_public.h"

#ifndef CVC5__UTIL__INFINITE_STRING_H
#define CVC5__UTIL__INFINITE_STRING_H

#include <iosfwd>
#include <string>
#include <vector>
#include <assert.h>

#include "util/rational.h"
#include "util/string.h"
#include "base/check.h"

namespace cvc5::internal {

namespace infinite_strings {

class InfiniteStringStream {
  public:
  // InfiniteStringStream() = default;
  explicit InfiniteStringStream(const String& prefix, const String& suffix)
      : d_string(String()), d_prefix(prefix), d_suffix(suffix)
  {
    Assert(!suffix.empty());
  }

  
  /** Return the first n characters of the infinite string stream */
  const String getNChars(std::size_t n) {
    expand(n);
    return d_string.substr(0, n);
  }


 private:
  /** If n > d_string.size(), expand the infinite string stream to include at least 2 ^ log(n) characters
   * (square of the next power of 2 greater than n).
   * Otherwise, do nothing. 
   * Returns the number of characters in the stream after expansion.
   */
  size_t expand(std::size_t n) {
    if (d_string.size() >= n) {
      return d_string.size();
    }
    size_t new_size = 1;
    while (new_size < n) {
      new_size *= 2;
    }
    String new_string = String();
    if (new_size <= d_prefix.size()) {
      new_string = d_prefix.substr(0, new_size);
    } else {
      new_string = d_prefix;
      size_t suffix_needed = new_size - d_prefix.size();
      size_t suffix_repeats = (suffix_needed + d_suffix.size() - 1) / d_suffix.size();
      for (size_t i = 0; i < suffix_repeats; ++i) {
        new_string = new_string.concat(d_suffix);
      }
      new_string = new_string.substr(0, new_size);
    }
    d_string = new_string;
    return d_string.size();
  }

  String d_string;
  String d_prefix;
  String d_suffix;
};
} // namespace infinite_strings





/** The cvc5 infinite string class
 *
 * This data structure is the domain of values for the infinite string type.
 */
class InfiniteString
{

 public:
  /**
   * This is the cardinality of the alphabet that is representable by this
   * class. Notice that this must be greater than or equal to the cardinality
   * of the alphabet that the infinite string theory reasons about.
   * This value is the same as String::num_codes().
   */
  static inline unsigned num_codes() { return String::num_codes(); }
  /** constructors for InfiniteString
   *
   * Internally, a cvc5::internal::InfiniteString is represented by a pair of 2 strings - 
   * the prefix and the suffix.
   * The prefix is a finite string, while the suffix is a non-empty finite string that is repeated infinitely.
   */
  // InfiniteString() = default;
  explicit InfiniteString(const String& prefix,const String& suffix)
      : d_prefix(prefix), d_suffix(suffix)
  {
    Assert(!suffix.empty());
    buildSuffixSuffixesVec(suffix);
    rewriteIntString();
    buildFullSuffixesVec(d_prefix, d_suffix);
  }
  
  /** lambda constructor */
  explicit InfiniteString(const String& suffix)
			: d_prefix(String()), d_suffix(suffix)
	{
    Assert(!suffix.empty());
    buildSuffixSuffixesVec(suffix);
    rewriteIntString();
    buildFullSuffixesVec(d_prefix, d_suffix);
  }
  
  /** Return the prefix of this infinite string */
  const String& getPrefix() const { return d_prefix; }
  /** Return the suffix of this infinite string */
  const String& getSuffix() const { return d_suffix; }
  /** Return the concat of new_prefix with this infinite string (new_prefix + this) */
  InfiniteString concat(const String& new_prefix) const;

  /**
   * Equality is structural: the representation is canonical (see
   * rewriteIntString), so two infinite strings are equal iff their prefixes
   * and suffixes are identical.
   */
  bool operator==(const InfiniteString& y) const
  {
    return d_prefix == y.d_prefix && d_suffix == y.d_suffix;
  }
  bool operator!=(const InfiniteString& y) const { return !(*this == y); }
  bool operator<(const InfiniteString& y) const { return cmp(y).first < 0; }
  bool operator>(const InfiniteString& y) const { return cmp(y).first > 0; }
  bool operator<=(const InfiniteString& y) const { return cmp(y).first <= 0; }
  bool operator>=(const InfiniteString& y) const { return cmp(y).first >= 0; }

  /**
   * Returns true if this infinite string is equal to y for their first n characters.
   * If n is larger than the length of y (under the string case), this method returns
   * false.
   */
  bool strncmp(const String& y, std::size_t n) const;
  bool strncmp(const InfiniteString& y, std::size_t n) const;

  /**
   * Returns true if all characters of this infinite string are equal
   * (e.g. "aaa..." or prefix "aa" with suffix "a"), false otherwise.
   */
  bool isRepeated() const;


  /**
   * Return the first position y occurs in this infinite string
   * (or equal to it starting from this position, in the infinite case), 
   * or std::string::npos otherwise.
   */
  std::size_t find(const String& y, const std::size_t start = 0) const;
  std::size_t find(const InfiniteString& y, const std::size_t start = 0) const;

  /**
   * Return all position y occurs in this infinite string
   * (or equal to it starting from this position, in the infinite case), 
   * or empty vector otherwise.
   */
  std::vector<std::size_t> findAll(const String& y, const std::size_t start = 0) const;
  std::vector<std::size_t> findAll(const InfiniteString& y, const std::size_t start = 0) const;

  /** Returns true if y is a prefix of this */
  bool hasPrefix(const String& y) const;
  /** Replace the character at index i in this infinite string with t */
  InfiniteString update(std::size_t i, const String& t) const;
  /** Replace the first occurrence of s in this infinite string with t */
  InfiniteString replace(const String& s, const String& t) const;
  /** Replace all occurrences of s in this infinite string with t */
  InfiniteString replaceAll(const String& s, const String& t) const;
  /** Return the infinite substring of this infinite string starting at index i */
  InfiniteString substr(std::size_t i) const;
  /** Return the substring of this infinite string starting at index i with size at most j */
  String substr(std::size_t i, std::size_t j) const;
  /** Return the prefix of this infinite string of size i */
  String prefix(std::size_t i) const { return substr(0, i); }


  /** infinite string reverse overlap
   *
   * if roverlap returns m>0,
   * then the maximal prefix of this infinite string that is a suffix of y is of length
   * m.
   *
   * For example, if x is "abcdef...", then:
   * x.roverlap("aaabc") = 3
   * x.roverlap("def") = 0
   * x.roverlap("d") = 0
   * x.roverlap("defabcde") = 5
   *
   */
  std::size_t roverlap(const String& y) const;
	

  /**
   * Returns true if this infinite string corresponds in text to a rational number, for example
   * this returns true for strings "7.55555...", "12.66000...", "004.7878...", "4343.4343..." and false for strings
   * "abc...", "4a...", "-4...", "444...", "".
   */
  bool isRatNumber() const;
  /** Returns the corresponding rational for the text of this infinite string.
   *  The n parameter is the number of digits to consider in the conversion. For example, if this infinite string is "7.55555...",
   *  then toRatNumber(3) returns 7.555, and toRatNumber(5) returns 7.55555.
   */
  Rational toRatNumber(size_t n) const;
  /** Get the pair of unsigned representation (code points) of this infinite string */
  const std::pair<const std::vector<unsigned>, const std::vector<unsigned>> getVecPair() const { return std::make_pair(d_prefix.getVec(), d_suffix.getVec()); }
  /**
   * Get the unsigned (code point) value of the first character in this infinite string
   * (This is the first character of the prefix if the prefix is non-empty, and the first character of the suffix otherwise.)
   */
  unsigned front() const;
  /**
   * Get the unsigned (code point) value of the last character in this infinite string
   * (This is the last character of the suffix string.)
   */
  unsigned back() const;

  /** Return the unsigned (code point) value at index i */
  unsigned charAt(size_t i) const;
  /** First n characters, built in a single O(n) pass. */
  String getNChars(size_t n) const;

  /**
   * Returns the maximum length of infinite string representable by this class.
   * Corresponds to the maximum size of d_prefix and d_suffix (which are of equal size and equal to String::maxSize()).
   */
  static size_t maxSize() { return 2 * String::maxSize(); }

 private:
  /**
   * compare between this infinite string beginning from index i and y beginning from index j
   * (assuming they are equal at the first j-1 y's positions).
   * Returns a negative number if *this < y, 0 if *this and y are equal and a
   * positive number if *this > y. The second component is the first unmatching y's index
   * or std::string::npos if they are equal
   */
  std::pair<short, size_t> cmp(const InfiniteString& y, size_t i = 0, size_t j = 0) const;
  std::pair<short, size_t> naiveCmp(const InfiniteString& y, size_t i = 0, size_t j = 0) const;

  /** build d_fullSuffixesVec given prefix p and suffix s. the suffixes vector will be for 
   * the first |p|+|s|+|p|-1 + (the rest of s) chars of the infinite string.
   * it assign only the first |d_prefix| + |d_suffix| exists of this vector into d_fullSuffixesVec
   */
  void buildFullSuffixesVec(const String& p, const String& s);

  /** build d_suffixSuffixesVec assuming s is the suffix */
  void buildSuffixSuffixesVec(const String& s);

  /** 
   * find the first or all occurrences of y in this infinite string starting from start.
   * If findAll is true, return all occurrences, otherwise return the first occurrence.
   * If y is not found, return an empty vector.
   * Note that if there's an occurence in the suffix it returns only the only one 
   * for the according position because a suffix match represents infinite matches
  */
  std::vector<std::size_t> findAux(const String& y, bool findAll, const std::size_t start = 0) const;
  std::vector<std::size_t> findAux(const InfiniteString& y, bool findAll, const std::size_t start = 0) const;

  /**
   * Rewrite this infinite string to its canonical form: the suffix is the
   * shortest repeating unit and the prefix is the shortest possible. Two
   * infinite strings are equal iff their canonical forms are identical.
   * Assumes d_suffixSuffixesVec is built for d_suffix, and keeps it updated.
   */
  void rewriteIntString();

  /** build the vector of suffixes of s*/
  static std::vector<std::pair<size_t, short>> buildSuffixesVec(const String& s);

  /** compare 2 strings and return the first unmatching index 
   * or the last index in case they are equal
   */
  static std::pair<short, size_t> cmpStr(const String& x, const String& y);

  /** 
   * compare between the first len characters of x and y, starting from start_x and start_y respectively.
   * Assuming the first skip characters of x and y are equal. 
   * Returns a negative number if x < y, 0 if x and y are equal and a positive number if x > y. The second component is the first unmatching index
   * or std::string::npos if they are equal.
   */
  static std::pair<short, size_t> cmpPartInfStr(
      const InfiniteString& x,
      const InfiniteString& y,
      size_t len,
      size_t start_x = 0,
      size_t start_y = 0,
      size_t skip = 0);

  /** Rotate a string by a given index (the rotate_inx becomes the new beginning) */
  static String rotate(const String& s, size_t rotate_inx) {
    return s.suffix(s.size() - rotate_inx)
                   .concat(s.prefix(rotate_inx));

  }

  static String expandSuffix(const String& s, size_t newSize);

  String d_prefix;
  String d_suffix;
  std::vector<std::pair<size_t, short>> d_fullSuffixesVec;
  std::vector<std::pair<size_t, short>> d_suffixSuffixesVec;
}; /* class InfiniteString */

namespace infinite_strings {

/**
 * Hash function for InfiniteString (the hasher of the CONST_INF_STRING kind).
 * Since the representation is canonical, equal infinite strings have equal
 * prefixes and suffixes, and therefore equal hashes.
 */
struct InfiniteStringHashFunction
{
  size_t operator()(const InfiniteString& s) const;
}; /* struct InfiniteStringHashFunction */

}  // namespace infinite_strings

/** Print an infinite string as: "prefix" ++ ("suffix")^w */
std::ostream& operator<<(std::ostream& os, const InfiniteString& s);

} // namespace cvc5::internal

#endif /* CVC5__UTIL__INFINITE_STRING_H */
