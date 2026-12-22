#include "pricing/strategies.h"
#include <stdexcept>
#include <cmath>



namespace pricing {        

    Portfolio make_bull_call_spread(double strike_low, double strike_high, double maturity){

        const EuropeanOption long_call{OptionType::Call, strike_low, maturity};
        const EuropeanOption short_call{OptionType::Call, strike_high, maturity};

        // Checks K>0 and T>=0 for both options. 
        validate(long_call);
        validate(short_call);

        // Validates the strike of the long is lower than the strike of the short. 
        if (!(strike_high > strike_low))
            throw std::invalid_argument("make_bull_call_spread: strike_high must be greater than strike_low");

        return Portfolio{
            Position{long_call, +1.0}, //long call
            Position{short_call, -1.0} //short call
        };
    };

    Portfolio make_bear_put_spread(double strike_low, double strike_high, double maturity){

        const EuropeanOption short_put{OptionType::Put, strike_low, maturity};
        const EuropeanOption long_put{OptionType::Put, strike_high, maturity};

        validate(short_put);
        validate(long_put);

        if (!(strike_high > strike_low))
            throw std::invalid_argument("make_bear_put_spread: strike_high must be greater than strike_low");

        return Portfolio{
            Position{short_put, -1.0}, //short put
            Position{long_put, +1.0} //long put
        };
    };

    Portfolio make_straddle(double strike, double maturity){
        const EuropeanOption long_call{OptionType::Call, strike, maturity};
        const EuropeanOption long_put{OptionType::Put, strike, maturity};

        validate(long_call);
        validate(long_put);

        return Portfolio{
            Position{long_call, +1.0},
            Position{long_put, +1.0}
        };
    };

    Portfolio make_butterfly(double strike_low, double strike_mid, double strike_high, double maturity){
        const EuropeanOption long_call_1{OptionType::Call, strike_low, maturity};
        const EuropeanOption short_call{OptionType::Call, strike_mid, maturity};
        const EuropeanOption long_call_2{OptionType::Call, strike_high, maturity};


        validate(long_call_1);
        validate(short_call);
        validate(long_call_2);

        if (!(strike_low < strike_mid && strike_mid < strike_high))
            throw std::invalid_argument("make_butterfly: strikes must be ordered as strike_low < strike_mid < strike_high");

        const double rel_tol = 1e-10;
        const double gap_low = strike_mid - strike_low;
        const double gap_high = strike_high - strike_mid;
        if (!(std::abs(gap_low - gap_high) <= rel_tol * strike_high))
            throw std::invalid_argument("make_butterfly: strikes must be equally spaced");

        return Portfolio{
            Position{long_call_1, +1.0},
            Position{short_call, -2.0},
            Position{long_call_2, +1.0}
        };
    };    

} // namespace pricing