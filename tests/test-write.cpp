#include <fstream>
#include <limits>
#include <sstream>
#include <vector>

#include "npy.hpp"

#define CATCH_CONFIG_MAIN
#include "catch2/catch.hpp"

TEST_CASE("Write NumPy interoperability fixtures", "[write]") {
  const std::vector<double> data1{1, 2, 3, 4, 5, 6};
  const std::vector<unsigned long> leshape11{2, 3};
  const std::vector<unsigned long> leshape12{6};

  const npy::npy_data<double> data11{data1, leshape11, false};
  write_npy("data/out11.npy", data11);

  const npy::npy_data<double> data12{data1, leshape12, false};
  write_npy("data/out12.npy", data12);

  const npy::npy_data_ptr<double> data11_ptr{data1.data(), leshape11, false};
  write_npy("data/out11_ptr.npy", data11_ptr);

  const std::vector<double> data2{7};
  const std::vector<unsigned long> leshape21{1, 1, 1};
  const std::vector<unsigned long> leshape22{};

  const npy::npy_data<double> data21{data2, leshape21, false};
  write_npy("data/out21.npy", data21);
  const npy::npy_data<double> data22{data2, leshape22, false};
  write_npy("data/out22.npy", data22);

  const std::vector<double> data3{};
  const std::vector<unsigned long> leshape31{4, 0};

  const npy::npy_data<double> data31{data3, leshape31, false};
  write_npy("data/out31.npy", data31);

  write_npy("data/fortran.npy", npy::npy_data<double>{data1, leshape11, true});
}

TEST_CASE("Reject insufficient source data before writing", "[write]") {
  const npy::npy_data<double> input{{1}, {2}, false};
  std::ostringstream out;
  REQUIRE_THROWS_WITH(npy::write_npy(out, input), "source vector too small");
  REQUIRE(out.str().empty());

  const std::string filename = "data/existing.npy";
  std::ofstream(filename, std::ios::binary) << "original";
  REQUIRE_THROWS_WITH(npy::write_npy(filename, input), "source vector too small");
  std::ifstream saved(filename, std::ios::binary);
  std::string contents;
  std::getline(saved, contents);
  REQUIRE(contents == "original");
}

TEST_CASE("Report a failed output stream", "[write]") {
  std::ostringstream out;
  out.setstate(std::ios::badbit);
  REQUIRE_THROWS_WITH(npy::write_npy(out, npy::npy_data<double>{{}, {0}, false}),
                      "io error: failed to write npy array");
}

#if defined(__linux__)
TEST_CASE("Report a file write failure even when the payload fits in the stream buffer", "[write]") {
  if (std::ifstream("/dev/full").is_open()) {
    const npy::npy_data<double> scalar{{1}, {}, false};
    REQUIRE_THROWS_AS(npy::write_npy("/dev/full", scalar), std::runtime_error);
  }
}
#endif

TEST_CASE("Match plain char dtype to the compiler's signedness", "[write]") {
  std::ostringstream out;
  npy::write_npy(out, npy::npy_data<char>{{'A'}, {1}, false});
  std::istringstream in(out.str());
  const auto header = npy::parse_header(npy::read_header(in));
  REQUIRE(header.dtype.kind == (std::numeric_limits<char>::is_signed ? 'i' : 'u'));
}
