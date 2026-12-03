/*
   Copyright 2017-2023 Leon Merten Lohse

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
   SOFTWARE.
*/

#ifndef NPY_HPP_
#define NPY_HPP_

#include <algorithm>
#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <ios>
#include <iostream>
#include <iterator>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace npy {

/// @brief Base class for libnpy validation errors.
struct error : std::runtime_error {
  using std::runtime_error::runtime_error;
};

/// @brief Invalid or unsupported input in an NPY file or header.
struct format_error : error {
  using error::error;
};

/// @brief Invalid or unsupported data or options supplied by the caller.
struct argument_error : error {
  using error::error;
};

namespace detail {

/* Compile-time test for byte order.
   If your compiler does not define these per default, you may want to define
   one of these constants manually.
   Defaults to little endian order. */
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__)
const bool big_endian = __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__;
#elif defined(__BYTE_ORDER) && __BYTE_ORDER == __BIG_ENDIAN || defined(__BIG_ENDIAN__) || defined(__ARMEB__) || \
    defined(__THUMBEB__) || defined(__AARCH64EB__) || defined(_MIBSEB) || defined(__MIBSEB) || defined(__MIBSEB__)
const bool big_endian = true;
#else
const bool big_endian = false;
#endif

}  // namespace detail

const char little_endian_char = '<';
const char big_endian_char = '>';
const char no_endian_char = '|';

constexpr char host_endian_char = (detail::big_endian ? big_endian_char : little_endian_char);

/* npy array length */
using ndarray_len_t = std::size_t;
using shape_t = std::vector<ndarray_len_t>;

struct dtype_t {
  char byteorder;
  char kind;
  unsigned int itemsize;

  /// @brief Format the dtype as an `.npy` descriptor string.
  inline std::string str() const {
    std::ostringstream ss;
    ss.imbue(std::locale::classic());
    ss << byteorder << kind << itemsize;
    return ss.str();
  }

  /// @brief Return the byte order, kind, and item size as a tuple for comparisons.
  inline std::tuple<const char, const char, const unsigned int> tie() const {
    return std::tie(byteorder, kind, itemsize);
  }
};

struct header_t {
  dtype_t dtype;
  bool fortran_order;
  shape_t shape;
};

namespace detail {

const std::size_t magic_string_length = 6;
const std::array<char, magic_string_length> magic_string = {'\x93', 'N', 'U', 'M', 'P', 'Y'};
using version_t = std::pair<char, char>;

inline void write_magic(std::ostream &ostream, version_t version) {
  ostream.write(magic_string.data(), magic_string_length);
  ostream.put(version.first);
  ostream.put(version.second);
}

inline version_t read_magic(std::istream &istream) {
  std::array<char, magic_string_length + 2> buf{};
  istream.read(buf.data(), sizeof(buf));

  if (!istream) {
    throw std::ios_base::failure("could not read .npy magic bytes and version");
  }

  if (!std::equal(magic_string.begin(), magic_string.end(), buf.begin()))
    throw format_error("invalid .npy magic bytes");

  version_t version;
  version.first = buf[magic_string_length];
  version.second = buf[magic_string_length + 1];

  return version;
}

}  // namespace detail

/// @brief Specialize for a custom scalar whose object representation matches a NumPy dtype.
/// @note Provide a static descriptor() function returning a native-byte-order dtype_t.
/// @note Unary `&` must return the actual address of a custom scalar.
template <typename T>
struct dtype_traits {
  static dtype_t descriptor() { throw argument_error("unsupported C++ type for npy dtype"); }
};

template <>
struct dtype_traits<float> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'f', sizeof(float)}; }
};
template <>
struct dtype_traits<double> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'f', sizeof(double)}; }
};
template <>
struct dtype_traits<long double> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'f', sizeof(long double)}; }
};

template <>
struct dtype_traits<char> {
  static constexpr dtype_t descriptor() {
    return {no_endian_char, std::numeric_limits<char>::is_signed ? 'i' : 'u', sizeof(char)};
  }
};
template <>
struct dtype_traits<signed char> {
  static constexpr dtype_t descriptor() { return {no_endian_char, 'i', sizeof(signed char)}; }
};
template <>
struct dtype_traits<unsigned char> {
  static constexpr dtype_t descriptor() { return {no_endian_char, 'u', sizeof(unsigned char)}; }
};

