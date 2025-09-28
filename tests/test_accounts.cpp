#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Security.h"

TEST_CASE("SHA-256 hashing basic") {
#ifdef _WIN32
    auto h = Security::sha256("password");
    REQUIRE(h.size() == 64);
#endif
}

TEST_CASE("Validation helpers") {
    REQUIRE(Security::isValidUsername("user_1"));
    REQUIRE_FALSE(Security::isValidUsername("x"));
    REQUIRE(Security::isValidAmount(10));
    REQUIRE_FALSE(Security::isValidAmount(-1));
}
