#pragma once
#include "pricing/portfolio.h"

namespace pricing {


    // Builds a bull call spread: long call at strike low, short call at strike high, both with the same maturity. 
    // Wins money when spot stays between strike low nad strike high (better when it close to strike high)
    // Throws std::invalid_argument unless 0 < strike_low < strike_high and maturity >= 0
    // (all finite).
    Portfolio make_bull_call_spread(double strike_low, double strike_high, double maturity);

     // Builds a bear call spread: short put at strike low, long put at strike high, both with the same maturity. 
     // Wins money when spot stays between strike low nad strike high (better when it close to strike low)
     // Throws std::invalid_argument unless 0 < strike_low < strike_high and maturity >= 0
    // (all finite).
    Portfolio make_bear_put_spread(double strike_low, double strike_high, double maturity);

    // Builds a straddle: long call an long put at same strike
    // Benefits from large moves in either direction. Payoff at expiry: |S - strike|.
    Portfolio make_straddle(double strike, double maturity);

    // Builds a butterfly: long call at strike low, 2 short calls at strike middle and long call at strike high. 
    // Wins money when S stays close to strike mid.
    // The payoff is 0 below strike_low and above strike_high.
    Portfolio make_butterfly(double strike_low, double strike_mid, double strike_high, double maturity);



} // namespace pricing