template <>
struct dtype_traits<short> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'i', sizeof(short)}; }
};
template <>
struct dtype_traits<unsigned short> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'u', sizeof(unsigned short)}; }
};
template <>
struct dtype_traits<int> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'i', sizeof(int)}; }
};
template <>
struct dtype_traits<unsigned int> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'u', sizeof(unsigned int)}; }
};
template <>
struct dtype_traits<long> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'i', sizeof(long)}; }
};
template <>
struct dtype_traits<unsigned long> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'u', sizeof(unsigned long)}; }
};
template <>
struct dtype_traits<long long> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'i', sizeof(long long)}; }
};
template <>
struct dtype_traits<unsigned long long> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'u', sizeof(unsigned long long)}; }
};

template <>
struct dtype_traits<std::complex<float>> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'c', sizeof(std::complex<float>)}; }
};
template <>
struct dtype_traits<std::complex<double>> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'c', sizeof(std::complex<double>)}; }
};
template <>
struct dtype_traits<std::complex<long double>> {
  static constexpr dtype_t descriptor() { return {host_endian_char, 'c', sizeof(std::complex<long double>)}; }
};

/// @brief Return the native `.npy` dtype for a C++ scalar type.
/// @throws argument_error If the type or its descriptor is unsupported.
template <typename T>
constexpr dtype_t dtype_for() {
  using Scalar = std::remove_cv_t<T>;
  const auto dtype = dtype_traits<Scalar>::descriptor();
  if (dtype.itemsize != sizeof(Scalar)) throw argument_error("dtype item size does not match the C++ type");
  if (dtype.byteorder != host_endian_char && (dtype.byteorder != no_endian_char || dtype.itemsize != 1)) {
    throw argument_error("dtype must use native byte order");
  }
  if (dtype.kind == 'c') {
    if (!std::is_same<Scalar, std::complex<float>>::value && !std::is_same<Scalar, std::complex<double>>::value &&
        !std::is_same<Scalar, std::complex<long double>>::value) {
      throw argument_error("complex dtype requires a supported std::complex type");
    }
  } else {
    if (dtype.kind != 'f' && dtype.kind != 'i' && dtype.kind != 'u') throw argument_error("unsupported dtype kind");
    if (!std::is_trivially_copyable<Scalar>::value)
      throw argument_error("dtype requires a trivially copyable C++ type");
  }
  return dtype;
}

namespace detail {

constexpr std::array<char, 3> endian_chars = {little_endian_char, big_endian_char, no_endian_char};
constexpr std::array<char, 4> numtype_chars = {'f', 'i', 'u', 'c'};

// helpers
inline bool is_digits(const std::string &str) {
  return !str.empty() && std::all_of(str.begin(), str.end(), [](char c) { return c >= '0' && c <= '9'; });
}

template <typename T, std::size_t N>
inline bool in_array(T val, const std::array<T, N> &arr) {
  return std::find(std::begin(arr), std::end(arr), val) != std::end(arr);
}

}  // namespace detail

/// @brief Parse a scalar dtype descriptor such as `<f8`.
inline dtype_t parse_descr(std::string typestring) {
  if (typestring.length() < 3) {
    throw format_error("dtype descriptor is too short");
  }

  char byteorder_c = typestring.at(0);
  char kind_c = typestring.at(1);
  std::string itemsize_s = typestring.substr(2);

  if (!detail::in_array(byteorder_c, detail::endian_chars)) {
    throw format_error("invalid dtype byte-order marker");
  }

  if (!detail::in_array(kind_c, detail::numtype_chars)) {
    throw format_error("unsupported dtype kind");
  }

  if (!detail::is_digits(itemsize_s)) {
    throw format_error("expected a decimal dtype item size");
  }
  unsigned long itemsize;
  try {
    itemsize = std::stoul(itemsize_s);
  } catch (const std::out_of_range &) {
    throw format_error("dtype itemsize out of range");
  }
  if (itemsize > std::numeric_limits<unsigned int>::max()) throw format_error("dtype itemsize out of range");

  return {byteorder_c, kind_c, static_cast<unsigned int>(itemsize)};
}

