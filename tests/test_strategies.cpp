#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "pricing/strategies.h"

static const pricing::MarketData market_data{100.0, 0.05, 0.2, 0.015};

TEST_CASE("Bull call spread payoff at expiry", "[strategies]") {
    const pricing::Portfolio spread = pricing::make_bull_call_spread(95.0, 105.0, 0.0);
    pricing::MarketData market = market_data;

    SECTION("Below both strikes") {
        market.spot = 90.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(0.0).margin(1e-12));
    }
    SECTION("Between the strikes") {
        market.spot = 100.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(5.0).margin(1e-12));
    }
    SECTION("Above both strikes") {
        market.spot = 110.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(10.0).margin(1e-12));
    }
}

TEST_CASE("Bear put spread payoff at expiry", "[strategies]") {
    const pricing::Portfolio spread = pricing::make_bear_put_spread(95.0, 105.0, 0.0);
    pricing::MarketData market = market_data;

    SECTION("Below both strikes") {
        market.spot = 90.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(10.0).margin(1e-12));
    }
    SECTION("Between the strikes") {
        market.spot = 100.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(5.0).margin(1e-12));
    }
    SECTION("Above both strikes") {
        market.spot = 110.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(0.0).margin(1e-12));
    }
}

TEST_CASE("Straddle payoff at expiry", "[strategies]") {
    const pricing::Portfolio spread = pricing::make_straddle(100.0, 0.0);
    pricing::MarketData market = market_data;

    SECTION("Below the strike") {
        market.spot = 90.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(10.0).margin(1e-12));
    }
    SECTION("At the strike") {
        market.spot = 100.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(0.0).margin(1e-12));
    }
    SECTION("Above the strike") {
        market.spot = 110.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(10.0).margin(1e-12));
    }
}

TEST_CASE("Butterfly payoff at expiry", "[strategies]") {
    const pricing::Portfolio spread = pricing::make_butterfly(90.0, 100.0, 110.0, 0.0);
    pricing::MarketData market = market_data;

    SECTION("Below all strikes") {
        market.spot = 85.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(0.0).margin(1e-12));
    }
    SECTION("Between low and mid strikes") {
        market.spot = 95.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(5.0).margin(1e-12));
    }
    SECTION("At the mid strike") {
        market.spot = 100.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(10.0).margin(1e-12));
    }
    SECTION("Between mid and high strikes") {
        market.spot = 105.0;
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(5.0).margin(1e-12));
    }
    SECTION("Above all strikes") {
        market.spot = 115.0;  // above 110, so all three legs are in the money
        REQUIRE(pricing::value(spread, market).price == Catch::Approx(0.0).margin(1e-12));
    }
}

TEST_CASE("Butterfly accepts equally spaced decimal strikes", "[strategies]") {
    REQUIRE_NOTHROW(pricing::make_butterfly(1.1, 1.2, 1.3, 1.0));
}

// ---------------------------------------------------------------------------
// Before expiry (T > 0): no payoff table here, so we check relations that must
// hold whatever the model inputs are.
// ---------------------------------------------------------------------------

// Bull call spread + bear put spread with the same strikes pays exactly
// (K_high - K_low) at expiry for ANY spot. A certain payoff is worth its
// discounted value today (this combination is known as a box spread).
TEST_CASE("Bull call spread plus bear put spread is a discounted fixed payoff", "[strategies][parity]") {
    const double maturity = 0.75;
    const pricing::Portfolio bull = pricing::make_bull_call_spread(95.0, 105.0, maturity);
    const pricing::Portfolio bear = pricing::make_bear_put_spread(95.0, 105.0, maturity);

    pricing::MarketData market = market_data;
    market.spot = GENERATE(60.0, 95.0, 100.0, 105.0, 150.0);

    const pricing::Valuation v_bull = pricing::value(bull, market);
    const pricing::Valuation v_bear = pricing::value(bear, market);
    const double expected = (105.0 - 95.0) * std::exp(-market.rate * maturity);

    REQUIRE(v_bull.price + v_bear.price == Catch::Approx(expected).margin(1e-10));
    // The payoff does not depend on the spot, so the deltas cancel out.
    REQUIRE(v_bull.delta + v_bear.delta == Catch::Approx(0.0).margin(1e-10));
}

