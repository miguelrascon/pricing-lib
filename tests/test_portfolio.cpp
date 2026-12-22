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