namespace pyparse {

/**
  Removes leading and trailing whitespaces
  */
inline std::string trim(const std::string &str) {
  const std::string whitespace = " \t";
  auto begin = str.find_first_not_of(whitespace);

  if (begin == std::string::npos) return "";

  auto end = str.find_last_not_of(whitespace);

  return str.substr(begin, end - begin + 1);
}

inline std::string get_value_from_map(const std::string &mapstr) {
  std::size_t sep_pos = mapstr.find_first_of(":");
  if (sep_pos == std::string::npos) return "";

  std::string tmp = mapstr.substr(sep_pos + 1);
  return trim(tmp);
}

/**
   Parses the string representation of a Python dict

   The keys need to be known and may not appear anywhere else in the data.
 */
inline std::unordered_map<std::string, std::string> parse_dict(std::string in, const std::vector<std::string> &keys) {
  std::unordered_map<std::string, std::string> map;

  if (keys.size() == 0) return map;

  in = trim(in);

  // unwrap dictionary
  if (in.size() >= 2 && in.front() == '{' && in.back() == '}')
    in = in.substr(1, in.length() - 2);
  else
    throw format_error("Not a Python dictionary.");

  std::vector<std::pair<std::size_t, std::string>> positions;

  for (const auto &key : keys) {
    const auto key_position = in.find("'" + key + "'");

    if (key_position == std::string::npos) throw format_error("Missing '" + key + "' key.");

    positions.emplace_back(key_position, key);
  }

  // sort by position in dict
  std::sort(positions.begin(), positions.end());

  for (std::size_t i = 0; i < positions.size(); ++i) {
    const auto begin = positions[i].first;
    const auto end = i + 1 < positions.size() ? positions[i + 1].first : in.size();
    const auto &key = positions[i].second;
    auto entry = trim(in.substr(begin, end - begin));
    if (!entry.empty() && entry.back() == ',') entry.pop_back();

    map[key] = get_value_from_map(entry);
  }

  return map;
}

/**
  Parses the string representation of a Python boolean
  */
inline bool parse_bool(const std::string &in) {
  if (in == "True") return true;
  if (in == "False") return false;

  throw format_error("expected Python True or False");
}

/**
  Parses the string representation of a Python str
  */
inline std::string parse_str(const std::string &in) {
  if (in.size() >= 2 && in.front() == '\'' && in.back() == '\'') return in.substr(1, in.length() - 2);

  throw format_error("expected a single-quoted Python string");
}

/**
  Parses the string representation of a Python tuple into a vector of its items
 */
inline std::vector<std::string> parse_tuple(std::string in) {
  std::vector<std::string> v;
  const char separator = ',';

  in = trim(in);

  if (in.size() >= 2 && in.front() == '(' && in.back() == ')')
    in = in.substr(1, in.length() - 2);
  else
    throw format_error("Invalid Python tuple.");

  std::istringstream iss(trim(in));

  for (std::string token; std::getline(iss, token, separator);) {
    v.push_back(token);
  }

  return v;
}

template <typename T>
inline std::string write_tuple(const std::vector<T> &v) {
  if (v.size() == 0) return "()";

  std::ostringstream ss;
  ss.imbue(std::locale::classic());

  if (v.size() == 1) {
    ss << "(" << v.front() << ",)";
  } else {
    const std::string delimiter = ", ";
    // v.size() > 1
    ss << "(";
    std::copy(v.begin(), v.end() - 1, std::ostream_iterator<T>(ss, delimiter.c_str()));
    ss << v.back();
    ss << ")";
  }

  return ss.str();
}

inline std::string write_boolean(bool b) {
  if (b)
    return "True";
  else
    return "False";
}

}  // namespace pyparse

namespace detail {

template <typename Error>
inline void validate_numpy_layout(const shape_t &shape, std::size_t itemsize) {
  // NumPy checks sizes using the signed counterpart of size_t.
  constexpr auto limit = std::numeric_limits<std::size_t>::max() / 2;
  auto layout_bytes = itemsize;
  if (layout_bytes > limit) throw Error("array layout exceeds NumPy's size limit");
  for (const auto dimension : shape) {
    if (dimension > limit) throw Error("shape dimension exceeds NumPy's size limit");
    // A zero dimension contributes a factor of one to NumPy's layout check.
    if (dimension == 0) continue;
    if (layout_bytes > limit / dimension) throw Error("array layout exceeds NumPy's size limit");
    layout_bytes *= dimension;
  }
}

}  // namespace detail

