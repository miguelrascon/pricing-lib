#include "pricing/portfolio.h"
#include <cmath>
#include <stdexcept>


namespace pricing {

    // Value of a portfolio: sum over positions of quantity * value(instrument).
    //
    // Pricing and Greeks are linear in the positions, so the portfolio value is
    // the quantity-weighted sum of each instrument's value. This holds for price
    // and for every Greek (delta now, gamma/vega later).
    Valuation value(const Portfolio& portfolio, const MarketData& market) {
        // Validate once up front so a bad input fails early with a clear message.
        validate(market);

        Valuation total;  // starts at {0, 0}: also the value of an empty portfolio

        for (const Position& pos : portfolio) {
            // Dispatches to the right instrument type via the variant overload.

        if (!std::isfinite(pos.quantity))
                throw std::invalid_argument("Position: quantity must be finite");

            const Valuation v = value(pos.instrument, market);

            total.price += pos.quantity * v.price;
            total.delta += pos.quantity * v.delta;
        }
        return total;
    }

}  // namespace pricing
