#pragma once
#include <string>

namespace Security {
    std::string sha256(const std::string& input);
    std::string promptPasswordMasked(const std::string& prompt);
    bool isValidUsername(const std::string& u);
    bool isValidAmount(double a);
}