/// @brief Parse raw header text into the file dtype, shape, and storage order.
/// @param header Raw header text, including its final newline.
inline header_t parse_header(std::string header) {
  /*
     The first 6 bytes are a magic string: exactly "x93NUMPY".
     The next 1 byte is an unsigned byte: the major version number of the file
     format, e.g. x01. The next 1 byte is an unsigned byte: the minor version
     number of the file format, e.g. x00. Note: the version of the file format
     is not tied to the version of the numpy package. The next 2 bytes form a
     little-endian unsigned short int: the length of the header data HEADER_LEN.
     The next HEADER_LEN bytes form the header data describing the array's
     format. It is an ASCII string which contains a Python literal expression of
     a dictionary. It is terminated by a newline ('n') and padded with spaces
     ('x20') to make the total length of the magic string + 4 + HEADER_LEN be
     evenly divisible by 16 for alignment purposes. The dictionary contains
     three keys:

     "descr" : dtype.descr
     An object that can be passed as an argument to the numpy.dtype()
     constructor to create the array's dtype. "fortran_order" : bool Whether the
     array data is Fortran-contiguous or not. Since Fortran-contiguous arrays
     are a common form of non-C-contiguity, we allow them to be written directly
     to disk for efficiency. "shape" : tuple of int The shape of the array. For
     repeatability and readability, this dictionary is formatted using
     pprint.pformat() so the keys are in alphabetic order.
   */

  // remove trailing newline
  if (header.empty() || header.back() != '\n') throw format_error("expected a newline at the end of the .npy header");
  header.pop_back();

  // parse the dictionary
  std::vector<std::string> keys{"descr", "fortran_order", "shape"};
  auto dict_map = npy::pyparse::parse_dict(header, keys);

  if (dict_map.size() == 0) throw format_error("invalid dictionary in header");

  std::string descr_s = dict_map["descr"];
  std::string fortran_s = dict_map["fortran_order"];
  std::string shape_s = dict_map["shape"];

  std::string descr = npy::pyparse::parse_str(descr_s);
  dtype_t dtype = parse_descr(descr);

  // convert literal Python bool to C++ bool
  bool fortran_order = npy::pyparse::parse_bool(fortran_s);

  // parse the shape tuple
  auto shape_v = npy::pyparse::parse_tuple(shape_s);

  shape_t shape;
  for (const auto &item : shape_v) {
    auto token = pyparse::trim(item);
    if (!token.empty() && token.front() == '+') token.erase(0, 1);
    if (!detail::is_digits(token)) throw format_error("invalid shape dimension");
    unsigned long long dimension;
    try {
      dimension = std::stoull(token);
    } catch (const std::out_of_range &) {
      throw format_error("shape dimension out of range");
    }
    if (dimension > std::numeric_limits<ndarray_len_t>::max()) throw format_error("shape dimension out of range");
    shape.push_back(static_cast<ndarray_len_t>(dimension));
  }

  detail::validate_numpy_layout<format_error>(shape, dtype.itemsize);
  return {dtype, fortran_order, shape};
}

namespace detail {

inline std::string write_header_dict(const std::string &descr, bool fortran_order, const shape_t &shape) {
  std::string s_fortran_order = npy::pyparse::write_boolean(fortran_order);
  std::string shape_s = npy::pyparse::write_tuple(shape);

  return "{'descr': '" + descr + "', 'fortran_order': " + s_fortran_order + ", 'shape': " + shape_s + ", }";
}

}  // namespace detail

/// @brief Write the magic bytes, version, and header for a `.npy` array to a binary stream.
/// @note The caller writes the payload. Check the stream state or enable stream exceptions.
inline void write_header(std::ostream &out, const header_t &header) {
  detail::validate_numpy_layout<argument_error>(header.shape, header.dtype.itemsize);
  std::string header_dict = detail::write_header_dict(header.dtype.str(), header.fortran_order, header.shape);

  std::size_t length = detail::magic_string_length + 2 + 2 + header_dict.length() + 1;

  detail::version_t version{1, 0};
  if (length >= 255 * 255) {
    length = detail::magic_string_length + 2 + 4 + header_dict.length() + 1;
    version = {2, 0};
  }
  std::size_t padding_len = 16 - length % 16;
  std::string padding(padding_len, ' ');

  // write magic
  detail::write_magic(out, version);

  // write header length
  if (version == detail::version_t{1, 0}) {
    auto header_len = static_cast<std::uint16_t>(header_dict.length() + padding.length() + 1);

    std::array<std::uint8_t, 2> header_len_le16{static_cast<std::uint8_t>((header_len >> 0) & 0xff),
                                                static_cast<std::uint8_t>((header_len >> 8) & 0xff)};
    out.write(reinterpret_cast<char *>(header_len_le16.data()), 2);
  } else {
    auto header_len = static_cast<std::uint32_t>(header_dict.length() + padding.length() + 1);

    std::array<std::uint8_t, 4> header_len_le32{
        static_cast<std::uint8_t>((header_len >> 0) & 0xff), static_cast<std::uint8_t>((header_len >> 8) & 0xff),
        static_cast<std::uint8_t>((header_len >> 16) & 0xff), static_cast<std::uint8_t>((header_len >> 24) & 0xff)};
    out.write(reinterpret_cast<char *>(header_len_le32.data()), 4);
  }

  out.write(header_dict.data(), static_cast<std::streamsize>(header_dict.size()));
  out.write(padding.data(), static_cast<std::streamsize>(padding.size()));
  out.put('\n');
}

