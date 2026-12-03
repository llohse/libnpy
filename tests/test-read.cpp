#include <algorithm>
#include <array>
#include <complex>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

#include "npy.hpp"

#define CATCH_CONFIG_MAIN
#include "catch2/catch.hpp"

npy::dtype_t float_dtype_from_other_tu();

enum class SensorCode : std::uint16_t { ok = 0, missing = 1 };

template <>
struct npy::dtype_traits<SensorCode> {
  static constexpr npy::dtype_t descriptor() { return {npy::host_endian_char, 'u', 2}; }
};

enum class MisdeclaredCode : std::uint16_t {};

template <>
struct npy::dtype_traits<MisdeclaredCode> {
  static constexpr npy::dtype_t descriptor() { return {npy::host_endian_char, 'u', 4}; }
};

const npy::shape_t expect_shape{2, 3};
const npy::shape_t expect_shape_t{3, 2};
const std::vector<int> expect_data_int{1, 2, 3, 4, 5, 6};
const std::vector<bool> expect_data_bool{false, true, false, true, false, true};
const int expect_scalar = 42;

template <typename Scalar>
std::vector<Scalar> cast_data(const std::vector<int> &input) {
  std::vector<Scalar> output;
  output.resize(input.size());
  std::transform(input.cbegin(), input.cend(), output.begin(), [](int i) { return static_cast<Scalar>(i); });
  return output;
}

