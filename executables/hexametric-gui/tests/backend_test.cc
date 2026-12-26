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

#include <QCoreApplication> // for QCoreApplication
#include <QFile>            // for QFile
#include <QSettings>        // for QSettings
#include <QTemporaryDir>    // for QTemporaryDir
#include <QVector3D>        // for QVector3D
#include <cmath>            // for std::pow
#include <limits>           // for std::numeric_limits
#include <utility>          // for std::pair

namespace hexametric_test::gui_test {
using hexametric::gui::Backend;

void Select(Backend& backend, const char* shape, const char* material,
            const char* grade) {
  backend.SetShapeIndex(backend.GetShapes().indexOf(shape));
  backend.SetMaterialIndex(backend.GetMaterials().indexOf(material));
  backend.SetGradeIndex(backend.GetGrades().indexOf(grade));
}

/**
 * @brief Enter the example that is shown for each dimension
 */
void EnterExamples(Backend& backend) {
  const auto dimensions = backend.GetDimensions();
  for (int i = 0; i < dimensions.size(); ++i) {
    backend.setDimension(i, dimensions[i].toMap()["example"].toDouble());
  }
}

void ExpectEmpty(const Backend& backend) {
  EXPECT_TRUE(backend.IsEmpty());
  EXPECT_EQ(backend.GetShapeIndex(), -1);
  EXPECT_EQ(backend.GetMaterialIndex(), -1);
  EXPECT_EQ(backend.GetGradeIndex(), -1);
  EXPECT_TRUE(backend.GetDimensions().isEmpty());
  EXPECT_TRUE(backend.GetGrades().isEmpty());
  EXPECT_TRUE(backend.GetFileName().isEmpty());
  EXPECT_FALSE(backend.NeedsFile());
  EXPECT_TRUE(backend.GetMaterialProperties().isEmpty());
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_TRUE(backend.GetSize().isEmpty());
  EXPECT_FALSE(backend.GetMesh());
  EXPECT_EQ(backend.GetPrice(), 0);
  EXPECT_EQ(backend.GetGeometryState(), "empty");
  EXPECT_EQ(backend.GetNextStep(),
            "Select a shape or open a supported geometry file to get started.");
}

TEST(BackendTest, StartsEmpty) {
  Backend backend;
  ExpectEmpty(backend);
  // There is nothing to store a price for
  backend.setPrice(5);
  backend.SetPriceUnit("g");
  ExpectEmpty(backend);
}

TEST(BackendTest, GuidesToTheResult) {
  constexpr auto kMissing = std::numeric_limits<double>::quiet_NaN();
  Backend backend;
  backend.SetShapeIndex(backend.GetShapes().indexOf("Pipe"));
  EXPECT_FALSE(backend.IsEmpty());
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
  EXPECT_EQ(backend.GetNextStep(),
            "Enter the outer diameter, wall and length.");
  for (const auto& dimension : backend.GetDimensions()) {
    EXPECT_TRUE(std::isnan(dimension.toMap()["meters"].toDouble()));
  }
  backend.setDimension(0, 0.05);
  backend.setDimension(1, 0.003);
  EXPECT_EQ(backend.GetNextStep(), "Enter the length.");
  EXPECT_FALSE(backend.GetMesh());

  // The geometry doesn't need a material
  backend.setDimension(2, 1);
  EXPECT_EQ(backend.GetGeometryState(), "ready");
  EXPECT_TRUE(backend.GetMesh());
  EXPECT_EQ(backend.GetSize().size(), 3);
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_EQ(backend.GetNextStep(), "Select a material.");

  backend.SetMaterialIndex(backend.GetMaterials().indexOf("Steel"));
  EXPECT_EQ(backend.GetGradeIndex(), -1);
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_EQ(backend.GetNextStep(), "Select a grade.");
  backend.SetGradeIndex(0);
  EXPECT_TRUE(backend.GetResult().contains("mass"));
  EXPECT_EQ(backend.GetNextStep(), "");

  // No old result stays if something is missing again
  backend.setDimension(2, kMissing);
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_FALSE(backend.GetMesh());
  EXPECT_TRUE(backend.GetMaterialProperties().contains("density"));
  backend.setDimension(2, 1);
  EXPECT_TRUE(backend.GetResult().contains("mass"));

  backend.SetMaterialIndex(backend.GetMaterials().indexOf("Gold"));
  EXPECT_EQ(backend.GetGradeIndex(), -1);
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_TRUE(backend.GetMesh());

  // Another shape has other dimensions
  backend.SetShapeIndex(backend.GetShapes().indexOf("Square bar"));
  EXPECT_EQ(backend.GetNextStep(), "Enter the side and length.");
  EXPECT_FALSE(backend.GetMesh());
}

TEST(BackendTest, ResetsEverything) {
  Backend backend;
  Select(backend, "Pipe", "Steel", "A36");
  EnterExamples(backend);
  backend.setFileUnit(1);
  EXPECT_TRUE(backend.GetResult().contains("mass"));
  int resets = 0;
  QObject::connect(&backend, &Backend::wasReset, [&resets] { ++resets; });
  backend.reset();
  EXPECT_EQ(resets, 1);
  ExpectEmpty(backend);
  EXPECT_EQ(backend.GetFileUnit(), 1e-3);
  // The same selection works again, and starts without dimensions
  Select(backend, "Pipe", "Steel", "A36");
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
}

TEST(BackendTest, CalculatesPart) {
  Backend backend;
  Select(backend, "Square bar", "Aluminium", "6061");
  backend.setDimension(0, 0.1);
  backend.setDimension(1, 2);
  const auto result = backend.GetResult();
  EXPECT_NEAR(result["mass"].toDouble(), 54, 1e-9);
  EXPECT_NEAR(result["massPerLength"].toDouble(), 27, 1e-9);
  EXPECT_NEAR(result["volume"].toDouble(), 0.02, 1e-12);
  EXPECT_NEAR(result["surfaceArea"].toDouble(), 0.82, 1e-12);
  EXPECT_FALSE(result.contains("pureMass"));
}

TEST(BackendTest, EveryShapeAndGradeWorks) {
  Backend backend;
  for (int shape = 0; shape < backend.GetShapes().size(); ++shape) {
    backend.SetShapeIndex(shape);
    if (backend.NeedsFile()) {
      continue;
    }
    EnterExamples(backend);
    EXPECT_EQ(backend.GetGeometryState(), "ready");
    EXPECT_EQ(backend.GetDimensions().last().toMap()["name"], "Length");
  }
  backend.SetShapeIndex(0);
  EnterExamples(backend);
  int grades = 0;
  for (int family = 0; family < backend.GetMaterials().size(); ++family) {
    backend.SetMaterialIndex(family);
    for (int grade = 0; grade < backend.GetGrades().size(); ++grade) {
      backend.SetGradeIndex(grade);
      EXPECT_GT(backend.GetResult()["mass"].toDouble(), 0);
      ++grades;
    }
  }
  EXPECT_EQ(grades, 209);
}

TEST(BackendTest, ExplainsInvalidDimensions) {
  Backend backend;
  Select(backend, "Pipe", "Steel", "A36");
  EnterExamples(backend);
  EXPECT_TRUE(backend.GetResult().contains("mass"));

  backend.setDimension(1, 1);
  EXPECT_EQ(backend.GetGeometryState(), "invalid");
  EXPECT_EQ(backend.GetDimensionError(),
            "Wall must be less than half the outer diameter");
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_FALSE(backend.GetMesh());

  for (const double invalid : {0.0, -1.0}) {
    backend.setDimension(1, invalid);
    EXPECT_EQ(backend.GetGeometryState(), "invalid");
    EXPECT_EQ(backend.GetNextStep(), "Correct the highlighted dimensions.");
    EXPECT_EQ(backend.GetDimensionError(), "");
    EXPECT_TRUE(backend.GetResult().isEmpty());
  }
  backend.setDimension(1, 0.003);
  EXPECT_TRUE(backend.GetResult().contains("mass"));

  Select(backend, "Square bar", "Steel", "A36");
  for (const double extreme : {1e200, 1e-200}) {
    backend.setDimension(0, extreme);
    backend.setDimension(1, extreme);
    EXPECT_EQ(backend.GetGeometryState(), "invalid");
    EXPECT_TRUE(backend.GetResult().isEmpty());
  }
}

TEST(BackendTest, ReadsFiles) {
  const QTemporaryDir folder;
  const auto write = [&folder](const char* name, const QByteArray& data) {
    QFile file(folder.filePath(name));
    file.open(QIODevice::WriteOnly);
    file.write(data);
    return file.fileName();
  };
  // Tetrahedron with sides of 10, 10 and 30 at a right angle
  QByteArray stl = "solid\n";
  for (const char* face : {"0 0 0,0 10 0,10 0 0", "0 0 0,10 0 0,0 0 30",
                           "0 0 0,0 0 30,0 10 0", "10 0 0,0 10 0,0 0 30"}) {
    for (const auto& vertex : QByteArray(face).split(',')) {
      stl += "vertex " + vertex + "\n";
    }
  }
  Backend backend;
  Select(backend, "STL file", "Aluminium", "6061");
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
  EXPECT_EQ(backend.GetNextStep(), "Choose an STL file.");
  EXPECT_TRUE(backend.GetDimensions().isEmpty());
  backend.SetFile(write("part ü.stl", stl));
  EXPECT_EQ(backend.GetFileName(), "part ü.stl");
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 2700e-6 / 2, 1e-12);
  EXPECT_FALSE(backend.GetResult().contains("massPerLength"));
  EXPECT_NEAR(backend.GetSize().at(2).toDouble(), 0.03, 1e-9);
  EXPECT_FALSE(backend.FileHasUnit());
  backend.setFileUnit(1e-2);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 2700e-3 / 2, 1e-9);

  Select(backend, "DXF file", "Aluminium", "6061");
  EXPECT_EQ(backend.GetFileName(), "");
  backend.setFileUnit(1e-3);
  backend.SetFile(write("part.dxf",
                        "0\nSECTION\n2\nENTITIES\n0\nCIRCLE\n10\n0\n20\n0\n"
                        "40\n10\n0\nENDSEC\n0\nEOF\n"));
  EXPECT_EQ(backend.GetDimensions().at(0).toMap()["name"], "Thickness");
  EXPECT_EQ(backend.GetNextStep(), "Enter the thickness.");
  EXPECT_FALSE(backend.FileHasUnit());
  backend.setDimension(0, 1);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 0.848230016469244, 1e-9);
  EXPECT_TRUE(backend.GetMesh());
  backend.setDimension(0, -1);
  EXPECT_EQ(backend.GetGeometryState(), "invalid");
  EXPECT_FALSE(backend.GetMesh());
  // The unit in the file can't be changed
  backend.SetFile(write("inch.dxf",
                        "0\nSECTION\n2\nHEADER\n9\n$INSUNITS\n70\n1\n0\n"
                        "ENDSEC\n0\nSECTION\n2\nENTITIES\n0\nCIRCLE\n10\n0\n"
                        "20\n0\n40\n1\n0\nENDSEC\n0\nEOF\n"));
  EXPECT_TRUE(backend.FileHasUnit());
  EXPECT_NEAR(backend.GetFileUnit(), 0.0254, 1e-12);
  // A file selects its shape
  backend.SetFile(folder.filePath("part ü.stl"));
  EXPECT_EQ(backend.GetShapes().at(backend.GetShapeIndex()), "STL file");
  EXPECT_FALSE(backend.FileHasUnit());
  EXPECT_TRUE(backend.GetResult().contains("mass"));

  // A bad file removes the result of the one before
  backend.SetFile(folder.filePath("missing.dxf"));
  EXPECT_EQ(backend.GetGeometryState(), "invalid");
  EXPECT_TRUE(backend.GetFileError().startsWith("Can't open"));
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_FALSE(backend.GetMesh());
  backend.SetFile(write("part.step", "ISO-10303-21;"));
  EXPECT_EQ(backend.GetFileError(), "Only STL and DXF files are supported.");
  EXPECT_EQ(backend.GetGeometryState(), "invalid");

  Select(backend, "Cylinder", "Steel", "A36");
  EXPECT_EQ(backend.GetFileError(), "");
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
}

