#include "core/seeds.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace memtest::core;

// Vectors come from an independent implementation of the definitions in CLAUDE.md.
TEST_CASE("seed derivation matches the golden vectors")
{
    STATIC_CHECK(derive(0, 0) == 0xE220A8397B1DCDAFULL);
    STATIC_CHECK(derive(0, 1) == 0x6E789E6AA1B965F4ULL);
    STATIC_CHECK(fnv1a64("") == 0xCBF29CE484222325ULL);
    STATIC_CHECK(fnv1a64("a") == 0xAF63DC4C8601EC8CULL);

    constexpr std::uint64_t test = test_seed(1, 1, "addr");
    STATIC_CHECK(loop_seed(1, 1) == 0xBEEB8DA1658EEC67ULL);
    STATIC_CHECK(test == 0x57E374B78080F923ULL);
    STATIC_CHECK(data_key(test, 0) == 0x6A4A14F04405082DULL);
    STATIC_CHECK(data_word(data_key(test, 0), 8) == 0x5BB68B32D07CDF72ULL);
    STATIC_CHECK(order_key(test, 3, 4) == 0x6778A015064FE322ULL);
    STATIC_CHECK(choice(test, 5) == 0xFDE307C67FC8C79BULL);
}

TEST_CASE("the same inputs give the same choices")
{
    for (std::uint64_t n = 0; n < 100; ++n)
    {
        CHECK(choice(test_seed(7, 3, "soak"), n) == choice(test_seed(7, 3, "soak"), n));
    }
    CHECK(test_seed(7, 3, "soak") != test_seed(7, 4, "soak"));
    CHECK(test_seed(7, 3, "soak") != test_seed(7, 3, "bulk"));
}
