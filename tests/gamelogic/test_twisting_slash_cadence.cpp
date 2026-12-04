#include "doctest.h"
#include "GameLogic/Combat/TwistingSlashCadence.h"

TEST_CASE("Twisting Slash shares its cooldown across held-input and movement updates")
{
    using namespace std::chrono_literals;
    using GameLogic::Combat::TryStartTwistingSlash;
    const auto start = std::chrono::steady_clock::now();
    REQUIRE(TryStartTwistingSlash(start));
    CHECK_FALSE(TryStartTwistingSlash(start));
    CHECK_FALSE(TryStartTwistingSlash(start + 109999us));
    REQUIRE(TryStartTwistingSlash(start + 110ms));

    auto lastCast = start + 110ms;
    int repeatedCasts = 0;
    for (int frame = 1; frame <= 700; ++frame)
    {
        const auto tick = start + 110ms + frame * 16400us;
        if (TryStartTwistingSlash(tick))
        {
            CHECK(tick - lastCast >= 110ms);
            lastCast = tick;
            ++repeatedCasts;
        }
        CHECK_FALSE(TryStartTwistingSlash(tick));
    }

    CHECK(repeatedCasts == 100);
    CHECK(TryStartTwistingSlash(lastCast + 5s));
    CHECK_FALSE(TryStartTwistingSlash(lastCast + 5s));
}
