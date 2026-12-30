# src/

Your `minigemm` implementation goes here. `CMakeLists.txt` compiles
`adapter/student_adapter.cpp` plus every `src/**/*.cpp` (glob with `CONFIGURE_DEPENDS`) into
the `minigemm_student` target, and puts `include/` and `adapter/` on its include path — so
`#include "minigemm/your_header.hpp"` works from here and from the adapter. You can also list
sources explicitly in `CMakeLists.txt`.

Put public headers in `include/minigemm/`, and wire each measured stage into the variant table
in `adapter/student_adapter.cpp` (labels `naive`, `blocked`, `simd` are required by the
benchmark acceptance).

The scaffold does not force an ISA on this target. Add the flags or function attributes your
SIMD path needs in `CMakeLists.txt` (e.g. `target_compile_options(minigemm_student PRIVATE
-mavx512f -mfma)` or `-march=native`), or use `__attribute__((target("avx512f")))`, and keep a
scalar fallback that builds and passes without AVX-512. See `docs/SCAFFOLD.md`.
