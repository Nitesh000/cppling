#include "cli/cli.hpp"

int main(int argc, char** argv) { return cppling::run_cli({argv + 1, argv + argc}); }
