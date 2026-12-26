/**
 * @file backend_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the GUI backend.
 * @version 0.1
 * @date 2023-05-20
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the  MIT license (MIT).
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <limits> // for std::numeric_limits

namespace hexametric_test::gui_test {
using hexametric::gui::Backend;

TEST(BackendTest, CalculatesDefaultPart) {
  Backend backend;
  backend.SetGradeIndex(backend.GetGrades().indexOf("194 Iron"));
  const auto result = backend.GetResult();
  EXPECT_NEAR(result["volume"].toDouble(), 0.00628319, 1e-8);
  EXPECT_NEAR(result["surfaceArea"].toDouble(), 0.18849556, 1e-8);
  EXPECT_NEAR(result["mass"].toDouble(),
              result["volume"].toDouble() * result["density"].toDouble(), 1e-9);
  EXPECT_GT(result["mass"].toDouble(), 0);
}

TEST(BackendTest, UpdatesWhenDimensionsChange) {
  Backend backend;
  const auto mass = backend.GetResult()["mass"].toDouble();
  backend.SetRadius(backend.GetRadius() * 2);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), mass * 4, 1e-9);
  backend.SetLength(backend.GetLength() / 2);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), mass * 2, 1e-9);
}

TEST(BackendTest, RejectsInvalidDimensions) {
  Backend backend;
  for (const double value :
       {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity()}) {
    backend.SetRadius(value);
    EXPECT_FALSE(backend.GetResult()["dimensionsValid"].toBool());
    EXPECT_FALSE(backend.GetResult().contains("mass"));
  }
  backend.SetRadius(0.1);
  EXPECT_TRUE(backend.GetResult().contains("mass"));
}

TEST(BackendTest, EveryGradeHasRealDataOrNoMass) {
  Backend backend;
  int grades = 0;
  for (int family = 0; family < backend.GetMaterials().size(); ++family) {
    backend.SetMaterialIndex(family);
    EXPECT_EQ(backend.GetGradeIndex(), 0);
    for (int grade = 0; grade < backend.GetGrades().size(); ++grade) {
      backend.SetGradeIndex(grade);
      const auto result = backend.GetResult();
      EXPECT_EQ(result.contains("mass"), result["materialValid"].toBool());
      ++grades;
    }
  }
  EXPECT_EQ(grades, 37);
}

TEST(BackendTest, MakesReadableLabels) {
  Backend backend;
  EXPECT_EQ(backend.GetMaterials().at(0), "Alloy Coppers");
  EXPECT_TRUE(backend.GetGrades().contains("194 Iron"));
  EXPECT_TRUE(backend.GetGrades().contains("715 Nickel Silver"));
  EXPECT_TRUE(backend.GetGrades().contains("Moldmax BeCu"));
}

TEST(BackendTest, IgnoresOutOfRangeSelection) {
  Backend backend;
  backend.SetMaterialIndex(-1);
  backend.SetMaterialIndex(99);
  backend.SetGradeIndex(-1);
  backend.SetGradeIndex(99);
  EXPECT_EQ(backend.GetMaterialIndex(), 0);
  EXPECT_EQ(backend.GetGradeIndex(), 0);
}
} // namespace hexametric_test::gui_test

/**
 * @brief Main function to run these tests
 */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
