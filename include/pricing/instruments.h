#pragma once

#include <variant>

namespace pricing {

    // Market state for one underlying, shared by every instrument priced on it
    struct MarketData{
        double spot; // S (>0)
        double rate; // r continuously compounded (might be negative)
        double vol; // sigma annualiseed (>=0)
        double q = 0.0; // continuous dividend yield. (finite)
    };

    // Instrument types
    enum class OptionType {Call, Put }; 

    //Only the contract info, so it can be evaluated with different market data. 
    //European option, only exercise at maturity
    struct EuropeanOption{
        OptionType type;
        double strike; // (K>0)
        double maturity; // (T>=0) years
    };

    // Every instrument the library can price. To add one: define its struct above and add it to this list.
    using Instrument = std::variant<EuropeanOption>;

    // Valuation result for one instrument: price and delta. More greeks to be added later.
    struct Valuation{
        double price = 0.0;
        double delta = 0.0;
    };

    //Validation functions for the library's inputs. 
    void validate(const MarketData&);
    void validate(const EuropeanOption&);

    // Valuation functions for the library's instruments. 
    Valuation value(const EuropeanOption&, const MarketData&);
    Valuation value(const Instrument&, const MarketData&);

} // namespace pricing
