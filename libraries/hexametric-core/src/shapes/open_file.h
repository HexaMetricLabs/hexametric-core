/**
 * @file open_file.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Open a file for reading.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_OPEN_FILE_H_
#define HEXAMETRIC_CORE_SHAPES_OPEN_FILE_H_
#include <filesystem> // for std::filesystem
#include <fstream>    // for std::ifstream
#include <stdexcept>  // for std::invalid_argument

namespace hexametric::core::shapes {
inline std::ifstream OpenFile(const std::filesystem::path& file) {
  std::error_code error;
  std::ifstream stream(file, std::ios::binary);
  // Opening a folder succeeds on Linux
  if (!stream || std::filesystem::is_directory(file, error)) {
    throw std::invalid_argument("Can't open " + file.u8string());
  }
  return stream;
}
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_OPEN_FILE_H_
