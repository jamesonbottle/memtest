#include "core/line_order.hpp"

#include <catch2/catch_test_macros.hpp>
#include <vector>

using memtest::core::LineOrder;
using memtest::core::OrderKind;

namespace
{

std::vector<std::size_t> walk(const LineOrder &order)
{
    std::vector<std::size_t> lines;
    for (std::size_t k = 0; k < order.positions(); ++k)
    {
        if (const auto line = order.line(k))
        {
            lines.push_back(*line);
        }
    }
    return lines;
}

bool visits_each_once(const LineOrder &order, std::size_t count)
{
    std::vector<int> visits(count, 0);
    for (const std::size_t line : walk(order))
    {
        ++visits[line];
    }
    return visits == std::vector<int>(count, 1);
}

} // namespace

TEST_CASE("every order visits each line exactly once")
{
    constexpr OrderKind kKinds[] = {OrderKind::sequential, OrderKind::reverse,   OrderKind::bit_reversed,
                                    OrderKind::gray,       OrderKind::butterfly, OrderKind::random,
                                    OrderKind::stride};
    for (const std::size_t count : {1U, 2U, 3U, 5U, 64U, 1000U, 4097U})
    {
        for (const OrderKind kind : kKinds)
        {
            for (const std::size_t stride : {1U, 2U, 3U, 64U, 5000U})
            {
                INFO("kind " << static_cast<int>(kind) << " count " << count << " stride " << stride);
                CHECK(visits_each_once(LineOrder(kind, count, 0x1234, stride), count));
            }
        }
    }
}

TEST_CASE("orders match the golden sequences")
{
    using Lines = std::vector<std::size_t>;

    CHECK(walk({OrderKind::reverse, 4}) == Lines{3, 2, 1, 0});
    CHECK(walk({OrderKind::bit_reversed, 6}) == Lines{0, 4, 2, 1, 5, 3});
    CHECK(walk({OrderKind::gray, 6}) == Lines{0, 1, 3, 2, 5, 4});
    CHECK(walk({OrderKind::butterfly, 5}) == Lines{0, 4, 1, 3, 2});
    CHECK(walk({OrderKind::stride, 7, 0, 3}) == Lines{0, 3, 6, 1, 4, 2, 5});
}

TEST_CASE("the random order depends on its key only")
{
    const auto first = walk({OrderKind::random, 1000, 1});

    CHECK(walk({OrderKind::random, 1000, 1}) == first);
    CHECK(walk({OrderKind::random, 1000, 2}) != first);
}
