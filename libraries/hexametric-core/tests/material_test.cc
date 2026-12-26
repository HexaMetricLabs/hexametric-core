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
  EXPECT_DOUBLE_EQ(density("Stainless steel", "304"), 7900);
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
  EXPECT_EQ(Materials().size(), 209U);
  for (const auto& material : Materials()) {
    SCOPED_TRACE(std::string(material.family) + " " +
                 std::string(material.grade));
    const auto density = material.density.to<double>();
    const bool light =
        material.family == "Wood" || material.family == "Concrete";
    const bool plastic = material.family == "Plastic" ||
                         material.family == "Reinforced plastic" ||
                         material.family == "Laminate";
    const bool metal = !light && !plastic && material.family != "Rubber" &&
                       material.family != "Glass and ceramic";
    EXPECT_GE(density, metal ? 1700 : light ? 100 : 800);
    EXPECT_LE(density, plastic || light                   ? 2300
                       : material.fineness                ? 21500
                       : material.family == "Other metal" ? 19300
                                                          : 9000);
    if (material.melting_point) {
      EXPECT_GT(material.melting_point->to<double>(), plastic ? 400 : 500);
      EXPECT_LT(material.melting_point->to<double>(), plastic ? 650 : 3700);
    }
    EXPECT_TRUE(plastic || !material.glass_transition);
    if (material.glass_transition) {
      EXPECT_GT(material.glass_transition->to<double>(), 200);
      EXPECT_LT(material.glass_transition->to<double>(), 500);
      if (material.melting_point) {
        EXPECT_LT(*material.glass_transition, *material.melting_point);
      }
    }
    if (material.poissons_ratio) {
      EXPECT_GE(*material.poissons_ratio, metal ? 0.25 : 0.1);
      EXPECT_LE(*material.poissons_ratio, metal ? 0.44 : 0.49);
    }
    if (material.thermal_conductivity) {
      EXPECT_GT(*material.thermal_conductivity, 0.1);
      EXPECT_LT(*material.thermal_conductivity, 431);
    }
    if (material.elastic_modulus) {
      EXPECT_GT(material.elastic_modulus->to<double>(), metal ? 10e9 : 0.2e9);
      EXPECT_LT(material.elastic_modulus->to<double>(),
                material.family == "Other metal" ? 420e9 : 230e9);
    }
    EXPECT_EQ(material.source.substr(0, 4), "http");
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
      EXPECT_GE(*material.fineness, 0.333);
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

TEST(MaterialTest, FindsAliases) {
  const auto grade = [](const char* family, const char* name) {
    return FindMaterial(family, name).grade;
  };
  EXPECT_EQ(grade("aluminum", "6061"), "6061");
  EXPECT_EQ(grade("stainless", "1.4301"), "304");
  EXPECT_EQ(grade("Titanium", "Ti-6Al-4V"), "Grade 5");
  EXPECT_EQ(grade("Copper", "C11000"), "110");
  EXPECT_EQ(grade("Plastic", "pla"), "PLA");
  EXPECT_EQ(grade("Plastic", "Nylon 6"), "PA6");
  EXPECT_FALSE(MaterialsInFamily("aluminum").empty());
  // Names from before duplicates were removed
  EXPECT_EQ(grade("Titanium", "6Al-4V"), "Grade 5");
  EXPECT_EQ(grade("Steel", "4140"), "4140");
  EXPECT_EQ(FindMaterial("Steel", "4140").family, "Alloy steel");
  EXPECT_THROW(grade("Brass", "4140"), std::invalid_argument);
}

TEST(MaterialTest, AliasesAreUnique) {
  for (const auto& material : Materials()) {
    for (const auto& alias : material.aliases) {
      SCOPED_TRACE(std::string(material.family) + " " + std::string(alias));
      if (alias.find('/') == std::string_view::npos) {
        EXPECT_EQ(&FindMaterial(material.family, alias), &material);
      }
    }
  }
}

TEST(MaterialTest, SearchesAllMaterials) {
  const auto first = [](const char* text) {
    const auto found = SearchMaterials(text);
    return found.empty() ? std::string()
                         : std::string(found.front()->family) + " " +
                               std::string(found.front()->grade);
  };
  EXPECT_EQ(first("pla"), "Plastic PLA");
  EXPECT_EQ(first("PA 6"), "Plastic PA6");
  EXPECT_EQ(first("nylon"), "Plastic PA6");
  EXPECT_EQ(first("1.4404"), "Stainless steel 316L");
  EXPECT_EQ(first("aluminum 6082"), "Aluminium 6082");
  EXPECT_EQ(first("grade 5"), "Titanium Grade 5");
  EXPECT_EQ(first("unobtainium"), "");
  EXPECT_EQ(first(" - "), "");
  // "Plastic" starts with "pla", but the other plastics don't fit
  EXPECT_EQ(SearchMaterials("pla").size(), 2U);
  EXPECT_EQ(SearchMaterials("gold").size(), MaterialsInFamily("Gold").size());
}

TEST(MaterialTest, OnlyPlasticsArePrintable) {
  EXPECT_TRUE(IsPrintable(FindMaterial("Plastic", "PLA")));
  EXPECT_TRUE(IsPrintable(FindMaterial("Reinforced plastic", "PLA-CF")));
  EXPECT_FALSE(IsPrintable(FindMaterial("Laminate", "FR-4")));
  EXPECT_FALSE(IsPrintable(FindMaterial("Steel", "A36")));
  EXPECT_FALSE(IsPrintable(
      CustomMaterial(units::density::kilograms_per_cubic_meter_t{1240})));
}

TEST(MaterialTest, MakesCustomMaterials) {
  using units::density::kilograms_per_cubic_meter_t;
  const auto material = CustomMaterial(kilograms_per_cubic_meter_t{1234});
  EXPECT_EQ(material.family, "Custom");
  EXPECT_DOUBLE_EQ(material.density.to<double>(), 1234);
  EXPECT_FALSE(material.fineness);
  EXPECT_THROW(CustomMaterial(kilograms_per_cubic_meter_t{0}),
               std::invalid_argument);
  EXPECT_THROW(CustomMaterial(kilograms_per_cubic_meter_t{-1}),
               std::invalid_argument);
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