TEST(BackendTest, CalculatesCost) {
  // Don't touch the settings of the user
  const QTemporaryDir folder;
  QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope,
                     folder.path());
  QCoreApplication::setOrganizationName("HexaMetricTest");
  QCoreApplication::setApplicationName("backend_test");

  Backend backend;
  // 1 cm^3 of 18k gold
  Select(backend, "Square bar", "Gold", "18k Yellow");
  backend.setDimension(0, 0.01);
  backend.setDimension(1, 0.01);
  EXPECT_FALSE(backend.GetResult().contains("cost"));
  EXPECT_EQ(backend.GetPriceUnit(), "g");
  backend.setPrice(100);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 0.0155, 1e-12);
  EXPECT_NEAR(backend.GetResult()["pureMass"].toDouble(), 0.011625, 1e-12);
  EXPECT_NEAR(backend.GetResult()["cost"].toDouble(), 1162.5, 1e-6);
  backend.SetPriceUnit("ozt");
  EXPECT_NEAR(backend.GetPrice(), 3110.34768, 1e-6);
  EXPECT_NEAR(backend.GetResult()["cost"].toDouble(), 1162.5, 1e-6);

  // All grades of gold share the price of pure gold
  Select(backend, "Square bar", "Gold", "9k Yellow");
  EXPECT_NEAR(backend.GetResult()["cost"].toDouble(), 11.2 * 0.375 * 100, 1e-6);

  // Other materials have their own price for the whole mass
  Select(backend, "Square bar", "Steel", "A36");
  EXPECT_FALSE(backend.GetResult().contains("cost"));
  EXPECT_EQ(backend.GetPriceUnit(), "kg");
  backend.setPrice(2);
  EXPECT_NEAR(backend.GetResult()["cost"].toDouble(), 0.0157, 1e-9);
  backend.SetCurrency("USD");
  EXPECT_FALSE(backend.GetResult().contains("cost"));

  // Prices are still there after a restart
  Backend restarted;
  EXPECT_EQ(restarted.GetCurrency(), "USD");
  restarted.SetCurrency("EUR");
  Select(restarted, "Square bar", "Gold", "24k");
  EXPECT_NEAR(restarted.GetPrice(), 3110.34768, 1e-6);
  restarted.setPrice(-1);
  EXPECT_EQ(restarted.GetPrice(), 0);
  EXPECT_FALSE(restarted.GetResult().contains("cost"));
}

