#include "faulty_memory.hpp"

#include <array>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("injected defects show up on load")
{
    std::array<std::uint64_t, 4> words{};
    memtest::testing::FaultyMemory memory(words);
    memory.stick(0, 0x1, 0x1);
    memory.flip_once(8, 0x4);
    memory.alias(16, 24);

    memory.store(&words[0], 0);
    memory.store(&words[1], 0);
    memory.store(&words[3], 1);
    memory.store(&words[2], 2);

    CHECK(memory.load(&words[0]) == 0x1);
    CHECK(memory.load(&words[1]) == 0x4);
    CHECK(memory.load(&words[1]) == 0x4);
    CHECK(memory.load(&words[3]) == 2);
}