/// @brief Read the raw header text from a binary `.npy` stream.
/// @note On success, the stream is positioned at the payload.
inline std::string read_header(std::istream &istream) {
  // check magic bytes an version number
  detail::version_t version = detail::read_magic(istream);

  std::uint32_t header_length = 0;
  if (version == detail::version_t{1, 0}) {
    std::array<std::uint8_t, 2> header_len_le16{};
    if (!istream.read(reinterpret_cast<char *>(header_len_le16.data()), 2))
      throw std::ios_base::failure("incomplete .npy header length field");
    header_length = std::uint32_t{header_len_le16[0]} | (std::uint32_t{header_len_le16[1]} << 8);

    if ((detail::magic_string_length + 2 + 2 + header_length) % 16 != 0) {
      // TODO(llohse): display warning
    }
  } else if (version == detail::version_t{2, 0}) {
    std::array<std::uint8_t, 4> header_len_le32{};
    if (!istream.read(reinterpret_cast<char *>(header_len_le32.data()), 4))
      throw std::ios_base::failure("incomplete .npy header length field");

    header_length = std::uint32_t{header_len_le32[0]} | (std::uint32_t{header_len_le32[1]} << 8) |
                    (std::uint32_t{header_len_le32[2]} << 16) | (std::uint32_t{header_len_le32[3]} << 24);

    if ((detail::magic_string_length + 2 + 4 + header_length) % 16 != 0) {
      // TODO(llohse): display warning
    }
  } else {
    const unsigned int major = static_cast<unsigned char>(version.first);
    const unsigned int minor = static_cast<unsigned char>(version.second);
    std::ostringstream message;
    message.imbue(std::locale::classic());
    message << "unsupported .npy format version " << major << '.' << minor;
    throw format_error(message.str());
  }

  // Bound the attacker-controlled header_length before allocating: a crafted .npy can
  // declare header_length up to 4 GiB (v2 u32), forcing a huge allocation (DoS). The cap
  // is generous (well above any real header, which is at most a few hundred KB even for
  // large structured dtypes) so legitimate v1 and v2 files are unaffected; tune as needed.
  constexpr std::uint32_t max_header_length = std::uint32_t{16} * 1024 * 1024;
  if (header_length > max_header_length || header_length > std::numeric_limits<std::size_t>::max() ||
      header_length > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max())) {
    throw format_error("header length exceeds the supported limit");
  }

  if (header_length == 0) throw format_error("empty .npy header");
  std::string header(static_cast<std::size_t>(header_length), '\0');
  if (!istream.read(&header.front(), static_cast<std::streamsize>(header_length)))
    throw std::ios_base::failure("incomplete .npy header");

  return header;
}

/// @brief Return the number of array elements described by a shape.
/// @return The shape product, with one for an empty shape and zero for any zero dimension.
/// @throws argument_error If the shape product overflows.
inline ndarray_len_t comp_size(const shape_t &shape) {
  if (std::find(shape.begin(), shape.end(), ndarray_len_t{0}) != shape.end()) return 0;

  ndarray_len_t size = 1;
  for (ndarray_len_t i : shape) {
    // Reject overflow of the shape product (CWE-190): a wrapped product yields a
    // silent undersized buffer or a giant allocation downstream.
    if (size > std::numeric_limits<ndarray_len_t>::max() / i)
      throw argument_error("shape element count overflows size_t");
    size *= i;
  }

  return size;
}

template <typename Scalar>
struct npy_data {
  std::vector<Scalar> data = {};
  shape_t shape = {};
  bool fortran_order = false;
};

template <typename Scalar>
struct npy_data_ptr {
  const Scalar *data_ptr = nullptr;
  shape_t shape = {};
  bool fortran_order = false;
};

