# Unit: scripts/rtsig.py, the runtime functions whose types follow the target

import pathlib
import subprocess
import sys
import tempfile
import unittest

SCRIPT = pathlib.Path(__file__).parents[2] / "scripts" / "rtsig.py"

HEADER = """
// std::size_t in a comment is no argument
extern "C" {
void RTDECL(Fill)(Descriptor &to, std::size_t bytes, const char *file = nullptr, int line = 0);
std::int64_t RTDECL(Count)(const Descriptor &, int line);
std::size_t IODECL(GetSize)(Cookie);
}
"""


class Signatures(unittest.TestCase):
    # Scenario: the list has the functions with size_t, and says where it is
    #   Given a header with size_t as an argument, as a result, and not at all
    #   When the script writes its list
    #   Then the first two are in, with a bit for the argument or a mark for the result
    def test_list(self):
        with tempfile.TemporaryDirectory() as tmp:
            header = pathlib.Path(tmp) / "fill.h"
            header.write_text(HEADER)
            out = pathlib.Path(tmp) / "out" / "list"
            out.parent.mkdir()
            subprocess.run([sys.executable, str(SCRIPT), tmp, "--inc", str(out)], check=True, capture_output=True)
            rows = [line for line in out.read_text().splitlines() if not line.startswith("//")]
        self.assertEqual(
            rows, ['TARGET_WIDTH_RT("_FortranAFill", 0, 0x2)', 'TARGET_WIDTH_RT("_FortranAioGetSize", 1, 0x0)']
        )


if __name__ == "__main__":
    unittest.main()
