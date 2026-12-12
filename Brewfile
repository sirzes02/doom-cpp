# Tools to build, test and format the project: `brew bundle` (or ./scripts/setup.sh) installs them.
# CI installs the same list (.github/actions/setup), so add a new tool here, not in the workflow.
# clang-tidy is not here: Homebrew only ships it inside the whole llvm formula; setup.sh installs it with pip.
# SDL3 (window, input, sound) joins the list when the platform layer needs it (docs/ROADMAP.md, phase 4).
brew "cmake"
brew "ninja"
brew "catch2"       # unit tests
brew "clang-format" # the version decides the output: keep it the same as CI