namespace detail {

template <typename Scalar>
inline void validate_read_dtype(const dtype_t &file_dtype) {
  const auto dtype = npy::dtype_for<Scalar>();
  // Matching a long double dtype also assumes the file and host use the same floating-point encoding.
  if (file_dtype.tie() == dtype.tie()) return;

  if (file_dtype.kind != dtype.kind || file_dtype.itemsize != dtype.itemsize) {
    throw argument_error("file dtype '" + file_dtype.str() + "' is incompatible with requested dtype '" + dtype.str() +
                         "'");
  }
  if (dtype.byteorder == no_endian_char ||
      (file_dtype.byteorder != little_endian_char && file_dtype.byteorder != big_endian_char)) {
    throw format_error("unsupported byte-order marker in file dtype '" + file_dtype.str() + "'");
  }
}

template <typename Scalar, typename Error = argument_error>
inline std::streamsize checked_payload_bytes(std::uintmax_t count) {
  const auto max_bytes = static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max());
  if (count > max_bytes / sizeof(Scalar)) {
    throw Error("array byte count exceeds std::streamsize range");
  }
  return static_cast<std::streamsize>(count * sizeof(Scalar));
}

inline std::uint16_t swap_byte_order(std::uint16_t word) {
  return static_cast<std::uint16_t>((word >> 8) | ((word & 0x00ffu) << 8));
}

inline std::uint32_t swap_byte_order(std::uint32_t word) {
  return ((word & 0x000000ffu) << 24) | ((word & 0x0000ff00u) << 8) | ((word & 0x00ff0000u) >> 8) | (word >> 24);
}

inline std::uint_least64_t swap_byte_order(std::uint_least64_t word) {
  return ((word & 0x00000000000000ffULL) << 56) | ((word & 0x000000000000ff00ULL) << 40) |
         ((word & 0x0000000000ff0000ULL) << 24) | ((word & 0x00000000ff000000ULL) << 8) |
         ((word & 0x000000ff00000000ULL) >> 8) | ((word & 0x0000ff0000000000ULL) >> 24) |
         ((word & 0x00ff000000000000ULL) >> 40) | (word >> 56);
}

template <typename Scalar, std::size_t N>
inline void copy_swapped_value(std::array<char, N> &buffer, std::size_t offset, Scalar &value) {
  using word_type = typename std::conditional<
      sizeof(Scalar) == 2, std::uint16_t,
      typename std::conditional<sizeof(Scalar) == 4, std::uint32_t, std::uint_least64_t>::type>::type;
  // The void* cast avoids GCC's -Wclass-memaccess warning for byte copies into trivially copyable classes.
  if (sizeof(word_type) == sizeof(Scalar) && sizeof(word_type) <= 8) {
    // Copy through an unsigned word to preserve the scalar's bits and allow native byte-swap instructions.
    word_type word;
    std::memcpy(&word, buffer.data() + offset, sizeof(word));
    word = detail::swap_byte_order(word);
    std::memcpy(static_cast<void *>(&value), &word, sizeof(word));
    return;
  }

  // Like NumPy, reverse the full component, including any padding in 12- or 16-byte long double values.
  std::reverse(buffer.begin() + offset, buffer.begin() + offset + sizeof(Scalar));
  std::memcpy(static_cast<void *>(&value), buffer.data() + offset, sizeof(Scalar));
}

template <typename Scalar, std::size_t N>
inline void copy_swapped_value(std::array<char, N> &buffer, std::size_t offset, std::complex<Scalar> &value) {
  Scalar real{};
  Scalar imag{};
  detail::copy_swapped_value(buffer, offset, real);
  detail::copy_swapped_value(buffer, offset + sizeof(Scalar), imag);
  value = {real, imag};
}

constexpr std::size_t opposite_endian_buffer_bytes = 1024;

template <typename Scalar, typename Allocator>
inline void read_array_payload(std::istream &in, const dtype_t &dtype, std::vector<Scalar, Allocator> &dst,
                               std::streamsize bytes) {
  if (bytes == 0) return;
  if (sizeof(Scalar) == 1 || dtype.byteorder == host_endian_char || dtype.byteorder == no_endian_char) {
    if (!in.read(reinterpret_cast<char *>(dst.data()), bytes)) throw std::ios_base::failure("incomplete .npy payload");
    return;
  }

  constexpr auto elements_per_chunk = std::max<std::size_t>(1, opposite_endian_buffer_bytes / sizeof(Scalar));
  std::array<char, elements_per_chunk * sizeof(Scalar)> buffer;
  auto element = dst.begin();
  while (bytes > 0) {
    const auto chunk_bytes = std::min(bytes, static_cast<std::streamsize>(buffer.size()));
    if (!in.read(buffer.data(), chunk_bytes)) throw std::ios_base::failure("incomplete .npy payload");
    for (std::size_t offset = 0; offset < static_cast<std::size_t>(chunk_bytes); offset += sizeof(Scalar)) {
      detail::copy_swapped_value(buffer, offset, *element);
      ++element;
    }
    bytes -= chunk_bytes;
  }
}

