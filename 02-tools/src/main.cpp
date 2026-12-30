// benchlab --- Level 2 (spec'd) scaffold stub.
//
// This file is deliberately NOT an implementation skeleton. It only proves the
// `benchlab` target builds and gives the acceptance tests something to run
// against. Every invocation currently prints "not implemented" and exits 2,
// so the acceptance suite fails until you implement the contract in
// docs/SPEC.md.
//
// Replace this file with your own implementation; design the modules, data
// flow and data structures yourself. The public contract (CLI, config file,
// baseline file, JSON/Markdown reports, decision rule, exit codes) is fixed by
// docs/SPEC.md and exercised by tests/.

#include <cstdio>

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  std::fputs(
      "benchlab: not implemented\n"
      "This is the Level 2 (spec'd) scaffold stub. See docs/SPEC.md for the CLI,\n"
      "config, baseline, report and decision contract, and tests/ for the\n"
      "acceptance suite that decides it. You design and implement the internals.\n",
      stderr);
  return 2;
}
