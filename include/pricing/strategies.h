#pragma once
#include "pricing/portfolio.h"

namespace pricing {


    // Builds a bull call spread: long call at strike low, short call at strike high, both with the same maturity. 
    Portfolio make_bull_call_spread(double strike_low, double strike_high, double maturity);

    Portfolio make_bear_put_spread(double strike_low, double strike_high, double maturity);
    Portfolio make_straddle(double strike, double maturity);

    Portfolio make_butterfly(double strike_low, double strike_mid, double strike_high, double maturity);



} // namespace pricing