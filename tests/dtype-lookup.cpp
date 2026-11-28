#include "npy.hpp"

const npy::dtype_t &float_dtype_from_other_translation_unit() { return npy::dtype_map.at(typeid(float)); }
