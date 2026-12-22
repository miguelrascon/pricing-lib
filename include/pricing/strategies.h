#pragma once
#include "pricing/portfolio.h"

namespace pricing {


    // Builds a bull call spread: long call at strike low, short call at strike high, both with the same maturity. 
    Portfolio make_bull_call_spread(double strike_low, double strike_high, double maturity);

     // Builds a bear call spread: long put at strike low, short put at strike high, both with the same maturity. 
    Portfolio make_bear_put_spread(double strike_low, double strike_high, double maturity);

    // Builds a straddle: long call an long put at same strike
    Portfolio make_straddle(double strike, double maturity);

    // Builds a butterfly: long call at strike low, 2 short calls at strike middle and long call at strike high. 
    Portfolio make_butterfly(double strike_low, double strike_mid, double strike_high, double maturity);



} // namespace pricing