/**
 * @brief Volume and surface area that the triangles of a mesh enclose, in SI
 * units. The volume is only right if all triangles face outwards.
 */
std::pair<double, double> Measure(const hexametric::gui::Mesh& mesh) {
  double volume = 0;
  double area = 0;
  for (std::size_t i = 0; i < mesh.triangles.size(); i += 18) {
    const auto* a = &mesh.triangles[i];
    const auto* b = a + 6;
    const auto* c = a + 12;
    const QVector3D u(b[0] - a[0], b[1] - a[1], b[2] - a[2]);
    const QVector3D v(c[0] - a[0], c[1] - a[1], c[2] - a[2]);
    const auto cross = QVector3D::crossProduct(u, v);
    volume += QVector3D::dotProduct(QVector3D(a[0], a[1], a[2]), cross) / 6;
    area += cross.length() / 2;
    // Normals point outwards too. Thin slivers have no clear direction.
    if (cross.length() > 1e-6F) {
      EXPECT_GT(QVector3D::dotProduct(cross, QVector3D(a[3], a[4], a[5])), 0);
    }
  }
  return {volume * std::pow(mesh.radius, 3), area * std::pow(mesh.radius, 2)};
}

TEST(MeshTest, MatchesEveryShape) {
  Backend backend;
  backend.SetMaterialIndex(0);
  backend.SetGradeIndex(0);
  for (int shape = 0; shape < backend.GetShapes().size() - 2; ++shape) {
    SCOPED_TRACE(backend.GetShapes().at(shape).toStdString());
    backend.SetShapeIndex(shape);
    EnterExamples(backend);
    const auto [volume, area] = Measure(*backend.GetMesh());
    const auto result = backend.GetResult();
    // Curves are drawn with short lines
    EXPECT_NEAR(volume / result["volume"].toDouble(), 1, 2e-3);
    EXPECT_NEAR(area / result["surfaceArea"].toDouble(), 1, 2e-3);
  }
}

TEST(BackendTest, IgnoresOutOfRangeValues) {
  Backend backend;
  for (const int index : {-1, 999}) {
    backend.SetShapeIndex(index);
    backend.SetMaterialIndex(index);
    backend.SetGradeIndex(index);
    backend.setDimension(index, 5);
  }
  ExpectEmpty(backend);
}
} // namespace hexametric_test::gui_test
