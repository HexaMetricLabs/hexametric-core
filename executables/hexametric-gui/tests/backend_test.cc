/**
 * @file backend_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the GUI backend.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <QCoreApplication> // for QCoreApplication
#include <QElapsedTimer>    // for QElapsedTimer
#include <QFile>            // for QFile
#include <QSettings>        // for QSettings
#include <QTemporaryDir>    // for QTemporaryDir
#include <QUrl>             // for QUrl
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
            "Select a shape, or an STL or DXF file, to get started.");
}

/**
 * @brief Keeps the tests away from the settings of the user
 */
class TemporarySettings {
 public:
  explicit TemporarySettings(const char* name) {
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope,
                       folder_.path());
    QCoreApplication::setOrganizationName("HexaMetricTest");
    QCoreApplication::setApplicationName(name);
  }

 private:
  QTemporaryDir folder_;
};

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
  const TemporarySettings settings("files_test");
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
  EXPECT_EQ(backend.GetFileInfo()["format"], "STL");
  EXPECT_EQ(backend.GetFileInfo()["triangles"], 4);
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
  EXPECT_EQ(backend.GetFileInfo()["format"], "DXF");
  EXPECT_EQ(backend.GetFileInfo()["outlines"], 1);
  // A file selects its shape
  backend.SetFile(folder.filePath("part ü.stl"));
  EXPECT_EQ(backend.GetShapes().at(backend.GetShapeIndex()), "STL file");
  EXPECT_FALSE(backend.FileHasUnit());
  EXPECT_TRUE(backend.GetResult().contains("mass"));

  // A bad file removes the result of the one before
  backend.SetFile(folder.filePath("missing.dxf"));
  EXPECT_EQ(backend.GetGeometryState(), "invalid");
  EXPECT_TRUE(backend.GetFileError().startsWith("Can't open"));
  EXPECT_TRUE(backend.GetFileInfo().isEmpty());
  EXPECT_TRUE(backend.GetResult().isEmpty());
  EXPECT_FALSE(backend.GetMesh());
  backend.SetFile(write("part.step", "ISO-10303-21;"));
  EXPECT_EQ(backend.GetFileError(), "Only STL and DXF files are supported.");
  EXPECT_EQ(backend.GetGeometryState(), "invalid");

  Select(backend, "Cylinder", "Steel", "A36");
  EXPECT_EQ(backend.GetFileError(), "");
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
}

TEST(BackendTest, LoadsFilesInTheBackground) {
  const TemporarySettings settings("background_test");
  int argc = 0;
  const QCoreApplication app(argc, nullptr);
  const QTemporaryDir folder;
  const auto path = folder.filePath("circle.dxf");
  QFile file(path);
  file.open(QIODevice::WriteOnly);
  file.write(
      "0\nSECTION\n2\nENTITIES\n0\nCIRCLE\n10\n0\n20\n0\n40\n10\n0\n"
      "ENDSEC\n0\nEOF\n");
  file.close();
  const auto finish = [](const Backend& backend) {
    QElapsedTimer timer;
    timer.start();
    while (backend.GetGeometryState() == "loading" && timer.elapsed() < 5000) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
  };

  Backend backend;
  backend.openFile(QUrl("https://example.com/part.dxf"));
  EXPECT_EQ(backend.GetGeometryState(), "empty");
  backend.openFile(QUrl::fromLocalFile(path));
  EXPECT_EQ(backend.GetGeometryState(), "loading");
  EXPECT_EQ(backend.GetNextStep(), "Loading circle.dxf…");
  EXPECT_FALSE(backend.GetMesh());
  finish(backend);
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
  EXPECT_EQ(backend.GetNextStep(), "Enter the thickness.");

  // Something else that is selected meanwhile stays selected
  backend.openFile(QUrl::fromLocalFile(path));
  backend.SetShapeIndex(0);
  EXPECT_EQ(backend.GetGeometryState(), "incomplete");
  QElapsedTimer timer;
  timer.start();
  while (timer.elapsed() < 200) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
  }
  EXPECT_EQ(backend.GetShapeIndex(), 0);
  EXPECT_TRUE(backend.GetFileInfo().isEmpty());

  backend.openFile(QUrl::fromLocalFile(folder.filePath("missing.stl")));
  finish(backend);
  EXPECT_EQ(backend.GetGeometryState(), "invalid");

  // It is safe to quit while a file is loading
  Backend closed;
  closed.openFile(QUrl::fromLocalFile(path));
}

