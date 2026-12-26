/**
 * @file backend_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the GUI backend.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <QFile>         // for QFile
#include <QTemporaryDir> // for QTemporaryDir
#include <limits>        // for std::numeric_limits

namespace hexametric_test::gui_test {
using hexametric::gui::Backend;

void Select(Backend& backend, const char* shape, const char* material,
            const char* grade) {
  backend.SetShapeIndex(backend.GetShapes().indexOf(shape));
  backend.SetMaterialIndex(backend.GetMaterials().indexOf(material));
  backend.SetGradeIndex(backend.GetGrades().indexOf(grade));
}

TEST(BackendTest, CalculatesPart) {
  Backend backend;
  Select(backend, "Square bar", "Aluminium", "6061");
  backend.setDimension(0, 0.1);
  backend.setDimension(1, 2);
  const auto result = backend.GetResult();
  EXPECT_FALSE(result.contains("error"));
  EXPECT_NEAR(result["mass"].toDouble(), 54, 1e-9);
  EXPECT_NEAR(result["massPerLength"].toDouble(), 27, 1e-9);
  EXPECT_NEAR(result["volume"].toDouble(), 0.02, 1e-12);
  EXPECT_NEAR(result["surfaceArea"].toDouble(), 0.82, 1e-12);
  EXPECT_EQ(result["outline"].toList().size(), 1);
  EXPECT_EQ(result["outline"].toList().at(0).toList().size(), 4);
}

TEST(BackendTest, EveryShapeAndGradeWorks) {
  Backend backend;
  for (int shape = 0; shape < backend.GetShapes().size(); ++shape) {
    backend.SetShapeIndex(shape);
    if (backend.NeedsFile()) {
      continue;
    }
    EXPECT_FALSE(backend.GetResult().contains("error"));
    EXPECT_EQ(backend.GetDimensions().last().toMap()["name"], "Length");
  }
  backend.SetShapeIndex(0);
  int grades = 0;
  for (int family = 0; family < backend.GetMaterials().size(); ++family) {
    backend.SetMaterialIndex(family);
    EXPECT_EQ(backend.GetGradeIndex(), 0);
    for (int grade = 0; grade < backend.GetGrades().size(); ++grade) {
      backend.SetGradeIndex(grade);
      EXPECT_GT(backend.GetResult()["mass"].toDouble(), 0);
      ++grades;
    }
  }
  EXPECT_EQ(grades, 95);
}

TEST(BackendTest, ExplainsInvalidDimensions) {
  Backend backend;
  Select(backend, "Pipe", "Steel", "A36");
  backend.setDimension(1, 1);
  EXPECT_EQ(backend.GetResult()["error"],
            "Wall must be less than half the outer diameter");
  EXPECT_FALSE(backend.GetResult().contains("mass"));
  backend.setDimension(1, std::numeric_limits<double>::quiet_NaN());
  EXPECT_EQ(backend.GetResult()["error"], "Wall must be above 0");
  backend.setDimension(1, 0.003);
  EXPECT_TRUE(backend.GetResult().contains("mass"));
}

TEST(BackendTest, ReadsFiles) {
  const QTemporaryDir folder;
  const auto write = [&folder](const char* name, const QByteArray& data) {
    QFile file(folder.filePath(name));
    file.open(QIODevice::WriteOnly);
    file.write(data);
    return file.fileName();
  };
  // Tetrahedron with three sides of 10 at a right angle
  QByteArray stl = "solid\n";
  for (const char* face : {"0 0 0,0 10 0,10 0 0", "0 0 0,10 0 0,0 0 10",
                           "0 0 0,0 0 10,0 10 0", "10 0 0,0 10 0,0 0 10"}) {
    for (const auto& vertex : QByteArray(face).split(',')) {
      stl += "vertex " + vertex + "\n";
    }
  }
  Backend backend;
  Select(backend, "STL file", "Aluminium", "6061");
  EXPECT_EQ(backend.GetResult()["error"], "Choose a file");
  EXPECT_TRUE(backend.GetDimensions().isEmpty());
  backend.SetFile(write("part ü.stl", stl));
  EXPECT_EQ(backend.GetFileName(), "part ü.stl");
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 2700e-6 / 6, 1e-12);
  EXPECT_FALSE(backend.GetResult().contains("massPerLength"));
  EXPECT_EQ(backend.GetResult()["size"].toList().size(), 3);
  backend.setFileUnit(1e-2);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 2700e-3 / 6, 1e-9);

  Select(backend, "DXF file", "Aluminium", "6061");
  EXPECT_EQ(backend.GetFileName(), "");
  backend.setFileUnit(1e-3);
  backend.SetFile(write("part.dxf",
                        "0\nSECTION\n2\nENTITIES\n0\nCIRCLE\n10\n0\n20\n0\n"
                        "40\n10\n0\nENDSEC\n0\nEOF\n"));
  backend.setDimension(0, 1);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 0.848230016469244, 1e-9);
  EXPECT_EQ(backend.GetResult()["outline"].toList().size(), 1);
  backend.setDimension(0, -1);
  EXPECT_EQ(backend.GetResult()["error"], "Length must be above 0");
  backend.SetFile(folder.filePath("missing.dxf"));
  EXPECT_TRUE(backend.GetResult()["error"].toString().startsWith("Can't open"));

  Select(backend, "Cylinder", "Steel", "A36");
  EXPECT_FALSE(backend.GetResult().contains("error"));
}

TEST(BackendTest, IgnoresOutOfRangeValues) {
  Backend backend;
  for (const int index : {-1, 999}) {
    backend.SetShapeIndex(index);
    backend.SetMaterialIndex(index);
    backend.SetGradeIndex(index);
    backend.setDimension(index, 5);
  }
  EXPECT_EQ(backend.GetShapeIndex(), 0);
  EXPECT_EQ(backend.GetMaterialIndex(), 0);
  EXPECT_EQ(backend.GetGradeIndex(), 0);
  EXPECT_FALSE(backend.GetResult().contains("error"));
}
} // namespace hexametric_test::gui_test
