#include <functional>
#include <numeric>
#include <map>

#include "util/inf_string.h"

#include "util/hash.h"

using namespace std;

namespace cvc5::internal {

InfiniteString InfiniteString::concat(const String& new_prefix) const
{
  String new_prefix_concat = new_prefix.concat(d_prefix);
  if (new_prefix_concat == d_suffix)
  {
    new_prefix_concat = String();
  }
  return InfiniteString(new_prefix_concat, d_suffix);
}

bool InfiniteString::strncmp(const String& y, std::size_t n) const {
  const String& n_str = prefix(n);
  return n_str.strncmp(y, n);
}

bool InfiniteString::strncmp(const InfiniteString& y, std::size_t n) const {
  const String& n_str = prefix(n);
  const String& n_y = y.prefix(n);
  return n_str.strncmp(n_y, n);
}


bool InfiniteString::isRepeated() const {
  return ((d_prefix.size() + d_suffix.size()) == 1) || d_fullSuffixesVec[1].second == 0;
}

std::size_t InfiniteString::find(const String& y, const std::size_t start) const {
  std::vector<size_t> foundInx = findAux(y, false, start);
  return foundInx.empty() ? std::string::npos : foundInx[0];
}

std::size_t InfiniteString::find(const InfiniteString& y, const std::size_t start) const {
  std::vector<size_t> foundInx = findAux(y, false, start);
  return foundInx.empty() ? std::string::npos : foundInx[0];
}

std::vector<std::size_t> InfiniteString::findAll(const String& y, const std::size_t start) const {
  return findAux(y, true, start);
}

std::vector<std::size_t> InfiniteString::findAll(const InfiniteString& y, const std::size_t start) const {
  return findAux(y, true, start);
}

bool InfiniteString::hasPrefix(const String& y) const{
  const String& n_pre = prefix(y.size());
  return n_pre == y;
}

InfiniteString InfiniteString::update(std::size_t i, const String& t) const {
  String p = prefix(i);
  p = p.concat(t);
  if (i + t.size() <= d_prefix.size()) {
    p = p.concat(d_prefix.substr(i + t.size()));
    return InfiniteString(p, d_suffix);
  }
  size_t rotate_inx = (i + t.size() - d_prefix.size()) % d_suffix.size();
  String new_suffix = rotate(d_suffix, rotate_inx);
  return InfiniteString(p, new_suffix);  
}

InfiniteString InfiniteString::replace(const String& s, const String& t) const {
  size_t occ_i = find(s);
  if (occ_i == std::string::npos) {
    return *this;
  }
  if (occ_i + s.size() <= d_prefix.size()) {
    String new_prefix = d_prefix.substr(0, occ_i).concat(t).concat(d_prefix.substr(occ_i + s.size()));
    return InfiniteString(new_prefix, d_suffix);
  }
  String new_prefix = prefix(occ_i).concat(t);
  size_t rotate_inx = (occ_i + s.size() - d_prefix.size()) % d_suffix.size();
  String new_suffix = rotate(d_suffix, rotate_inx);
  return InfiniteString(new_prefix, new_suffix);
}

InfiniteString InfiniteString::replaceAll(const String& s, const String& t) const {
  if (s.empty()) {
    return *this;
  }
  std::vector<size_t> occ_is = findAll(s);
  if (occ_is.empty()) {
    return *this;
  }
  const std::vector<unsigned int>& replacement = t.getVec();

  std::vector<unsigned int> prefixVec = d_prefix.getVec();
  std::vector<unsigned int> newPrefixVec;
  size_t prev_rep = 0;
  size_t i = 0;
  while (i < occ_is.size() && occ_is[i] < d_prefix.size()) {
    if (prev_rep > occ_is[i]) {
      i++;
      continue;
    }
    newPrefixVec.insert(
        newPrefixVec.end(),
        prefixVec.begin() + prev_rep,
        prefixVec.begin() + occ_is[i]
    );
    newPrefixVec.insert(
        newPrefixVec.end(),
        replacement.begin(),
        replacement.end()
    );
    prev_rep = occ_is[i] + s.size();
    i++;
  }
  if (prev_rep < d_prefix.size()) {
      newPrefixVec.insert(
          newPrefixVec.end(),
          prefixVec.begin() + prev_rep,
          prefixVec.end()
      );
  }

  std::vector<unsigned int> suffixVec = d_suffix.getVec();
  std::vector<unsigned int> newSuffixVec;
  prev_rep = prev_rep < d_prefix.size() ? 0 : (prev_rep - d_prefix.size()) % d_suffix.size();
  if (i >= occ_is.size()) {
    return InfiniteString(String(newPrefixVec), rotate(d_suffix, prev_rep));
  }

  occ_is.erase(occ_is.begin(), occ_is.begin() + i);

  std::vector<size_t> adjacentInxMatch(d_suffix.size(), std::string::npos);
  size_t j = 0;
  std::map<size_t, size_t> visitGraph;
  for (size_t idx = 0; idx < occ_is.size(); ++idx) {
    occ_is[idx] -= d_prefix.size();
    visitGraph[occ_is[idx]] = std::string::npos;
    while (j <= occ_is[idx])
    {
      adjacentInxMatch[j] = idx;
      j++;
    }
  }
  while (j < d_suffix.size()) {
    adjacentInxMatch[j] = 0;
    j++;
  }
  
  std::vector<unsigned int> afterPrefixVec;
  size_t currentOccInx = adjacentInxMatch[prev_rep];
  
  
  while (visitGraph[occ_is[currentOccInx]] == std::string::npos)
  {
    if (prev_rep > occ_is[occ_is.size() - 1]) {
      afterPrefixVec.insert(
          afterPrefixVec.end(),
          suffixVec.begin() + prev_rep,
          suffixVec.end()
      );
      prev_rep = 0;
    }
    afterPrefixVec.insert(
      afterPrefixVec.end(),
      suffixVec.begin() + prev_rep,
      suffixVec.begin() + occ_is[currentOccInx]
    );
    visitGraph[occ_is[currentOccInx]] = afterPrefixVec.size();
    afterPrefixVec.insert(
        afterPrefixVec.end(),
        replacement.begin(),
        replacement.end()
    );
    prev_rep = (occ_is[currentOccInx] + s.size()) % d_suffix.size();
    currentOccInx = adjacentInxMatch[prev_rep];
  }
  if (prev_rep > occ_is[occ_is.size() - 1]) {
    afterPrefixVec.insert(
        afterPrefixVec.end(),
        suffixVec.begin() + prev_rep,
        suffixVec.end()
    );
    prev_rep = 0;
  }
  afterPrefixVec.insert(
      afterPrefixVec.end(),
      suffixVec.begin() + prev_rep,
      suffixVec.begin() + occ_is[currentOccInx]
    );

  newPrefixVec.insert(
      newPrefixVec.end(),
      afterPrefixVec.begin(),
      afterPrefixVec.begin() + visitGraph[occ_is[currentOccInx]]);
  newSuffixVec.insert(
    newSuffixVec.end(),
    afterPrefixVec.begin() + visitGraph[occ_is[currentOccInx]],
    afterPrefixVec.end());

  // The repeating part becomes empty only if t is empty and every character
  // of the repeating part is removed, i.e. the result is a finite string.
  AlwaysAssert(!newSuffixVec.empty())
      << "replaceAll(" << s << ", " << t << ") on " << d_prefix
      << " + (" << d_suffix << ")^w results in a finite string";

  return InfiniteString(String(newPrefixVec), String(newSuffixVec));
}

InfiniteString InfiniteString::substr(std::size_t i) const {
  if (i < d_prefix.size()) {
    String new_prefix = d_prefix.substr(i);
    return InfiniteString(new_prefix, d_suffix);
  }
  size_t rotate_inx = (i - d_prefix.size()) % d_suffix.size();
  String new_suffix = rotate(d_suffix, rotate_inx);
  return InfiniteString(new_suffix);
}

String InfiniteString::substr(std::size_t i, std::size_t j) const {
  String sub_str;
  size_t rem_j = j;
  if (i < d_prefix.size())
  {
    if (i + j <= d_prefix.size()) {
      return d_prefix.substr(i, j);
    }
    sub_str = d_prefix.substr(i);
    rem_j = j - (d_prefix.size() - i);
  }
  else {
    size_t rotate_inx = (i - d_prefix.size()) % d_suffix.size();
    if (rotate_inx + j <= d_suffix.size()) {
      return d_suffix.substr(rotate_inx, j);
    }
    sub_str = d_suffix.substr(rotate_inx);
    rem_j = j - (d_suffix.size() - rotate_inx);
  }
  while (rem_j > d_suffix.size()) {
      sub_str = sub_str.concat(d_suffix);
      rem_j -= d_suffix.size();
  }
  sub_str = sub_str.concat(d_suffix.substr(0, rem_j));
  return sub_str;
}

std::size_t InfiniteString::roverlap(const String& y) const {
  String finX = prefix(y.size());
  return finX.roverlap(y);
}

bool InfiniteString::isRatNumber() const {
  size_t prefixHasDot = d_prefix.find(String("."));
  if (prefixHasDot == std::string::npos || prefixHasDot == 0 || !d_suffix.isNumber()) {
    return false;
  }
  String prefixBeforeDot = d_prefix.substr(0, prefixHasDot);
  String prefixAfterDot = d_prefix.substr(prefixHasDot + 1);
  if (!prefixBeforeDot.isNumber() || (!prefixAfterDot.empty() && !prefixAfterDot.isNumber())) {
    return false;
  }
  return true;
}

Rational InfiniteString::toRatNumber(size_t n) const {
  Assert(isRatNumber());
  size_t dotInx = d_prefix.find(String("."));
  String srtNum = n != 0 ? prefix(dotInx + 1 + n) : prefix(dotInx);
  return Rational::fromDecimal(srtNum.toString());
}

unsigned InfiniteString::front() const {
  if (!d_prefix.empty()) {
    return d_prefix.front();
  }
  return d_suffix.front();
}

unsigned InfiniteString::back() const {
  return d_suffix.back();
}







unsigned InfiniteString::charAt(size_t i) const
{
  const std::vector<unsigned>& p = d_prefix.getVec();
  const std::vector<unsigned>& s = d_suffix.getVec();
  return i < p.size() ? p[i] : s[(i - p.size()) % s.size()];
}

String InfiniteString::getNChars(size_t n) const
{
  std::vector<unsigned> v;
  v.reserve(n);
  for (size_t i = 0; i < n; ++i) v.push_back(charAt(i));
  return String(v);
}

std::pair<short, size_t> InfiniteString::cmp(const InfiniteString& y, size_t i, size_t j) const {
  std::vector<std::reference_wrapper<const InfiniteString>> infStrs = {*this, y};
  std::vector<size_t> startInx = {i, 0};
  size_t p0 = infStrs[0].get().d_prefix.size() > startInx[0]
                  ? infStrs[0].get().d_prefix.size() - startInx[0]
                  : 0;
  size_t longInx =
      p0 > infStrs[1].get().d_prefix.size() ? 0 : 1;
  const size_t prefixLen = longInx == 0 ? p0 : infStrs[1].get().d_prefix.size();
  const InfiniteString& longInfStr = infStrs[longInx].get();
  const InfiniteString& shortInfStr = infStrs[1 - longInx].get();
  const size_t longStartInx = startInx[longInx];
  const size_t shortStartInx = startInx[1 - longInx];
  short isThisLonger = longInx == 0 ? 1 : -1;

  std::pair<short, size_t> cmpRes = cmpPartInfStr(longInfStr, shortInfStr, prefixLen, longStartInx, shortStartInx, j);

  if (cmpRes.first > 0) {
    return std::pair{isThisLonger, cmpRes.second};
  }
  if (cmpRes.first < 0) {
    return std::pair{isThisLonger * -1, cmpRes.second};
  }

  j = j > prefixLen ? j - prefixLen : 0;

  size_t maxSuffixLen =
      max(longInfStr.d_suffix.size(), shortInfStr.d_suffix.size());
  size_t s_rem = (shortInfStr.d_suffix.size() - (maxSuffixLen % shortInfStr.d_suffix.size())) % shortInfStr.d_suffix.size();
  size_t expSuffixLen = maxSuffixLen + s_rem;
  size_t l_startSuf = prefixLen + longStartInx;
  size_t s_startSuf = prefixLen + shortStartInx;

  cmpRes = cmpPartInfStr(longInfStr, shortInfStr, expSuffixLen, l_startSuf, s_startSuf, j);
  size_t inxMismatch = cmpRes.second + prefixLen;
  if (cmpRes.first > 0) {
    return std::pair{isThisLonger, inxMismatch};
  }
  if (cmpRes.first < 0) {
    return std::pair{isThisLonger * -1, inxMismatch};
  }
  inxMismatch += 1;

  size_t indentation = expSuffixLen % longInfStr.d_suffix.size();

  // one indentation check is enough
  if (longInfStr.d_suffixSuffixesVec[indentation].second != 0) {
    return std::pair
              {longInfStr.d_suffixSuffixesVec[indentation].second * isThisLonger, 
                inxMismatch + longInfStr.d_suffixSuffixesVec[indentation].first};
  }
  return std::pair{0, std::string::npos};

  // ///////////////////////////////////////////////////////////////////
  // alternative approach to find the first mismatch in the suffixes, but it is not efficient enough

  // size_t mod_jumps = indentation;

  // j = j > expSuffixLen ? j - expSuffixLen : 0;
  // size_t jIndentAddinition = (j / expSuffixLen) + 1;
  // size_t minJumps = longInfStr.d_suffix.size()
  //                   / std::gcd(mod_jumps, longInfStr.d_suffix.size());
  // if (jIndentAddinition >= minJumps) {
  //   return std::pair{0, std::string::npos};
  // }
  // indentation = (jIndentAddinition * mod_jumps) % longInfStr.d_suffix.size();
  // inxMismatch += (jIndentAddinition - 1) * expSuffixLen;

  // while (indentation != 0) {
  //   if (longInfStr.d_suffixSuffixesVec[indentation].second != 0) {
  //     return std::pair
  //                 {longInfStr.d_suffixSuffixesVec[indentation].second * isThisLonger, 
  //                   inxMismatch + longInfStr.d_suffixSuffixesVec[indentation].first};
  //   }
  //   indentation = (indentation + mod_jumps) % longInfStr.d_suffix.size();
  //   inxMismatch += expSuffixLen;
  // }

  // return std::pair{0, std::string::npos};
  // /////////////////////////////////////////////////

}


std::pair<short, size_t> InfiniteString::naiveCmp(const InfiniteString& y, size_t i, size_t j) const
{
  if (i != 0)
  {
    return substr(i).naiveCmp(y, 0, j);
  }
  String prefix_y = y.getPrefix();
  String suffix_y = y.getSuffix();
  String prefix_t = d_prefix;
  String suffix_t = d_suffix;

  if (prefix_t.size() < prefix_y.size())
  {
    prefix_t = prefix(prefix_y.size());
    size_t rotate_inx = (prefix_y.size() - prefix_t.size()) % suffix_t.size();
    suffix_t = rotate(suffix_t, rotate_inx);
  }
  else if (prefix_t.size() > prefix_y.size())
  {
    prefix_y = y.prefix(prefix_t.size());
    size_t rotate_inx = (prefix_t.size() - prefix_y.size()) % suffix_y.size();
    suffix_y = rotate(suffix_y, rotate_inx);
  }

  size_t pSkip = min(j, prefix_t.size());
  std::pair<short, size_t> cmpRes =
      cmpStr(prefix_t.suffix(prefix_t.size() - pSkip),
             prefix_y.suffix(prefix_y.size() - pSkip));
  if (cmpRes.first > 0) {
    return std::pair{1, cmpRes.second + pSkip};
  }
  if (cmpRes.first < 0) {
    return std::pair{-1, cmpRes.second + pSkip};
  }

  size_t suffix_len = std::lcm(suffix_t.size(), suffix_y.size());
  suffix_t =
      prefix(suffix_len + prefix_t.size()).suffix(suffix_len);
  suffix_y =
      y.prefix(suffix_len + prefix_y.size()).suffix(suffix_len);

  size_t sSkip = j > prefix_t.size() ? min(j - prefix_t.size(), suffix_len) : 0;
  cmpRes = cmpStr(suffix_t.suffix(suffix_len - sSkip),
                  suffix_y.suffix(suffix_len - sSkip));
  if (cmpRes.first > 0) {
    return std::pair{1, cmpRes.second + prefix_t.size() + sSkip};
  }
  if (cmpRes.first < 0) {
    return std::pair{-1, cmpRes.second + prefix_t.size() + sSkip};
  }
  return std::pair{0, std::string::npos};
}

std::vector<std::size_t> InfiniteString::findAux(const String& y, bool findAll, const std::size_t start) const {
  if (y.empty()) {
    if (findAll) {
      size_t end = start < d_prefix.size() ? d_prefix.size() + d_suffix.size() - 1
                                           : d_suffix.size() + start - 1;
      std::vector<size_t> retVec(end - start + 1);
      std::iota(retVec.begin(), retVec.end(), start);
      return retVec;
    }
    return std::vector<size_t>{start};
  }
  size_t prefixPart = start < d_prefix.size() ? d_prefix.size() - start : 0;
  String relevantSub =
      substr(start, prefixPart + d_suffix.size() + y.size() - 1);
  size_t findInx = relevantSub.find(y, 0);
  if (!findAll) {
    return findInx == std::string::npos ? std::vector<size_t>{} : std::vector<size_t>{findInx + start};
  }
  std::vector<size_t> retVec;
  while (findInx != std::string::npos) {
    retVec.push_back(findInx + start);
    findInx = relevantSub.find(y, findInx + 1);
  }
  return retVec;
}

std::vector<std::size_t> InfiniteString::findAux(const InfiniteString& y, bool findAll, const std::size_t start) const {
  size_t textPos = start;
  std::vector<size_t> retVec;
  size_t prefixPart = start < d_prefix.size() ? d_prefix.size() - start : 0;
  size_t maxTextPos = prefixPart + d_suffix.size() - 1 + start;
  size_t jumps = 0;
  while (textPos <= maxTextPos){
    std::pair<short, size_t> cmpRes = cmp(y, textPos, jumps);
    jumps = cmpRes.first == 0 ? maxTextPos - textPos : cmpRes.second;
    size_t indentation = 0;
    while (indentation <= jumps) {
      std::pair<size_t, short> indentationPair =
          indentation < y.d_fullSuffixesVec.size()
              ? y.d_fullSuffixesVec[indentation]
              : y.d_fullSuffixesVec[((indentation - y.d_fullSuffixesVec.size())
                                    % y.d_suffix.size()) + y.d_prefix.size()];
      size_t unmatchIndentationInx = indentationPair.first;
      if (indentationPair.second == 0)
      {
        size_t sufIndentationInx = (y.d_suffix.size() - indentation % y.d_suffix.size()) % y.d_suffix.size();
        unmatchIndentationInx =
            y.d_suffixSuffixesVec[sufIndentationInx].second == 0
                ? std::string::npos
                : unmatchIndentationInx + 1
                      + y.d_suffixSuffixesVec[sufIndentationInx].first;
      }
      if (unmatchIndentationInx == std::string::npos && cmpRes.first == 0) {
        retVec.push_back(textPos + indentation);
        if (!findAll) {
          return retVec;
        }
      }
      else if (unmatchIndentationInx != std::string::npos && (unmatchIndentationInx + indentation == cmpRes.second)) {
        break;
      }
      indentation += 1;
    }
    textPos += indentation;
    jumps = jumps > indentation ? jumps - indentation : 0;
  }
  return retVec;
}

void InfiniteString::rewriteIntString() {
  const size_t origSuffixSize = d_suffix.size();

  // STAGE 1 - minimize the suffix to its shortest repeating unit.
  // The smallest i > 0 such that rotating the suffix by i gives the same suffix
  // is the length of this unit (and it always divides the suffix size).
  size_t unitSize = 1;
  while (unitSize < d_suffix.size()
         && d_suffixSuffixesVec[unitSize].second != 0)
  {
    unitSize++;
  }
  d_suffix = d_suffix.prefix(unitSize);

  // STAGE 2 - minimize the prefix.
  // Count how many of the prefix's last characters match the suffix read
  // cyclically from its end. These characters are part of the repetition, so
  // they are removed from the prefix and the suffix is rotated accordingly,
  // e.g. "b" + "ab"^w becomes "" + "ba"^w.
  const std::vector<unsigned>& p = d_prefix.getVec();
  const std::vector<unsigned>& s = d_suffix.getVec();
  size_t k = 0;
  while (k < p.size()
         && p[p.size() - 1 - k] == s[s.size() - 1 - (k % s.size())])
  {
    k++;
  }
  const size_t rotate_inx = (unitSize - k % unitSize) % unitSize;
  d_prefix = d_prefix.prefix(d_prefix.size() - k);
  d_suffix = rotate(d_suffix, rotate_inx);

  // STAGE 3 - update d_suffixSuffixesVec if the suffix was changed
  if (unitSize != origSuffixSize || rotate_inx != 0)
  {
    buildSuffixSuffixesVec(d_suffix);
  }
}

void InfiniteString::buildSuffixSuffixesVec(const String& s) {
  size_t n = s.size();
  std::vector<std::pair<size_t, short>> tmpSuffixesVec = buildSuffixesVec(s);
  d_suffixSuffixesVec.resize(n);
  d_suffixSuffixesVec[0] = tmpSuffixesVec[0];
  for (size_t i = 1; i < n; i++) {
    if (tmpSuffixesVec[i].second != 0) {
      d_suffixSuffixesVec[i] = tmpSuffixesVec[i];
      continue;
    }
    d_suffixSuffixesVec[i].first = tmpSuffixesVec[n - i].first + n - i;
    d_suffixSuffixesVec[i].second = -1 * tmpSuffixesVec[n - i].second;
  }
}

void InfiniteString::buildFullSuffixesVec(const String& p, const String& s) {
  size_t expSuffixSize = p.size() > 0 ? p.size() - 1 : 0;
  String strSuf = expandSuffix(s, expSuffixSize);
  std::vector<std::pair<size_t, short>> tmpVec =
      buildSuffixesVec(p.concat(s.concat(strSuf)));
  d_fullSuffixesVec.assign(tmpVec.begin(),
                           tmpVec.begin() + p.size() + s.size());
}

std::vector<std::pair<size_t, short>> InfiniteString::buildSuffixesVec(const String& s) {
  if (s.empty()) {
    return {};
  }
  const std::vector<unsigned> s_vec = s.getVec();
  std::vector<std::pair<size_t, short>> suffixesVec(s.size(), {s.size(), 0});
  suffixesVec[0] = {0, 0};
  size_t i = 1;
  size_t j = 0;
  while (i < s.size()) {
    while (j + i < s.size() && s_vec[0 + j] == s_vec[i+j]) {
      j++;
    }
    short bigger = (j + i) == s.size() ? 0
                                 : (s_vec[0 + j] < s_vec[i + j]) - (s_vec[0 + j] > s_vec[i + j]);   

    j = min(s.size() - i - 1, j);
    suffixesVec[i] = {j, bigger};

    size_t k = 1;
    while (k <= j) {
      if (suffixesVec[k].first > suffixesVec[i].first - k) {
        suffixesVec[i + k] = {suffixesVec[i].first - k, bigger};
      }
      else if (suffixesVec[k].first < suffixesVec[i].first - k + (1 - bigger * bigger)) {
        suffixesVec[i + k] = {suffixesVec[k].first, suffixesVec[k].second};
      }
      else {
        break;
      }
      k++;
    }
    j = (j > k) ? (j - k) : 0;
    i += k;
  }

  return suffixesVec;
}

std::pair<short, size_t> InfiniteString::cmpStr(const String& x, const String& y)
{
  if (x.size() != y.size())
  {
    return x.size() < y.size() ? std::pair{-1, x.size()}
                               : std::pair{1, y.size()};
  }
  const std::vector<unsigned int>& x_vec = x.getVec();
  const std::vector<unsigned int>& y_vec = y.getVec();
  for (unsigned int i = 0; i < x.size(); ++i)
  {
    if (x_vec[i] != y_vec[i])
    {
      unsigned cp = x_vec[i];
      unsigned cpy = y_vec[i];
      return cp < cpy ? std::pair{-1, i} : std::pair{1, i};
    }
  }
  if (x.size() == 0) {
    return std::pair{0, std::string::npos};
  }
  return std::pair{0, x.size() - 1};
}

std::pair<short, size_t> InfiniteString::cmpPartInfStr(const InfiniteString& x, const InfiniteString& y, size_t len, size_t start_x, size_t start_y, size_t skip) {
  if (len == 0) {
    return std::pair{0, std::string::npos};
  }
  if (skip >= len) {
    return std::pair{0, len - 1};
  }
  const std::vector<unsigned int>& x_preVec = x.d_prefix.getVec();
  const std::vector<unsigned int>& y_preVec = y.d_prefix.getVec();
  const std::vector<unsigned int>& x_sufVec = x.d_suffix.getVec();
  const std::vector<unsigned int>& y_sufVec = y.d_suffix.getVec();
  std::vector<size_t> x_startInxs = {
      start_x + skip,
      0 + (start_x + skip >= x.d_prefix.size()) * (start_x + skip - x.d_prefix.size())};
  std::vector<size_t> y_startInxs = {
      start_y + skip,
      0 + (start_y + skip >= y.d_prefix.size()) * (start_y + skip - y.d_prefix.size())};

  const std::vector<unsigned int>* x_curVec =
      (start_x + skip < x.d_prefix.size()) ? &x_preVec : &x_sufVec;
  size_t x_curInx = (start_x + skip < x.d_prefix.size())
                            ? start_x + skip
                            : (start_x + skip - x.d_prefix.size()) % x.d_suffix.size();
  const std::vector<unsigned int>* y_curVec =
      (start_y + skip < y.d_prefix.size()) ? &y_preVec : &y_sufVec;
  size_t y_curInx = (start_y + skip < y.d_prefix.size())
                            ? start_y + skip
                            : (start_y + skip - y.d_prefix.size()) % y.d_suffix.size();

  for (size_t i = 0; i < len - skip; ++i){
    if ((*x_curVec)[x_curInx] != (*y_curVec)[y_curInx]) {
      unsigned cp = (*x_curVec)[x_curInx];
      unsigned cpy = (*y_curVec)[y_curInx];
      return cp < cpy ? std::pair{-1, i + skip} : std::pair{1, i + skip};
    }
    if (x_curInx == x_curVec -> size() - 1) {
      x_curVec = &x_sufVec;
      x_curInx = 0;
    }
    else {
      x_curInx += 1;
    }
    if (y_curInx == y_curVec -> size() - 1) {
      y_curVec = &y_sufVec;
      y_curInx = 0;
    }
    else {
      y_curInx += 1;
    }
  }
  return std::pair{0, len - 1}; 
}

String InfiniteString::expandSuffix(const String& s, size_t newSize) {
  size_t remSize = newSize;
  String strSuf;
  while (remSize >= s.size()) {
    strSuf = strSuf.concat(s);
    remSize -= s.size();
  }
  if (remSize || strSuf.empty()) {
    strSuf = strSuf.concat(s);
  }
  return strSuf;
}

namespace infinite_strings {

size_t InfiniteStringHashFunction::operator()(const InfiniteString& s) const
{
  // hash the prefix and the suffix separately and combine them, so that e.g.
  // ("ab", "c") and ("a", "bc") are not hashed as the same sequence of chars
  strings::StringHashFunction h;
  uint64_t ret = fnv1a::fnv1a_64(h(s.getPrefix()));
  ret = fnv1a::fnv1a_64(h(s.getSuffix()), ret);
  return static_cast<size_t>(ret);
}

}  // namespace infinite_strings

std::ostream& operator<<(std::ostream& os, const InfiniteString& s)
{
  return os << s.getPrefix() << " ++ (" << s.getSuffix() << ")^w";
}

} // namespace cvc5::internal