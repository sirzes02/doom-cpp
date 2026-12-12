#include <iostream>

#include "app/Version.h"

int main() {
    std::cout << "DOOM v" << doom::app::versionText() << " (C++ port)\n";
    return 0;
}
