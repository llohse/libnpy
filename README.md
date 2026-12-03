# libnpy

libnpy is a single-header library for C++14 or later that reads and writes scalar numeric arrays in NumPy’s `.npy` format. It writes from a C++ vector or an existing contiguous buffer and reads into a new or existing vector. [NumPy file format](https://numpy.org/doc/stable/reference/generated/numpy.lib.format.html#npy-format)

## Getting started

Add libnpy to your project and use `#include <npy.hpp>`.

- **Copy the header.** Put `include/npy.hpp` on your project's include path.
- **Vendor libnpy in a CMake project.** Place the checkout under `external/libnpy/` and add this line after defining your target (here, `app`).

  ```cmake
  target_include_directories(app PRIVATE external/libnpy/include)
  ```

- **Install with Meson.** Run `meson setup build` and `meson install -C build`.
  Consumers can use `pkg-config --cflags libnpy` or Meson's `dependency('libnpy')`.
  For a custom prefix, pass `--prefix=/your/prefix` at setup and add `/your/prefix/share/pkgconfig` to `PKG_CONFIG_PATH`.
- **Use a Meson subproject.** Place the checkout in `subprojects/libnpy/` and use `dependency('libnpy', fallback: ['libnpy', 'libnpy_dep'])` in your target's `dependencies`.
- **Use an installed copy from CMake.** With pkg-config available, add the following after defining your target (here, `app`).

  ```cmake
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBNPY REQUIRED IMPORTED_TARGET libnpy)
  target_link_libraries(app PRIVATE PkgConfig::LIBNPY)
  target_compile_features(app PRIVATE cxx_std_14) # C++14 or later
  ```

## Usage

### Writing data

Put the values and shape in `npy::npy_data<T>`. This example writes a 2-by-3 array in row-major (C) order, the default. Set `fortran_order` to `true` when the values are already in column-major (Fortran) order.

```cpp
#include <npy.hpp>

int main() {
  npy::npy_data<double> array;
  array.data = {1, 2, 3, 4, 5, 6};
  array.shape = {2, 3};
  npy::write_npy("out.npy", array);
}
```

### Reading data

Use `npy::read_npy<T>` with the file's element type. It allocates a vector sized to the array. The result owns the values in `data` and records the array's `shape` and `fortran_order`.

```cpp
#include <iostream>

#include <npy.hpp>

int main() {
  const auto array = npy::read_npy<double>("out.npy");
  std::cout << array.data.size() << " elements\n";
}
```

### Reusing a vector across reads

Use `npy::read_npy_into` when you already have a vector of the file's element type. This example allocates storage once for frames of up to 4096 floats.

```cpp
#include <iostream>
#include <string>
#include <vector>

#include <npy.hpp>

int main() {
  std::vector<float> frame(4096);
  for (const std::string path : {"frame-0.npy", "frame-1.npy"}) {
    const auto header = npy::read_npy_into(path, frame);
    std::cout << path << ": " << npy::comp_size(header.shape) << " elements\n";
  }
}
```

For an open binary input stream, use `npy::read_npy_into(stream, frame)`. Both overloads return an `npy::header_t` with the file's `dtype`, `shape`, and `fortran_order`. The reader stores the values in file order starting at index zero. Use `npy::comp_size(header.shape)` to determine how many elements belong to the current frame.

The writable limit is `frame.size()`. Use the vector constructor or `resize()` to create the elements before reading. A dtype mismatch or insufficient size throws before the vector is updated. A truncated payload throws and can leave the vector partially updated.

### Writing from an existing buffer

Use `npy::npy_data_ptr<T>` to write directly from a contiguous buffer. Keep the buffer alive for the call and supply enough elements for the shape.

```cpp
#include <vector>

#include <npy.hpp>

int main() {
  const std::vector<double> data{1, 2, 3, 4, 5, 6};

  npy::npy_data_ptr<double> array;
  array.data_ptr = data.data();
  array.shape = {2, 3};
  npy::write_npy("out.npy", array);
}
```

`npy::write_npy` also accepts an open binary `std::ostream`. Check the stream state after the call or enable stream exceptions. The caller handles flushing and closing. The filename overloads close the file and throw if the write or close fails.

## Supported data types and mapping

The built-in mappings cover these scalar numeric types.

- Signed and unsigned integers
- Floating-point types
- Complex floating-point types, such as `std::complex<float>`

Files containing `long double` or `std::complex<long double>` require the same floating-point representation on the writing and reading platforms. Two platforms can store these types in the same number of bytes and still represent values differently.

### Custom scalar types

Specialize `npy::dtype_traits<T>` in a shared header and include it before using `T` with libnpy. The specialization's `descriptor()` returns the NumPy dtype for `T`.

Custom types must be trivially copyable and have the same object representation as the corresponding NumPy integer or real floating-point type. Unary `&` must return the scalar's actual address. Use `npy::host_endian_char` for multibyte values and `npy::no_endian_char` for single-byte values.

This specialization maps `half_float::half` to NumPy `float16`. [Half library](https://half.sourceforge.net/)

```cpp
#include <half.hpp>
#include <npy.hpp>

template <>
struct npy::dtype_traits<half_float::half> {
  static constexpr npy::dtype_t descriptor() { return {npy::host_endian_char, 'f', 2}; }
};
```

`npy::dtype_for<half_float::half>()` checks the declared width against `sizeof(half_float::half)`. Use `npy::read_npy<half_float::half>(path)` to read values and `npy::write_npy(path, array)` to write a `npy::npy_data<half_float::half>`.

## Exceptions

- `npy::format_error` reports malformed or unsupported `.npy` data.
- `npy::argument_error` reports unsupported C++ types, mismatches between the requested type and file dtype, and invalid caller-provided shapes or buffers.
- `std::ios_base::failure` reports I/O failures detected by libnpy. Exceptions from caller-owned streams propagate unchanged.
- `std::length_error` reports read limits when the byte count exceeds the range of `std::streamsize` or the element count exceeds the read vector's `max_size()`.

`npy::format_error` and `npy::argument_error` derive from `npy::error`, which derives from `std::runtime_error`.

## Known limitations

The `.npy` header is a Python dictionary literal. Libnpy's header parser was tested with headers generated by NumPy.

## Migrating from the legacy API

- Replace `LoadArrayFromNumpy(...)` with `auto array = npy::read_npy<T>(path)`. Read the values, dimensions, and storage order from `array.data`, `array.shape`, and `array.fortran_order`. `LoadArrayFromNumpy` appended to the destination vector. To preserve that behavior, use `data.insert(data.end(), array.data.begin(), array.data.end())`.
- Replace `SaveArrayAsNumpy(...)` with `npy::write_npy(path, array)`. Use `npy::npy_data<T>` for owned data or `npy::npy_data_ptr<T>` to write directly from an existing buffer. Set `shape` and `fortran_order` to match the buffer layout.

Use `npy::shape_t` for shapes and `npy::ndarray_len_t` for dimensions and `npy::comp_size` results. Dimensions and element counts use `std::size_t`, which is unsigned and 64 bits on both 64-bit Windows and Linux. Libnpy checks that dimensions and byte layout fit within NumPy's signed size limit.

When upgrading from v1.1.0, update catch handlers for these cases.

- Unsupported C++ element types passed to `read_npy` or `write_npy` now throw `npy::argument_error` where v1.1.0 threw `std::out_of_range`.
- Failures from numeric conversions while parsing a dtype descriptor or header now throw `npy::format_error` where v1.1.0 threw `std::out_of_range` or `std::invalid_argument`.

Existing `std::runtime_error` handlers still catch the failures they caught in v1.1.0.

## Tests

The optional tests require Meson 0.55 or later, Python 3 with NumPy, and Catch2 v2. Meson can fetch Catch2 if needed. Run these commands from the repository root.

```sh
meson setup build-tests -Dtests=true
meson test -C build-tests
```

See the [tests](tests/) for more examples.

## Contributing

Feel free to send me a pull request, open an issue, or contact me directly.

Run the tests and check C++ formatting with clang-format 16, the version used in CI. With the test build configured and clang-tidy installed, run the static analysis target.

```sh
ninja -C build-tests clang-tidy
```

## License

The project is licensed under the [MIT License](LICENSE).
