#pragma once
#include "pricing/instruments.h"
#include <vector>

namespace pricing {

    // one holding in a portfolio: an instrument and how many units of it. 
    // quantity >0  = long, quantity <0 short, 0 is allowed (no exposure)
    struct Position {
        Instrument instrument;
        double quantity;
    };

    // Portfolio is a list of positions. Legs can be added dynamically with push_back. 
    using Portfolio = std::vector<Position>;

    // Value of a portfolio = sum over positions of quantity * value(instrument).
    Valuation value(const Portfolio& portfolio, const MarketData& market);

} // namespace pricing