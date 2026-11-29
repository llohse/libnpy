#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "npy.hpp"

int test_save() {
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

  return 0;
}

int main() {
  test_save();

  const npy::npy_data<double> short_source{{1}, {2}, false};
  std::ostringstream out;
  try {
    write_npy(out, short_source);
    return 1;
  } catch (const std::runtime_error &) {
    if (!out.str().empty()) return 1;
  }

  const std::string filename = "data/existing.npy";
  std::ofstream(filename, std::ios::binary) << "original";
  try {
    write_npy(filename, short_source);
    return 1;
  } catch (const std::runtime_error &) {
    std::ifstream file(filename, std::ios::binary);
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str() == "original" ? 0 : 1;
  }
}
