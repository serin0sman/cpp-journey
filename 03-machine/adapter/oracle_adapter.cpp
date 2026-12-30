#include "adapter.hpp"

#include "gemm_oracle.hpp"

namespace minigemm_adapter {
namespace {

void oracle_gemm_float(int m, int n, int k, const float* a, const float* b, float* c) {
  minigemm::oracle::gemm(m, n, k, a, b, c);
}

void oracle_gemm_double(int m, int n, int k, const double* a, const double* b, double* c) {
  minigemm::oracle::gemm(m, n, k, a, b, c);
}

const Variant kOracleVariants[] = {
    {"oracle", &oracle_gemm_float, &oracle_gemm_double},
};

}  // namespace

std::span<const Variant> oracle_variants() { return kOracleVariants; }

}  // namespace minigemm_adapter