TEST(BackendTest, CalculatesCost) {
  const TemporarySettings settings("backend_test");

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

TEST(BackendTest, KeepsPricesOfRenamedGrades) {
  const TemporarySettings settings("renamed_test");
  // Stored by a version that listed these grades twice
  QSettings().setValue("prices/EUR/Steel/4140", 3);
  QSettings().setValue("prices/EUR/Titanium/6Al-4V", 40);

  Backend backend;
  Select(backend, "Square bar", "Titanium", "Grade 5");
  EXPECT_EQ(backend.GetPrice(), 40);
  Select(backend, "Square bar", "Alloy steel", "4140");
  EXPECT_EQ(backend.GetPrice(), 3);
  backend.setPrice(4);
  EXPECT_EQ(backend.GetPrice(), 4);
  EXPECT_FALSE(QSettings().contains("prices/EUR/Steel/4140"));
  backend.setPrice(0);
  EXPECT_EQ(backend.GetPrice(), 0);
}

TEST(BackendTest, UsesCustomDensity) {
  Backend backend;
  backend.SetShapeIndex(backend.GetShapes().indexOf("Square bar"));
  backend.setDimension(0, 0.1);
  backend.setDimension(1, 1);
  backend.SetMaterialIndex(backend.GetMaterials().indexOf("Custom density"));
  EXPECT_TRUE(backend.IsCustomMaterial());
  EXPECT_TRUE(backend.GetGrades().isEmpty());
  EXPECT_EQ(backend.GetNextStep(), "Enter the density.");
  backend.setDensity(1234);
  EXPECT_EQ(backend.GetNextStep(), "");
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 12.34, 1e-9);
  for (const double invalid : {0.0, -1.0, std::nan("")}) {
    backend.setDensity(invalid);
    EXPECT_TRUE(backend.GetResult().isEmpty());
  }
  backend.setDensity(1234);
  backend.SetMaterialIndex(0);
  EXPECT_FALSE(backend.IsCustomMaterial());
  EXPECT_TRUE(backend.GetResult().isEmpty());
  backend.reset();
  ExpectEmpty(backend);
  EXPECT_TRUE(std::isnan(backend.GetDensity()));
}

TEST(BackendTest, SearchesMaterials) {
  Backend backend;
  EXPECT_TRUE(backend.searchMaterials("").isEmpty());
  const auto found = backend.searchMaterials("1.4404");
  ASSERT_EQ(found.size(), 1);
  const auto entry = found[0].toMap();
  EXPECT_EQ(entry["grade"], "316L");
  EXPECT_EQ(entry["family"], "Stainless steel");
  EXPECT_TRUE(entry["aliases"].toString().contains("1.4404"));
  EXPECT_GT(entry["density"].toDouble(), 0);
  backend.SetMaterialIndex(entry["materialIndex"].toInt());
  backend.SetGradeIndex(entry["gradeIndex"].toInt());
  EXPECT_EQ(backend.GetMaterialProperties()["grade"], "316L");
}

TEST(BackendTest, ListsMaterials) {
  Backend backend;
  const auto all = backend.listMaterials(-1);
  EXPECT_EQ(all.size(), 209);
  int sum = 0;
  for (int family = 0; family < backend.GetMaterials().size(); ++family) {
    sum += backend.listMaterials(family).size();
  }
  EXPECT_EQ(sum, all.size());
  // The indices select the same grade
  for (const auto& item : all) {
    const auto entry = item.toMap();
    backend.SetMaterialIndex(entry["materialIndex"].toInt());
    backend.SetGradeIndex(entry["gradeIndex"].toInt());
    const auto material = backend.GetMaterialProperties();
    EXPECT_EQ(material["family"], entry["family"]);
    EXPECT_EQ(material["grade"], entry["grade"]);
    EXPECT_EQ(material["density"], entry["density"]);
  }
}

TEST(BackendTest, EstimatesPrintedMass) {
  Backend backend;
  Select(backend, "Square bar", "Plastic", "PLA");
  backend.setDimension(0, 0.02);
  backend.setDimension(1, 0.02);
  EXPECT_TRUE(backend.IsPrintable());
  EXPECT_FALSE(backend.GetResult().contains("printedMass"));
  backend.setPrintInfill(0.2);
  backend.setPrintShell(1e-3);
  EXPECT_NEAR(backend.GetResult()["mass"].toDouble(), 0.00992, 1e-12);
  EXPECT_NEAR(backend.GetResult()["printedMass"].toDouble(), 0.0043648, 1e-12);
  // Not valid
  backend.setPrintInfill(1.5);
  EXPECT_FALSE(backend.GetResult().contains("printedMass"));
  backend.setPrintInfill(0.2);
  backend.setPrintShell(0);
  EXPECT_FALSE(backend.GetResult().contains("printedMass"));
  backend.setPrintShell(1e-3);

  Select(backend, "Square bar", "Steel", "A36");
  EXPECT_FALSE(backend.IsPrintable());
  EXPECT_FALSE(backend.GetResult().contains("printedMass"));
  backend.SetMaterialIndex(backend.GetMaterials().indexOf("Custom density"));
  backend.setDensity(1240);
  backend.setDimension(0, 0.02);
  backend.setDimension(1, 0.02);
  EXPECT_TRUE(backend.GetResult().contains("mass"));
  EXPECT_FALSE(backend.IsPrintable());
  EXPECT_FALSE(backend.GetResult().contains("printedMass"));
  backend.reset();
  EXPECT_TRUE(std::isnan(backend.GetPrintInfill()));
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

TEST(MeshTest, ShowsRoundFacesInTheWireframe) {
  Backend backend;
  const auto select = [&backend](const char* shape) {
    backend.SetShapeIndex(backend.GetShapes().indexOf(shape));
    EnterExamples(backend);
    return backend.GetMesh();
  };
  // The edges of a bar are complete, but a cylinder has none along its length
  const auto bar = select("Square bar");
  EXPECT_EQ(bar->wireframe, bar->edges);
  const auto cylinder = select("Cylinder");
  const auto lines = (cylinder->wireframe.size() - cylinder->edges.size()) / 12;
  EXPECT_GE(lines, 12);
  EXPECT_LE(lines, 24);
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
