/**
 * @file names.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Comparison of names that people type.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_BASE_NAMES_H_
#define HEXAMETRIC_BASE_NAMES_H_
#include <string>      // for std::string
#include <string_view> // for std::string_view

namespace hexametric::base {
/**
 * @brief Reduce a name to lower case letters and digits, so that
 * "Square tube", "square-tube" and "SquareTube" are the same name
 */
inline std::string NormalizeName(std::string_view name) {
  std::string normalized;
  for (const char c : name) {
    if (c >= 'A' && c <= 'Z') {
      normalized += static_cast<char>(c - 'A' + 'a');
    } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
      normalized += c;
    }
  }
  return normalized;
}

/**
 * @brief Compare two names, ignoring case, spaces and punctuation
 */
inline bool SameName(std::string_view a, std::string_view b) {
  return NormalizeName(a) == NormalizeName(b);
}
} // namespace hexametric::base
#endif // HEXAMETRIC_BASE_NAMES_H_
