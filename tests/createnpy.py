#!/usr/bin/python3

import numpy
from pathlib import Path
import sys

outdir = Path(sys.argv[1] if len(sys.argv) > 1 else "data")
outdir.mkdir(exist_ok=True)

data_categories = {
  "matrix": [ [1, 2, 3], [4, 5, 6], ],
  "empty":  [ [], [], ],
  "scalar": 42,
}

dtypes = ['f4', 'f8', 
          'i1', 'i2', 'i4', 'i8',
          'u1', 'u2', 'u4', 'u8',
          'c8', 'c16', ]

for d in dtypes:
  for data_name, data in data_categories.items():
    a = numpy.array(data, numpy.dtype(d))
    numpy.save(outdir / f"{data_name}_{d}.npy", a)
    numpy.save(outdir / f"{data_name}_{d}_t.npy", a.T)

for suffix, order in (("le", "<"), ("be", ">")):
  for dtype in ("i2", "i4"):
    numpy.save(outdir / f"endian_{dtype}_{suffix}.npy", numpy.arange(-256, 257, dtype=order + dtype))
  numpy.save(outdir / f"endian_f8_{suffix}.npy", numpy.array([1.5, -2.25], dtype=order + "f8"))
  numpy.save(outdir / f"endian_c8_{suffix}.npy", numpy.array([1.5 - 2.25j, -3.5 + 4.25j], dtype=order + "c8"))

with (outdir / "matrix_f4_v2.npy").open("wb") as file:
  matrix = numpy.array(data_categories["matrix"], dtype=numpy.float32)
  numpy.lib.format.write_array(file, matrix, version=(2, 0), allow_pickle=False)

booldata = [ [False, True, False], [True, False, True], ]
a = numpy.array(booldata, numpy.dtype(bool))
numpy.save(outdir / "bool.npy", a)
numpy.save(outdir / "bool_t.npy", a.T)
