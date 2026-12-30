#include "contracts/target.hpp"
#include "kernels/x64_ops.hpp"

#include <array>
#include <catch2/catch_test_macros.hpp>

namespace
{

using memtest::CopyKind;
using memtest::WordPair;
using memtest::kernels::FlushInstruction;

constexpr std::size_t kWords = 512;
constexpr std::uint64_t kSample = 0x0123456789ABCDEFULL;

template <typename Ops> void round_trip()
{
    alignas(memtest::kLineBytes) static std::array<std::uint64_t, kWords> source{};
    alignas(memtest::kLineBytes) static std::array<std::uint64_t, kWords> target{};

    Ops::store(&source[0], kSample);
    Ops::stream(&source[1], ~kSample);
    Ops::stream_pair(&source[2], WordPair{1, 2});
    Ops::flush_line(source.data());
    Ops::fence();

    CHECK(Ops::load(&source[0]) == kSample);
    CHECK(Ops::load(&source[1]) == ~kSample);
    CHECK(Ops::load_pair(&source[2]) == WordPair{1, 2});

    for (const CopyKind kind : {CopyKind::library, CopyKind::rep_movsb, CopyKind::streaming})
    {
        target.fill(0);
        Ops::copy(target.data(), source.data(), sizeof(source), kind);
        Ops::fence();
        CHECK(target == source);
    }
}

} // namespace

TEST_CASE("x64 operations round trip with clflush")
{
    round_trip<memtest::kernels::X64Ops<FlushInstruction::clflush>>();
}

TEST_CASE("x64 operations round trip with clflushopt")
{
    if (memtest::kernels::best_flush_instruction() != FlushInstruction::clflushopt)
    {
        SKIP("the CPU has no CLFLUSHOPT");
    }
    round_trip<memtest::kernels::X64Ops<FlushInstruction::clflushopt>>();
}
