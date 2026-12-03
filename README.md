# libnpy

libnpy is a simple C++ library for reading and writing of numpy's [.npy files](https://docs.scipy.org/doc/numpy/neps/npy-format.html).

Refer to [format.py](https://github.com/numpy/numpy/blob/master/numpy/lib/format.py) for a detailed description of the .npy format.

This libraries primary purpose is *writing* numerical data easily and efficiently into the .npy format.
It also allows *reading* .npy files, although only a very limited subset of data types are supported.

## Features
 - Writing C++ vectors (std::vector<T>) to .npy files
 - Reading .npy arrays into a new or existing C++ vector

## Supported data types and mapping
 Only *scalar* *numeric* data types are supported. There is no natural way to represent more complex objects and parsing the header becomes tremendously more complex.
 Supported types:
 - unsigned integer
 - signed integer
 - floating point
 - complex floating point (std::complex<float>, ...)

Files containing `long double` or `std::complex<long double>` require the same floating-point representation on the writing and reading platforms. Two platforms can store these types in the same number of bytes and still represent values differently.

### Custom scalar types

Specialize `npy::dtype_traits<T>` in a shared header and include it before using `T` with libnpy. The specialization's `descriptor()` returns the NumPy dtype for `T`. Custom types must be trivially copyable and have the same object representation as the corresponding NumPy integer or real floating-point type. Use `npy::host_endian_char` for multibyte values and `npy::no_endian_char` for single-byte values.

For example, applications using [half](https://half.sourceforge.net/) can map `half_float::half` to NumPy `float16`:

```cpp
#include <half.hpp>
#include <npy.hpp>

template <>
struct npy::dtype_traits<half_float::half> {
  static constexpr npy::dtype_t descriptor() { return {npy::host_endian_char, 'f', 2}; }
};
```

`npy::dtype_for<half_float::half>()` checks the declared width against `sizeof(half_float::half)`. Use `npy::read_npy<half_float::half>(path)` to read values and `npy::write_npy(path, array)` to write a `npy::npy_data<half_float::half>`.

## Usage
libnpy is a single-header library for C++14 or later. Use `#include <npy.hpp>` with any of these options.

- **Copy the header.** Put `include/npy.hpp` on your project's include path.
- **Vendor libnpy in a CMake project.** Place the checkout under `external/libnpy/` and add this line after defining your target (here, `app`).

  ```cmake
  target_include_directories(app PRIVATE external/libnpy/include)
  ```

- **Install with Meson.** Run `meson setup build` and `meson install -C build`. Consumers can use `pkg-config --cflags libnpy` or Meson's `dependency('libnpy')`. For a custom prefix, pass `--prefix=/your/prefix` at setup and add `/your/prefix/share/pkgconfig` to `PKG_CONFIG_PATH`.
- **Use a Meson subproject.** Place the checkout in `subprojects/libnpy/` and use `dependency('libnpy', fallback: ['libnpy', 'libnpy_dep'])` in your target's `dependencies`.
- **Use an installed copy from CMake.** With pkg-config available, add the following after defining your target (here, `app`).

  ```cmake
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBNPY REQUIRED IMPORTED_TARGET libnpy)
  target_link_libraries(app PRIVATE PkgConfig::LIBNPY)
  target_compile_features(app PRIVATE cxx_std_14) # C++14 or later
  ```

### Migrating from the legacy API

The `LoadArrayFromNumpy` and `SaveArrayAsNumpy` overloads have been removed.

- Replace `LoadArrayFromNumpy(...)` with `auto array = npy::read_npy<T>(path)`. Read the values, dimensions, and storage order from `array.data`, `array.shape`, and `array.fortran_order`.
  `LoadArrayFromNumpy` appended to the destination vector. To preserve that behavior, use `data.insert(data.end(), array.data.begin(), array.data.end())`.
- Replace `SaveArrayAsNumpy(...)` with `npy::write_npy(path, array)`. Use `npy::npy_data<T>` for owned data or `npy::npy_data_ptr<T>` to write directly from an existing buffer. Set `shape` and `fortran_order` to match the buffer layout.

Use `npy::shape_t` for shapes and `npy::ndarray_len_t` for dimensions and `comp_size` results. Dimensions and element counts use `std::size_t`, which is unsigned and 64 bits on both 64-bit Windows and Linux.
When reading or writing an array, libnpy checks that the dimensions and byte layout fit within NumPy's signed size limit.

### Reading data

Use `read_npy<T>` to allocate a vector sized to the array in the file. The result owns the values in `data` and records the array's `shape` and `fortran_order`.

```c++
#include <npy.hpp>
#include <iostream>

int main() {
  const auto array = npy::read_npy<double>("data.npy");
  std::cout << array.data.size() << " elements\n";
}
```

### Reusing a vector across reads

Use `read_npy_into` when you already have a vector of the file's element type. For example, this loop allocates storage once for frames of up to 4096 floats and reads each file into that storage.

```c++
#include <npy.hpp>
#include <iostream>
#include <string>
#include <vector>

int main() {
  std::vector<float> frame(4096);
  for (const std::string path : {"frame-0.npy", "frame-1.npy"}) {
    const auto header = npy::read_npy_into(path, frame);
    std::cout << path << ": " << npy::comp_size(header.shape) << " elements\n";
  }
}
```

For an open binary input stream, use `npy::read_npy_into(stream, frame)`. Both overloads return an `npy::header_t` with the file's `dtype`, `shape`, and `fortran_order`. The reader writes the values in file order starting at index zero. For a smaller frame, only the first `npy::comp_size(header.shape)` elements belong to the current frame.

The writable limit is `frame.size()`. Use the vector constructor or `resize()` to create the elements before reading. A dtype mismatch or insufficient size throws before writing. A truncated payload throws and can leave the vector partially updated.

### Writing data:
```c++
#include "npy.hpp"
#include <vector>
#include <string>

int main() {
  const std::vector<double> data{1, 2, 3, 4, 5, 6};

  npy::npy_data<double> d;
  d.data = data;
  d.shape = {2, 3};
  d.fortran_order = false; // optional

  const std::string path{"out.npy"};
  npy::write_npy(path, d);
}

```

This will involve an additional copy of the data, which might be undesireable for larger data. The copy can be avoided by using `npy::npy_data_ptr` as follows.

```c++
#include "npy.hpp"
#include <vector>
#include <string>

int main() {
  const std::vector<double> data{1, 2, 3, 4, 5, 6};

  npy::npy_data_ptr<double> d;
  d.data_ptr = data.data();
  d.shape = {2, 3};
  d.fortran_order = false; // optional

  const std::string path{"out.npy"};
  npy::write_npy(path, d);
}

```

When writing to an existing `std::ostream`, check the stream state after `write_npy` or enable stream exceptions. The caller is responsible for flushing and closing the stream. The filename overloads close the file and throw if the write or close fails.

See `tests/` for further examples.

### Exceptions

- `npy::format_error` reports malformed or unsupported `.npy` data.
- `npy::argument_error` reports unsupported C++ types, mismatches between the requested type and file dtype, and invalid caller-provided shapes or buffers.
- `std::ios_base::failure` reports I/O failures detected by libnpy. Exceptions from caller-owned streams propagate unchanged.

Both validation exceptions derive from `npy::error`, which derives from `std::runtime_error`.
Libnpy throws `std::length_error` when reading an array whose byte count exceeds the range of `std::streamsize` or whose element count exceeds the read vector's `max_size()`.

When upgrading from v1.1.0, catch `npy::argument_error` in place of `std::out_of_range` for unsupported C++ element types passed to `read_npy` or `write_npy`. Catch `npy::format_error` in place of `std::out_of_range` or `std::invalid_argument` from numeric conversions while parsing a dtype descriptor or header. Existing `std::runtime_error` handlers still catch the failures they caught in v1.1.0.

## Tests
The optional tests require Meson 0.55 or later, Python 3 with NumPy, and Catch2 v2. Meson can fetch Catch2 if needed. Run these commands from the repository root.

```sh
meson setup build -Dtests=true
meson test -C build
```

## Known limitations
1. Only a few data types are supported.

2. The numpy header is a literal Python dictionary and the Python syntax is very permissive. libnpy's parser was only tested with numpy's implemenation of the .npy format.

## Contributing
Feel free to send me a pull request, open an issue, or contact me directly.

The code is formatted with clang-format.
Please test your changes by running the tests and static analysis.
With the test build configured and clang-tidy installed, run

```sh
ninja -C build clang-tidy
```

## License
The project is licensed under the [MIT](LICENSE) license