// If the payoff lies between 0 and M, the price must lie between 0 and M e^{-rT}.
TEST_CASE("Strategy prices respect no-arbitrage bounds", "[strategies][bounds]") {
    const double maturity = 0.75;
    pricing::MarketData market = market_data;
    market.spot = GENERATE(80.0, 100.0, 120.0);

    const double discount = std::exp(-market.rate * maturity);

    SECTION("Bull call spread: between 0 and the discounted strike gap, delta > 0") {
        const pricing::Valuation v = pricing::value(pricing::make_bull_call_spread(95.0, 105.0, maturity), market);
        REQUIRE(v.price > 0.0);
        REQUIRE(v.price < 10.0 * discount);
        REQUIRE(v.delta > 0.0);
    }
    SECTION("Bear put spread: between 0 and the discounted strike gap, delta < 0") {
        const pricing::Valuation v = pricing::value(pricing::make_bear_put_spread(95.0, 105.0, maturity), market);
        REQUIRE(v.price > 0.0);
        REQUIRE(v.price < 10.0 * discount);
        REQUIRE(v.delta < 0.0);
    }
    SECTION("Butterfly: between 0 and the discounted wing width") {
        const pricing::Valuation v = pricing::value(pricing::make_butterfly(90.0, 100.0, 110.0, maturity), market);
        REQUIRE(v.price > 0.0);
        REQUIRE(v.price < 10.0 * discount);
    }
    SECTION("Straddle: worth more than |S e^{-qT} - K e^{-rT}|") {
        const pricing::Valuation v = pricing::value(pricing::make_straddle(100.0, maturity), market);
        const double forward_value = market.spot * std::exp(-market.q * maturity) - 100.0 * discount;
        REQUIRE(v.price > std::abs(forward_value));
    }
}

// Delta is dV/dS, so it must match the slope obtained by moving the spot a little:
// (V(S + h) - V(S - h)) / 2h. This uses only prices, never the delta formula.
TEST_CASE("Strategy deltas match finite differences", "[strategies][delta]") {
    const double maturity = 0.75;
    const pricing::Portfolio strategy = GENERATE_COPY(
        pricing::make_bull_call_spread(95.0, 105.0, maturity),
        pricing::make_bear_put_spread(95.0, 105.0, maturity),
        pricing::make_straddle(100.0, maturity),
        pricing::make_butterfly(90.0, 100.0, 110.0, maturity));

    const double h = 1e-3;
    pricing::MarketData up = market_data;
    pricing::MarketData down = market_data;
    up.spot += h;
    down.spot -= h;

    const double slope = (pricing::value(strategy, up).price - pricing::value(strategy, down).price) / (2.0 * h);

    REQUIRE(pricing::value(strategy, market_data).delta == Catch::Approx(slope).margin(1e-7));
}

TEST_CASE("Strategies reject invalid inputs", "[strategies][validation]") {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    SECTION("Bull call spread") {
        REQUIRE_THROWS_AS(pricing::make_bull_call_spread(105.0, 95.0, 1.0), std::invalid_argument);  // wrong order
        REQUIRE_THROWS_AS(pricing::make_bull_call_spread(100.0, 100.0, 1.0), std::invalid_argument); // equal strikes
        REQUIRE_THROWS_AS(pricing::make_bull_call_spread(-95.0, 105.0, 1.0), std::invalid_argument); // negative strike
        REQUIRE_THROWS_AS(pricing::make_bull_call_spread(95.0, 105.0, -1.0), std::invalid_argument); // negative maturity
        REQUIRE_THROWS_AS(pricing::make_bull_call_spread(95.0, nan, 1.0), std::invalid_argument);
    }
    SECTION("Bear put spread") {
        REQUIRE_THROWS_AS(pricing::make_bear_put_spread(105.0, 95.0, 1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_bear_put_spread(100.0, 100.0, 1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_bear_put_spread(-95.0, 105.0, 1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_bear_put_spread(95.0, 105.0, -1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_bear_put_spread(95.0, nan, 1.0), std::invalid_argument);
    }
    SECTION("Straddle") {
        REQUIRE_THROWS_AS(pricing::make_straddle(-100.0, 1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_straddle(100.0, -1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_straddle(nan, 1.0), std::invalid_argument);
    }
    SECTION("Butterfly") {
        REQUIRE_THROWS_AS(pricing::make_butterfly(110.0, 100.0, 90.0, 1.0), std::invalid_argument);  // wrong order
        REQUIRE_THROWS_AS(pricing::make_butterfly(100.0, 100.0, 100.0, 1.0), std::invalid_argument); // equal strikes
        REQUIRE_THROWS_AS(pricing::make_butterfly(90.0, 100.0, 115.0, 1.0), std::invalid_argument);  // unequal spacing
        REQUIRE_THROWS_AS(pricing::make_butterfly(-90.0, 100.0, 110.0, 1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_butterfly(90.0, 100.0, 110.0, -1.0), std::invalid_argument);
        REQUIRE_THROWS_AS(pricing::make_butterfly(90.0, nan, 110.0, 1.0), std::invalid_argument);
    }
}
