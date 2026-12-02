#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "npy.hpp"

#define CATCH_CONFIG_MAIN
#include "catch2/catch.hpp"

TEST_CASE("Stream field width does not affect NPY output", "[write]") {
  const npy::npy_data<double> scalar{{1}, {}, false};
  std::ostringstream expected;
  write_npy(expected, scalar);

  std::ostringstream out;
  out.width(120);
  out.fill('#');
  write_npy(out, scalar);
  REQUIRE(out.str() == expected.str());
}

#ifdef __linux__
TEST_CASE("Report a buffered file write failure", "[write]") {
  const npy::npy_data<double> scalar{{1}, {}, false};
  const npy::npy_data_ptr<double> ptr{scalar.data.data(), {}, false};
  REQUIRE_THROWS_AS(write_npy("/dev/full", scalar), std::ios_base::failure);
  REQUIRE_THROWS_AS(write_npy("/dev/full", ptr), std::ios_base::failure);
}
#endif

TEST_CASE("Write NPY fixtures", "[write]") {
  const std::vector<double> data1{1, 2, 3, 4, 5, 6};
  const npy::shape_t leshape11{2, 3};
  const npy::shape_t leshape12{6};

  const npy::npy_data<double> data11{data1, leshape11, false};
  write_npy("data/out11.npy", data11);

  const npy::npy_data<double> fortran_matrix{data1, leshape11, true};
  write_npy("data/out_fortran.npy", fortran_matrix);

  const npy::npy_data<double> data12{data1, leshape12, false};
  write_npy("data/out12.npy", data12);

  const npy::npy_data_ptr<double> data11_ptr{data1.data(), leshape11, false};
  write_npy("data/out11_ptr.npy", data11_ptr);

  const std::vector<double> data2{7};
  const npy::shape_t leshape21{1, 1, 1};
  const npy::shape_t leshape22{};

  const npy::npy_data<double> data21{data2, leshape21, false};
  write_npy("data/out21.npy", data21);
  const npy::npy_data<double> data22{data2, leshape22, false};
  write_npy("data/out22.npy", data22);

  const std::vector<double> data3{};
  const npy::shape_t leshape31{4, 0};

  const npy::npy_data<double> data31{data3, leshape31, false};
  write_npy("data/out31.npy", data31);
}

TEST_CASE("Reject an undersized source vector", "[write]") {
  const npy::npy_data<double> short_source{{1}, {2}, false};

  SECTION("Stream stays empty") {
    std::ostringstream out;
    REQUIRE_THROWS_WITH(write_npy(out, short_source), "source vector too small");
    REQUIRE(out.str().empty());
  }

  SECTION("Existing file keeps its contents") {
    const std::string filename = "data/existing.npy";
    std::ofstream(filename, std::ios::binary) << "original";
    REQUIRE_THROWS_WITH(write_npy(filename, short_source), "source vector too small");

    std::ifstream file(filename, std::ios::binary);
    std::ostringstream contents;
    contents << file.rdbuf();
    REQUIRE(contents.str() == "original");
  }
}

TEST_CASE("Reject payloads too large for a stream write", "[write]") {
  const auto max_bytes = static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max());
  const auto count = max_bytes / sizeof(double) + 1;
  if (count > std::numeric_limits<npy::ndarray_len_t>::max()) {
    SUCCEED("The shape type cannot represent a double array that large");
    return;
  }

  const double value = 1;
  const npy::npy_data_ptr<double> data{&value, {static_cast<npy::ndarray_len_t>(count)}, false};
  std::ostringstream out;
  REQUIRE_THROWS_WITH(write_npy(out, data), "array byte count exceeds std::streamsize range");
  REQUIRE(out.str().empty());
}

TEST_CASE("An overflowing pointer shape leaves the destination file intact", "[write]") {
  const double value = 1;
  const npy::npy_data_ptr<double> data{&value, {std::numeric_limits<npy::ndarray_len_t>::max(), 2}, false};
  const std::string filename = "data/overflowing-shape.npy";
  std::ofstream(filename, std::ios::binary) << "original";
  REQUIRE_THROWS_WITH(write_npy(filename, data), "shape element count overflows size_t");

  std::ifstream file(filename, std::ios::binary);
  std::ostringstream contents;
  contents << file.rdbuf();
  REQUIRE(contents.str() == "original");
}

TEST_CASE("Reject empty shapes outside NumPy's size limits before writing", "[write]") {
  const auto limit = std::numeric_limits<npy::ndarray_len_t>::max() / 2;

  SECTION("Oversized dimension leaves the stream empty") {
    const npy::npy_data<unsigned char> array{{}, {limit + 1, 0}, false};
    std::ostringstream out;
    REQUIRE_THROWS_AS(write_npy(out, array), npy::argument_error);
    REQUIRE(out.str().empty());
  }

  SECTION("Oversized layout leaves the file intact") {
    const npy::npy_data_ptr<double> array{nullptr, {0, limit}, false};
    const std::string filename = "data/oversized-layout.npy";
    std::ofstream(filename, std::ios::binary) << "original";
    REQUIRE_THROWS_WITH(write_npy(filename, array), "array layout exceeds NumPy's size limit");

    std::ifstream file(filename, std::ios::binary);
    std::ostringstream contents;
    contents << file.rdbuf();
    REQUIRE(contents.str() == "original");
  }
}

TEST_CASE("A null source pointer is valid only for an empty array", "[write]") {
  const npy::npy_data_ptr<double> scalar{};
  std::ostringstream out;
  REQUIRE_THROWS_WITH(write_npy(out, scalar), "null source buffer for a nonempty array");
  REQUIRE(out.str().empty());

  const std::string filename = "data/null-source.npy";
  std::ofstream(filename, std::ios::binary) << "original";
  REQUIRE_THROWS_WITH(write_npy(filename, scalar), "null source buffer for a nonempty array");
  std::ifstream file(filename, std::ios::binary);
  std::ostringstream contents;
  contents << file.rdbuf();
  REQUIRE(contents.str() == "original");

  write_npy(out, npy::npy_data_ptr<double>{nullptr, {0}, false});
  std::istringstream in(out.str());
  REQUIRE(npy::read_npy<double>(in).shape == npy::shape_t{0});
}