template <typename Scalar>
inline npy_data<Scalar> read_npy_payload(std::istream &in, const header_t &header,
                                         std::streamoff remaining_bytes = -1) {
  // compute the data size based on the shape
  const std::uintmax_t size = comp_size(header.shape);
  const auto bytes = detail::checked_payload_bytes<Scalar, std::length_error>(size);
  // Reject truncated files before allocating space for the claimed payload.
  if (remaining_bytes >= 0 && bytes > remaining_bytes) throw std::ios_base::failure("incomplete .npy payload");

  npy_data<Scalar> data;

  data.shape = header.shape;
  data.fortran_order = header.fortran_order;

  if (size > data.data.max_size()) throw std::length_error("array element count exceeds vector::max_size()");
  data.data.resize(static_cast<std::size_t>(size));

  detail::read_array_payload(in, header.dtype, data.data, bytes);
  return data;
}

}  // namespace detail

/// @brief Read an array from an open binary stream into a new vector.
/// @tparam Scalar Element type matching the file's dtype kind and size.
/// @return Values in file order and native byte order, with their shape and storage order.
template <typename Scalar>
inline npy_data<Scalar> read_npy(std::istream &in) {
  const auto header = npy::parse_header(npy::read_header(in));
  detail::validate_read_dtype<Scalar>(header.dtype);
  return detail::read_npy_payload<Scalar>(in, header);
}

/// @brief Read an array from a binary stream into the first elements of an existing vector.
/// @return The file's dtype, shape, and storage order.
/// @note `dst.size()` must cover the array. Values are written in file order using native byte order.
/// A short read may partially update `dst`.
template <typename Scalar, typename Allocator>
inline header_t read_npy_into(std::istream &in, std::vector<Scalar, Allocator> &dst) {
  auto header = npy::parse_header(npy::read_header(in));
  detail::validate_read_dtype<Scalar>(header.dtype);

  const std::uintmax_t count = comp_size(header.shape);
  if (count > dst.size()) {
    throw argument_error("destination vector too small");
  }
  const auto bytes = detail::checked_payload_bytes<Scalar, std::length_error>(count);
  detail::read_array_payload(in, header.dtype, dst, bytes);
  return header;
}

namespace detail {

// Return -1 if the remaining length cannot be measured.
inline std::streamoff remaining_file_bytes(std::ifstream &stream) {
  const auto unknown_position = std::streampos{-1};
  const auto start = stream.tellg();
  if (start == unknown_position) return -1;

  std::streamoff remaining_bytes = -1;
  if (stream.seekg(0, std::ios::end)) {
    const auto end = stream.tellg();
    if (end != unknown_position) remaining_bytes = std::max<std::streamoff>(0, end - start);
  }

  if (!stream) stream.clear();
  if (!stream.seekg(start)) throw std::ios_base::failure("failed to restore .npy payload position");
  return remaining_bytes;
}

}  // namespace detail

/// @brief Read a `.npy` file into a new vector.
/// @tparam Scalar Element type matching the file's dtype kind and size.
/// @return Values in file order and native byte order, with their shape and storage order.
template <typename Scalar>
inline npy_data<Scalar> read_npy(const std::string &filename) {
  std::ifstream stream(filename, std::ifstream::binary);
  if (!stream) {
    throw std::ios_base::failure("failed to open .npy file '" + filename + "' for reading");
  }

  const auto header = npy::parse_header(npy::read_header(stream));
  detail::validate_read_dtype<Scalar>(header.dtype);
  return detail::read_npy_payload<Scalar>(stream, header, detail::remaining_file_bytes(stream));
}

/// @brief Read a `.npy` file into the first elements of an existing vector.
/// @return The file's dtype, shape, and storage order.
/// @note `dst.size()` must cover the array. Values are written in file order using native byte order.
/// A short read may partially update `dst`.
template <typename Scalar, typename Allocator>
inline header_t read_npy_into(const std::string &filename, std::vector<Scalar, Allocator> &dst) {
  std::ifstream stream(filename, std::ifstream::binary);
  if (!stream) {
    throw std::ios_base::failure("failed to open .npy file '" + filename + "' for reading");
  }

  return read_npy_into(stream, dst);
}

