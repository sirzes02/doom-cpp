# Tools to build, test and format the project: `brew bundle` (or ./scripts/setup.sh) installs them.
# CI installs the same list (.github/actions/setup), so add a new tool here, not in the workflow.
# clang-tidy is not here: Homebrew only ships it inside the whole llvm formula; setup.sh installs it with pip.
brew "cmake"
brew "ninja"
brew "catch2"       # unit tests
brew "clang-format" # the version decides the output: keep it the same as CI
brew "sdl3"         # window, input and sound (src/platform/)
