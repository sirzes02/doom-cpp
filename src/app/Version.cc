#include "app/Version.h"

#include <string>

namespace doom::app {

std::string versionText() {
    return std::to_string(kVersion / 100) + "." + std::to_string(kVersion % 100);
}

} // namespace doom::app
