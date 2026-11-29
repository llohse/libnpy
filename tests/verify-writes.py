from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np


writer = Path(sys.argv[1]).resolve()
values = np.arange(1, 7, dtype=np.float64)
scalar = np.array(7, dtype=np.float64)
expected = {
    "out11": values.reshape(2, 3),
    "out_fortran": values.reshape(2, 3, order="F"),
    "out11_ptr": values.reshape(2, 3),
    "out12": values,
    "out21": scalar.reshape(1, 1, 1),
    "out22": scalar,
    "out31": np.empty((4, 0), dtype=np.float64),
}

with TemporaryDirectory() as work:
    data = Path(work) / "data"
    data.mkdir()
    subprocess.run([writer, "Write NPY fixtures"], cwd=work, check=True)
    for name, reference in expected.items():
        result = np.load(data / (name + ".npy"), allow_pickle=False)
        np.testing.assert_equal(result.shape, reference.shape, err_msg=name)
        np.testing.assert_equal(result.dtype, reference.dtype, err_msg=name)
        np.testing.assert_array_equal(result, reference, err_msg=name)
