#include "aw/smlq/smlq.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("greet greets", "[smlq]") {
    REQUIRE(aw::smlq::greet("world") == "Hello, world!");
}
