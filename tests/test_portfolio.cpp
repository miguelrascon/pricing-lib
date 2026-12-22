#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "pricing/pricing.h"
#include "pricing/portfolio.h"
#include "pricing/math.h"

static const pricing::MarketData market_data{
    100.0, // spot
    0.05, // rate
    0.2, // vol
    0.015 // q (dividend yield)
    };

// value(EuropeanOption) must reproduce the Black-Scholes kernel exactly:
// this checks that make_bs_params copies every field (incl. q) and the call/put switch.
TEST_CASE("value(EuropeanOption) matches the Black-Scholes kernel", "[portfolio]") {
    const pricing::EuropeanOption call{pricing::OptionType::Call, 105.0, 0.75};

    // Same option built by hand for the kernel. Fields: spot, strike, rate, vol, time, q
    const pricing::BSParams p{market_data.spot, 105.0, market_data.rate, market_data.vol, 0.75, market_data.q};

    const pricing::Valuation v_call = pricing::value(call, market_data);

    REQUIRE(v_call.price == Catch::Approx(pricing::bs_call(p)).epsilon(1e-12));
    REQUIRE(v_call.delta == Catch::Approx(pricing::delta_call(p)).epsilon(1e-12));

    // verify put option
    const pricing::EuropeanOption put{pricing::OptionType::Put, 105.0, 0.75};

    const pricing::Valuation v_put = pricing::value(put, market_data);
    REQUIRE(v_put.price == Catch::Approx(pricing::bs_put(p)).epsilon(1e-12));
    REQUIRE(v_put.delta == Catch::Approx(pricing::delta_put(p)).epsilon(1e-12));

} 

// Now we check the linearity: the value should be sum of quantity x option value
TEST_CASE("Empty portfolio value is 0", "[portfolio]") {

    const pricing::Portfolio empty{};

    const pricing::Valuation v = pricing::value(empty, market_data);

    REQUIRE(v.price == 0.0);
    REQUIRE(v.delta == 0.0);
}

TEST_CASE("Portfolio with two calls should be worth 2*value of one call", "[portfolio]") {

    const pricing::EuropeanOption call{pricing::OptionType::Call, 105.0, 0.75};

    const pricing::Portfolio portf_2calls{pricing::Position{call, +2.0}};

    const pricing::Valuation v_portf = pricing::value(portf_2calls, market_data);
    const pricing::Valuation v_call = pricing::value(call, market_data);

    REQUIRE(v_portf.price == Catch::Approx(2*v_call.price).epsilon(1e-12));
    REQUIRE(v_portf.delta == Catch::Approx(2*v_call.delta).epsilon(1e-12));
}

TEST_CASE("Portfolio with one long and short should cancell out", "[portfolio]") {

    const pricing::EuropeanOption call{pricing::OptionType::Call, 105.0, 0.75};
    

    const pricing::Portfolio portf{pricing::Position{call, +1.0}, pricing::Position{call, -1.0},};

    const pricing::Valuation v_portf = pricing::value(portf, market_data);


    REQUIRE(v_portf.price == 0.0);
    REQUIRE(v_portf.delta == 0.0);
}

TEST_CASE("Portfolio rejects invalid input data", "[portfolio]") {
    const pricing::EuropeanOption call{pricing::OptionType::Call, 105.0, 0.75};
    pricing::MarketData bad_market = market_data;

    SECTION("Invalid negative spot"){
        
        bad_market.spot = -2.0;
        REQUIRE_THROWS_AS(pricing::value(call, bad_market), std::invalid_argument);
    }
    SECTION("Infinite volatility"){
        bad_market.vol = std::numeric_limits<double>::infinity();
        REQUIRE_THROWS_AS(pricing::value(call, bad_market), std::invalid_argument);
    }
    SECTION("Negative Maturity"){
        const pricing::EuropeanOption call_bad{pricing::OptionType::Call, 105.0, -0.75};
        REQUIRE_THROWS_AS(pricing::value(call_bad, market_data), std::invalid_argument);
    }
    SECTION("Negative Strike"){
        const pricing::EuropeanOption call_bad{pricing::OptionType::Call, -105.0, 0.75};
        REQUIRE_THROWS_AS(pricing::value(call_bad, market_data), std::invalid_argument);
    }
    SECTION("Empty Portfolio and bad market"){
        const pricing::Portfolio empty{};
        bad_market.spot = -2.0;
        REQUIRE_THROWS_AS(pricing::value(empty, bad_market), std::invalid_argument);
    }
    SECTION("NaN quantity"){
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const pricing::Portfolio bad_portfolio{pricing::Position{call, nan}};
    REQUIRE_THROWS_AS(pricing::value(bad_portfolio, market_data), std::invalid_argument);
    }
    
}