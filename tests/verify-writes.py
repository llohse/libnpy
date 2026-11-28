import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np


def main():
    writer = Path(sys.argv[1]).resolve()
    values = np.arange(1, 7, dtype=np.float64)
    matrix = values.reshape(2, 3)
    scalar = np.array(7, dtype=np.float64)
    expected = {
        "out11": matrix,
        "out11_ptr": matrix,
        "out12": values,
        "out21": scalar.reshape(1, 1, 1),
        "out22": scalar,
        "out31": np.empty((4, 0)),
        "fortran": values.reshape(2, 3, order="F"),
    }
    with TemporaryDirectory() as work:
        data = Path(work) / "data"
        data.mkdir()
        subprocess.run([writer], cwd=work, check=True)
        for name, reference in expected.items():
            result = np.load(data / (name + ".npy"), allow_pickle=False)
            np.testing.assert_equal(result.dtype, reference.dtype, err_msg=name)
            np.testing.assert_equal(result.shape, reference.shape, err_msg=name)
            np.testing.assert_array_equal(result, reference, err_msg=name)
            np.testing.assert_equal(result.flags.f_contiguous, reference.flags.f_contiguous, err_msg=name)


if __name__ == "__main__":
    main()