namespace detail {

template <typename Scalar>
inline void validate_write_source(const npy_data<Scalar> &data, ndarray_len_t count) {
  if (count > data.data.size()) throw argument_error("source vector too small");
}

template <typename Scalar>
inline void validate_write_source(const npy_data_ptr<Scalar> &data, ndarray_len_t count) {
  if (data.data_ptr == nullptr && count != 0) throw argument_error("null source buffer for a nonempty array");
}

template <typename Scalar>
inline void write_array(std::ostream &out, const header_t &header, const npy_data<Scalar> &source,
                        std::streamsize bytes) {
  write_header(out, header);
  if (bytes != 0) out.write(reinterpret_cast<const char *>(source.data.data()), bytes);
}

template <typename Scalar>
inline void write_array(std::ostream &out, const header_t &header, const npy_data_ptr<Scalar> &source,
                        std::streamsize bytes) {
  write_header(out, header);
  if (bytes != 0) out.write(reinterpret_cast<const char *>(source.data_ptr), bytes);
}

template <typename Source>
inline void write_array(const std::string &filename, const header_t &header, const Source &source,
                        std::streamsize bytes) {
  detail::validate_numpy_layout<argument_error>(header.shape, header.dtype.itemsize);
  std::ofstream stream(filename, std::ofstream::binary);
  if (!stream) {
    throw std::ios_base::failure("failed to open .npy file '" + filename + "' for writing");
  }

  detail::write_array(stream, header, source, bytes);
  stream.close();
  if (!stream) throw std::ios_base::failure("failed to write or close .npy file '" + filename + "'");
}

}  // namespace detail

/// @brief Write a vector-backed array to an open binary stream.
/// @note Supply enough elements for the shape in file order.
/// Check the stream state or enable stream exceptions. The caller handles flushing and closing.
template <typename Scalar>
inline void write_npy(std::ostream &out, const npy_data<Scalar> &data) {
  const auto dtype = npy::dtype_for<Scalar>();
  const auto count = comp_size(data.shape);
  detail::validate_write_source(data, count);
  const auto bytes = detail::checked_payload_bytes<Scalar>(count);
  detail::write_array(out, {dtype, data.fortran_order, data.shape}, data, bytes);
}

/// @brief Write a vector-backed array to a `.npy` file, overwriting any existing file.
/// @note Supply enough elements for the shape in file order.
template <typename Scalar>
inline void write_npy(const std::string &filename, const npy_data<Scalar> &data) {
  const auto count = comp_size(data.shape);
  detail::validate_write_source(data, count);
  const auto bytes = detail::checked_payload_bytes<Scalar>(count);
  const auto dtype = npy::dtype_for<Scalar>();
  detail::write_array(filename, {dtype, data.fortran_order, data.shape}, data, bytes);
}

/// @brief Write an array from caller-owned contiguous memory to a binary stream.
/// @note The buffer must contain all elements described by the shape in file order.
/// Check the stream state or enable stream exceptions. The caller handles flushing and closing.
template <typename Scalar>
inline void write_npy(std::ostream &out, const npy_data_ptr<Scalar> &data_ptr) {
  const auto dtype = npy::dtype_for<Scalar>();
  const auto count = comp_size(data_ptr.shape);
  detail::validate_write_source(data_ptr, count);
  const auto bytes = detail::checked_payload_bytes<Scalar>(count);
  detail::write_array(out, {dtype, data_ptr.fortran_order, data_ptr.shape}, data_ptr, bytes);
}

/// @brief Write a `.npy` file from caller-owned contiguous memory, overwriting any existing file.
/// @note The buffer must contain all elements described by the shape in file order.
template <typename Scalar>
inline void write_npy(const std::string &filename, const npy_data_ptr<Scalar> &data_ptr) {
  const auto count = comp_size(data_ptr.shape);
  detail::validate_write_source(data_ptr, count);
  const auto bytes = detail::checked_payload_bytes<Scalar>(count);
  const auto dtype = npy::dtype_for<Scalar>();
  detail::write_array(filename, {dtype, data_ptr.fortran_order, data_ptr.shape}, data_ptr, bytes);
}

}  // namespace npy

#endif  // NPY_HPP_
