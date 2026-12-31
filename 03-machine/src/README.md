# src/

Your `minigemm` implementation goes here. `CMakeLists.txt` compiles
`adapter/student_adapter.cpp` plus every `src/**/*.cpp` (glob with `CONFIGURE_DEPENDS`) into
the `minigemm_student` target, and puts `include/` and `adapter/` on its include path — so
`#include "minigemm/your_header.hpp"` works from here and from the adapter. You can also list
sources explicitly in `CMakeLists.txt`.

Put public headers in `include/minigemm/`, and wire each measured stage into the variant table
in `adapter/student_adapter.cpp` (labels `naive`, `blocked`, `simd` are required by the
benchmark acceptance).

The scaffold forces no ISA. Turn SIMD on **per function**
(`__attribute__((target("avx512f")))`) or **per file** (`set_source_files_properties` in
`CMakeLists.txt`), never with flags on the whole `minigemm_student` target: those reach your
scalar fallback too, which can then crash (`SIGILL`) on an older CPU. See
`docs/SCAFFOLD.md` §2.
