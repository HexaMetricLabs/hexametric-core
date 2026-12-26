/**
 * @file material_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the material data.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/materials/material.h" // for Material

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <set>       // for std::set
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string

#include "hexametric/hexametric-base/names.h" // for NormalizeName

namespace hexametric::core::materials {
TEST(MaterialTest, HasPublishedDensities) {
  const auto density = [](const char* family, const char* grade) {
    return FindMaterial(family, grade).density.to<double>();
  };
  EXPECT_DOUBLE_EQ(density("Aluminium", "6061"), 2700);
  EXPECT_DOUBLE_EQ(density("Stainless steel", "304"), 8000);
  EXPECT_DOUBLE_EQ(density("Steel", "A36"), 7850);
  EXPECT_DOUBLE_EQ(density("Titanium", "Grade 5"), 4430);
  EXPECT_DOUBLE_EQ(density("Brass", "360"), 8500);
  EXPECT_DOUBLE_EQ(density("Gold", "24k"), 19300);
  EXPECT_DOUBLE_EQ(density("Silver", "999"), 10490);
  // These used the values of pure iron and pure silicon before
  EXPECT_DOUBLE_EQ(density("Alloy copper", "194 Iron"), 8910);
  EXPECT_DOUBLE_EQ(density("Alloy copper", "655 Silicon"), 8530);
}

TEST(MaterialTest, AllValuesArePlausible) {
  EXPECT_EQ(Materials().size(), 115U);
  for (const auto& material : Materials()) {
    SCOPED_TRACE(std::string(material.family) + " " +
                 std::string(material.grade));
    const auto density = material.density.to<double>();
    EXPECT_GE(density, material.family == "Plastic" ? 900 : 1700);
    EXPECT_LE(density, material.fineness ? 21500 : 9000);
    if (material.melting_point) {
      EXPECT_GT(material.melting_point->to<double>(), 600);
      EXPECT_LT(material.melting_point->to<double>(), 2100);
    }
    if (material.poissons_ratio) {
      EXPECT_GE(*material.poissons_ratio, 0.25);
      EXPECT_LE(*material.poissons_ratio, 0.42);
    }
    if (material.thermal_conductivity) {
      EXPECT_GT(*material.thermal_conductivity, 0.1);
      EXPECT_LT(*material.thermal_conductivity, 431);
    }
    if (material.elastic_modulus) {
      EXPECT_GT(material.elastic_modulus->to<double>(), 1e9);
      EXPECT_LT(material.elastic_modulus->to<double>(), 230e9);
    }
    EXPECT_EQ(material.source.substr(0, 8), "https://");
  }
}

TEST(MaterialTest, PreciousMetalsHaveFineness) {
  EXPECT_DOUBLE_EQ(FindMaterial("Gold", "18k Yellow").fineness.value(), 0.75);
  EXPECT_FALSE(FindMaterial("Steel", "A36").fineness.has_value());
  for (const auto& material : Materials()) {
    const bool precious =
        material.family == "Gold" || material.family == "Silver" ||
        material.family == "Platinum" || material.family == "Palladium";
    EXPECT_EQ(material.fineness.has_value(), precious);
    if (material.fineness) {
      EXPECT_GE(*material.fineness, 0.375);
      EXPECT_LT(*material.fineness, 1);
    }
  }
}

TEST(MaterialTest, NamesAreUnique) {
  std::set<std::string> names;
  for (const auto& material : Materials()) {
    EXPECT_TRUE(names
                    .insert(base::NormalizeName(material.family) + "/" +
                            base::NormalizeName(material.grade))
                    .second)
        << material.family << " " << material.grade;
  }
}

TEST(MaterialTest, FindsNamesInAnySpelling) {
  EXPECT_EQ(FindMaterial("stainless-steel", "17-4ph").grade, "17-4 PH");
  EXPECT_EQ(FindMaterial("ALLOY COPPER", "194iron").grade, "194 Iron");
}

TEST(MaterialTest, RejectsUnknownNames) {
  EXPECT_THROW(FindMaterial("Unobtainium", "1"), std::invalid_argument);
  EXPECT_THROW(FindMaterial("Aluminium", "nonsense"), std::invalid_argument);
  EXPECT_THROW(FindMaterial("Aluminium", ""), std::invalid_argument);
  EXPECT_THROW(MaterialsInFamily("Unobtainium"), std::invalid_argument);
}

TEST(MaterialTest, FamiliesCoverAllMaterials) {
  std::size_t count = 0;
  for (const auto& family : MaterialFamilies()) {
    count += MaterialsInFamily(family).size();
  }
  EXPECT_EQ(count, Materials().size());
}
} // namespace hexametric::core::materials