TEST_CASE("Load single precision data", "[read]") {
  auto d = npy::read_npy<float>("data/matrix_f4.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<float>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<float>("data/matrix_f4_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<float>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load double precision data", "[read]") {
  auto d = npy::read_npy<double>("data/matrix_f8.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<double>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<double>("data/matrix_f8_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<double>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load single precision complex data", "[read]") {
  auto d = npy::read_npy<std::complex<float>>("data/matrix_c8.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<std::complex<float>>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<std::complex<float>>("data/matrix_c8_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<std::complex<float>>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load double precision complex data", "[read]") {
  auto d = npy::read_npy<std::complex<double>>("data/matrix_c16.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<std::complex<double>>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<std::complex<double>>("data/matrix_c16_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<std::complex<double>>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load the native plain char dtype", "[read]") {
  const auto path = std::numeric_limits<char>::is_signed ? "data/matrix_i1.npy" : "data/matrix_u1.npy";
  const auto array = npy::read_npy<char>(path);
  REQUIRE(array.data == cast_data<char>(expect_data_int));
}

TEST_CASE("Load int8 data", "[read]") {
  auto d = npy::read_npy<signed char>("data/matrix_i1.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<signed char>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<signed char>("data/matrix_i1_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<signed char>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load int16 data", "[read]") {
  auto d = npy::read_npy<signed short>("data/matrix_i2.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<signed short>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<signed short>("data/matrix_i2_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<signed short>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load int32 data", "[read]") {
  auto d = npy::read_npy<signed int>("data/matrix_i4.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<signed int>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<signed int>("data/matrix_i4_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<signed int>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load int64 data", "[read]") {
  auto d = npy::read_npy<std::int64_t>("data/matrix_i8.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<std::int64_t>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<std::int64_t>("data/matrix_i8_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<std::int64_t>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load uint8 data", "[read]") {
  auto d = npy::read_npy<unsigned char>("data/matrix_u1.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<unsigned char>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<unsigned char>("data/matrix_u1_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<unsigned char>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load uint16 data", "[read]") {
  auto d = npy::read_npy<unsigned short>("data/matrix_u2.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<unsigned short>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<unsigned short>("data/matrix_u2_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<unsigned short>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load uint32 data", "[read]") {
  auto d = npy::read_npy<unsigned int>("data/matrix_u4.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<unsigned int>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<unsigned int>("data/matrix_u4_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<unsigned int>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

TEST_CASE("Load uint64 data", "[read]") {
  auto d = npy::read_npy<std::uint64_t>("data/matrix_u8.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == cast_data<std::uint64_t>(expect_data_int));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<std::uint64_t>("data/matrix_u8_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(dt.data == cast_data<std::uint64_t>(expect_data_int));
  REQUIRE(dt.fortran_order == true);
}

/*
 * bool not supported
TEST_CASE( "Load bool data", "[read]" ) {
  auto d = npy::read_npy<bool>("data/bool.npy");

  REQUIRE(d.shape == expect_shape);
  REQUIRE(d.data == expect_data_bool);
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<bool>("data/bool_t.npy");

  REQUIRE(dt.shape == expect_shape_t);
  REQUIRE(d.data == expect_data_bool);
  REQUIRE(dt.fortran_order == true);
}
*/

TEST_CASE("Load _scalar_ single precision data", "[read]") {
  auto d = npy::read_npy<float>("data/scalar_f4.npy");

  REQUIRE(d.shape.size() == 0);
  REQUIRE(d.data.size() == 1);
  REQUIRE(d.data[0] == static_cast<float>(expect_scalar));
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<float>("data/scalar_f4_t.npy");

  REQUIRE(dt.shape.size() == 0);
  REQUIRE(dt.data.size() == 1);
  REQUIRE(dt.data[0] == static_cast<float>(expect_scalar));
  REQUIRE(dt.fortran_order == false);
}

TEST_CASE("Load _empty_ single precision data", "[read]") {
  auto d = npy::read_npy<float>("data/empty_f4.npy");

  REQUIRE(d.shape.size() == 2);
  REQUIRE(d.data.size() == 0);
  REQUIRE(d.fortran_order == false);

  auto dt = npy::read_npy<float>("data/empty_f4_t.npy");

  REQUIRE(dt.shape.size() == 2);
  REQUIRE(dt.data.size() == 0);
  REQUIRE(dt.fortran_order == false);
}

TEST_CASE("Load _empty_ single precision data with wrong data type", "[read]") {
  REQUIRE_THROWS_AS(npy::read_npy<float>("data/empty_i8.npy"), npy::argument_error);
}

TEST_CASE("Report an unsupported file byte-order marker for a matching element type", "[read]") {
  std::ostringstream out;
  npy::write_header(out, {{'|', 'i', 4}, false, {0}});
  std::istringstream in(out.str());
  REQUIRE_THROWS_MATCHES(npy::read_npy<std::int32_t>(in), npy::format_error,
                         Catch::Matchers::Message("unsupported byte-order marker in file dtype '|i4'"));
}

TEST_CASE("Read opposite-endian integers and floats", "[read]") {
  const std::string suffix = npy::detail::big_endian ? "_le.npy" : "_be.npy";
  const auto integers = "data/endian_i4" + suffix;
  std::vector<std::int32_t> expected;
  for (std::int32_t value = -256; value <= 256; ++value) expected.push_back(value);
  const std::vector<std::int16_t> expected_i2(expected.begin(), expected.end());
  REQUIRE(npy::read_npy<std::int16_t>("data/endian_i2" + suffix).data == expected_i2);
  REQUIRE(npy::read_npy<std::int32_t>(integers).data == expected);
  const npy::dtype_t file_dtype{npy::detail::big_endian ? '<' : '>', 'i', 4};
  REQUIRE_THROWS_WITH(npy::read_npy<float>(integers), "file dtype '" + file_dtype.str() +
                                                          "' is incompatible with requested dtype '" +
                                                          npy::dtype_for<float>().str() + "'");

  std::ifstream floating_point("data/endian_f8" + suffix, std::ios::binary);
  REQUIRE(npy::read_npy<double>(floating_point).data == std::vector<double>{1.5, -2.25});
}

TEST_CASE("Read opposite-endian complex data into an existing vector", "[read_into]") {
  const std::string filename = npy::detail::big_endian ? "data/endian_c8_le.npy" : "data/endian_c8_be.npy";
  std::vector<std::complex<float>> dst(3, {8, 9});
  npy::header_t header{};
  SECTION("Filename") { header = npy::read_npy_into(filename, dst); }
  SECTION("Stream") {
    std::ifstream in(filename, std::ios::binary);
    header = npy::read_npy_into(in, dst);
  }

  REQUIRE(header.dtype.byteorder == (npy::detail::big_endian ? '<' : '>'));
  REQUIRE(header.shape == npy::shape_t{2});
  REQUIRE(dst == std::vector<std::complex<float>>{{1.5f, -2.25f}, {-3.5f, 4.25f}, {8, 9}});
}

TEMPLATE_TEST_CASE("Read opposite-endian extended precision", "[read][read_into]", long double,
                   std::complex<long double>) {
  const std::vector<TestType> expected{TestType{1.0L + std::numeric_limits<long double>::epsilon()}, TestType{-2.25L}};
  auto dtype = npy::dtype_for<TestType>();
  dtype.byteorder = npy::detail::big_endian ? '<' : '>';
  std::ostringstream out;
  npy::write_header(out, {dtype, false, {2}});
  std::array<char, 2 * sizeof(TestType)> payload;
  std::memcpy(payload.data(), expected.data(), payload.size());
  for (std::size_t offset = 0; offset < payload.size(); offset += sizeof(long double)) {
    std::reverse(payload.begin() + offset, payload.begin() + offset + sizeof(long double));
  }
  out.write(payload.data(), payload.size());

  std::istringstream in(out.str());
  REQUIRE(npy::read_npy<TestType>(in).data == expected);

  std::istringstream into(out.str());
  std::vector<TestType> dst(3, TestType{42.0L});
  REQUIRE(npy::read_npy_into(into, dst).dtype.byteorder == dtype.byteorder);
  REQUIRE(dst == std::vector<TestType>{expected[0], expected[1], TestType{42.0L}});
}

TEST_CASE("Read a file into an oversized vector", "[read_into]") {
  std::vector<float> dst(8, -1);
  const auto *storage = dst.data();
  const auto header = npy::read_npy_into("data/matrix_f4_t.npy", dst);

  REQUIRE(header.shape == expect_shape_t);
  REQUIRE(header.fortran_order);
  REQUIRE(header.dtype.tie() == npy::dtype_for<float>().tie());
  REQUIRE(dst.data() == storage);
  REQUIRE(dst == std::vector<float>{1, 2, 3, 4, 5, 6, -1, -1});
}

TEST_CASE("Read a scalar from a stream into an exact-size vector", "[read_into]") {
  std::ifstream in("data/scalar_f4.npy", std::ios::binary);
  std::vector<float> dst(1);
  const auto header = npy::read_npy_into(in, dst);

  REQUIRE(header.shape.empty());
  REQUIRE_FALSE(header.fortran_order);
  REQUIRE(dst.front() == expect_scalar);
}

TEST_CASE("Read a zero-element array into an empty vector", "[read_into]") {
  std::vector<float> dst;
  const auto header = npy::read_npy_into("data/empty_f4.npy", dst);

  REQUIRE(header.shape == npy::shape_t{2, 0});
  REQUIRE(dst.empty());
}

TEST_CASE("A zero dimension makes the shape empty even after large dimensions", "[read]") {
  const auto limit = std::numeric_limits<npy::ndarray_len_t>::max();
  REQUIRE(npy::comp_size({limit, 2, 0}) == 0);
  REQUIRE_THROWS_WITH(npy::comp_size({limit, 2}), "shape element count overflows size_t");
}

TEST_CASE("Shape dimensions and element counts can exceed 32 bits", "[read]") {
  constexpr std::uintmax_t large = std::uintmax_t{1} << 32;
  const auto limit = static_cast<std::uintmax_t>(std::numeric_limits<npy::ndarray_len_t>::max());
  if (limit < large) {
    SUCCEED("This platform has a narrower array size type");
    return;
  }

  const auto header = npy::parse_header("{'descr': '|u1', 'fortran_order': False, 'shape': (4294967296, 0)}\n");
  REQUIRE(header.shape == npy::shape_t{static_cast<npy::ndarray_len_t>(large), 0});
  REQUIRE(static_cast<std::uintmax_t>(npy::comp_size({65536, 65536})) == large);
}

TEST_CASE("Reject an unsuitable vector before writing", "[read_into]") {
  std::vector<float> dst(5, -1);

  SECTION("Reserved storage does not increase the writable size") {
    dst.reserve(6);
    REQUIRE_THROWS_AS(npy::read_npy_into("data/matrix_f4.npy", dst), npy::argument_error);
  }
  SECTION("A different dtype is rejected even when there is enough space") {
    REQUIRE_THROWS_AS(npy::read_npy_into("data/scalar_f8.npy", dst), npy::argument_error);
  }
  REQUIRE(dst == std::vector<float>(5, -1));
}

TEST_CASE("Report a truncated array payload", "[read][read_into]") {
  std::ostringstream out;
  npy::write_npy(out, npy::npy_data<float>{{1, 2}, {2}, false});
  auto bytes = out.str();
  bytes.pop_back();

  std::istringstream in(bytes);
  SECTION("read_npy") { REQUIRE_THROWS_AS(npy::read_npy<float>(in), std::ios_base::failure); }
  SECTION("read_npy_into") {
    std::vector<float> dst(2);
    REQUIRE_THROWS_AS(npy::read_npy_into(in, dst), std::ios_base::failure);
  }
  SECTION("read_npy from a file") {
    const std::string filename = "data/truncated-payload.npy";
    std::ofstream(filename, std::ios::binary) << bytes;
    REQUIRE_THROWS_AS(npy::read_npy<float>(filename), std::ios_base::failure);
  }
}

TEST_CASE("Propagate exceptions from a caller-owned input stream", "[read]") {
  struct read_failure : std::ios_base::failure {
    using std::ios_base::failure::failure;
  };
  struct failing_buffer : std::streambuf {
    int_type underflow() override { throw read_failure("input stream failed"); }
  } buffer;

  std::istream in(&buffer);
  in.exceptions(std::ios::badbit);
  REQUIRE_THROWS_AS(npy::read_npy<float>(in), read_failure);
}

TEST_CASE("Load a NumPy v2.0 array", "[read]") {
  std::ifstream in("data/matrix_f4_v2.npy", std::ios::binary);
  REQUIRE(npy::detail::read_magic(in) == npy::detail::version_t{2, 0});
  in.seekg(0);

  const auto array = npy::read_npy<float>(in);
  REQUIRE(array.shape == expect_shape);
  REQUIRE(array.data == cast_data<float>(expect_data_int));
  REQUIRE_FALSE(array.fortran_order);
}

TEST_CASE("Reject incomplete NPY headers", "[read]") {
  for (const char major : {char{1}, char{2}}) {
    CAPTURE(major);
    std::ostringstream prefix;
    npy::detail::write_magic(prefix, {major, 0});
    const std::size_t width = major == 1 ? 2 : 4;
    std::string length(width, '\0');

    std::istringstream partial_length(prefix.str() + length.substr(1));
    REQUIRE_THROWS_AS(npy::read_header(partial_length), std::ios_base::failure);

    std::istringstream empty_header(prefix.str() + length);
    REQUIRE_THROWS_WITH(npy::read_header(empty_header), "empty .npy header");

    length.front() = 2;
    std::istringstream partial_header(prefix.str() + length + "{");
    REQUIRE_THROWS_AS(npy::read_header(partial_header), std::ios_base::failure);
  }
}

TEST_CASE("Reject empty header fields", "[read]") {
  REQUIRE_THROWS_AS(npy::parse_header(""), npy::format_error);
  REQUIRE_THROWS_AS(npy::parse_header(" \n"), npy::format_error);
  REQUIRE_THROWS_AS(npy::pyparse::parse_str(""), npy::format_error);
  REQUIRE_THROWS_AS(npy::pyparse::parse_tuple(" "), npy::format_error);
}

TEST_CASE("Parse complete nonnegative shape dimensions", "[read]") {
  const std::string prefix = "{'descr': '|u1', 'fortran_order': False, 'shape': ";
  for (const std::string token : {"2x", "1.5", "-1"}) {
    CAPTURE(token);
    REQUIRE_THROWS_WITH(npy::parse_header(prefix + "(" + token + ",)}\n"), "invalid shape dimension");
  }
  REQUIRE(npy::parse_header(prefix + "( +2 , 0)}\n").shape == npy::shape_t{2, 0});
}

TEST_CASE("Accept spaces inside empty and singleton shape tuples", "[read]") {
  const std::string prefix = "{'descr': '|u1', 'fortran_order': False, 'shape': ";
  REQUIRE(npy::parse_header(prefix + "(2, )}\n").shape == npy::shape_t{2});
  REQUIRE(npy::parse_header(prefix + "( )}\n").shape.empty());
}

TEST_CASE("Reject shape dimensions outside NumPy's size limit", "[read]") {
  const auto limit = std::numeric_limits<npy::ndarray_len_t>::max() / 2;
  const auto dimension = std::to_string(limit);
  const std::string prefix = "{'descr': '|u1', 'fortran_order': False, 'shape': (";
  REQUIRE(npy::parse_header(prefix + dimension + ", 0)}\n").shape == npy::shape_t{limit, 0});
  REQUIRE_THROWS_AS(npy::parse_header(prefix + std::to_string(limit + 1) + ", 0)}\n"), npy::format_error);
  REQUIRE_THROWS_AS(npy::parse_header(prefix + dimension + "0,)}\n"), npy::format_error);
}

TEST_CASE("Reject a NumPy layout above the size limit even with a zero dimension", "[read]") {
  const auto limit = std::to_string(std::numeric_limits<npy::ndarray_len_t>::max() / 2);
  const std::string double_header = "{'descr': '<f8', 'fortran_order': False, 'shape': (0, " + limit + ")}\n";
  const std::string byte_header = "{'descr': '|u1', 'fortran_order': False, 'shape': (0, " + limit + ", 2)}\n";
  REQUIRE_THROWS_WITH(npy::parse_header(double_header), "array layout exceeds NumPy's size limit");
  REQUIRE_THROWS_WITH(npy::parse_header(byte_header), "array layout exceeds NumPy's size limit");
}

TEST_CASE("Reject dtype item sizes that do not fit", "[read]") {
  const auto limit = std::numeric_limits<unsigned int>::max();
  const auto descriptor = "|u" + std::to_string(limit);
  REQUIRE(npy::parse_descr(descriptor).itemsize == limit);
  REQUIRE_THROWS_AS(npy::parse_descr(descriptor + "0"), npy::format_error);
  const auto overflow = "|u" + std::to_string(std::numeric_limits<unsigned long>::max()) + "0";
  REQUIRE_THROWS_AS(npy::parse_descr(overflow), npy::format_error);
}

TEST_CASE("Reject an unsupported C++ type in dtype_for", "[dtype]") {
  REQUIRE_THROWS_AS(npy::dtype_for<bool>(), npy::argument_error);
}

TEST_CASE("Reject a custom dtype with the wrong item size", "[dtype]") {
  REQUIRE_THROWS_WITH(npy::dtype_for<MisdeclaredCode>(), "dtype item size does not match the C++ type");
}

TEST_CASE("Look up a dtype across translation units", "[dtype]") {
  constexpr auto dtype = npy::dtype_for<float>();
  REQUIRE(float_dtype_from_other_tu().tie() == dtype.tie());
}

TEST_CASE("Read and write an array with a custom scalar dtype", "[dtype]") {
  const npy::npy_data<SensorCode> source{{SensorCode::ok, SensorCode::missing}, {2}, false};
  std::ostringstream out;
  npy::write_npy(out, source);

  std::istringstream input(out.str());
  REQUIRE(npy::read_npy<SensorCode>(input).data == source.data);

  std::istringstream input_into(out.str());
  std::vector<SensorCode> dst(2);
  const auto header = npy::read_npy_into(input_into, dst);
  REQUIRE(header.dtype.tie() == npy::dtype_for<std::uint16_t>().tie());
  REQUIRE(dst == source.data);
}

TEST_CASE("Dtype descriptors use ungrouped decimal digits", "[dtype]") {
  struct grouped_digits : std::numpunct<char> {
    char do_thousands_sep() const override { return ','; }
    std::string do_grouping() const override { return "\1"; }
  };

  struct restore_global_locale {
    const std::locale original = std::locale();
    ~restore_global_locale() { std::locale::global(original); }
  } restore_locale;
  std::locale::global(std::locale(std::locale::classic(), new grouped_digits));

  const npy::dtype_t dtype{'<', 'f', 16};
  REQUIRE(dtype.str() == "<f16");
}
