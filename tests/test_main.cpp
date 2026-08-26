#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

TEST_CASE("Addition") { CHECK(1 + 1 == 2); }
TEST_CASE("Subtraction") { CHECK(2 - 1 == 1); }
