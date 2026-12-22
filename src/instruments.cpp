#include "pricing/instruments.h"
#include "pricing/pricing.h"  // Black-Scholes kernel: BSParams, bs_call, delta_call, ...

#include <cmath>
#include <stdexcept>
#include <variant>

namespace pricing {

    // Internal helpers, visible only in this file.
    namespace {

        // Translates (contract + market) into the kernel's single-option parameters.
        // This is the only place that knows how BSParams is laid out, so if a field
        // is added to BSParams, only this function needs updating.
        BSParams make_bs_params(const EuropeanOption& option, const MarketData& market) {
            BSParams p{};
            p.spot   = market.spot;
            p.strike = option.strike;
            p.rate   = market.rate;
            p.vol    = market.vol;
            p.time   = option.maturity;
            p.q      = market.q;
            return p;
        }

        // One overload per instrument type. Deliberately NOT named "value":
        // see the comment in value(const Instrument&, ...) below.
        Valuation value_impl(const EuropeanOption& option, const MarketData& market) {
            const BSParams p = make_bs_params(option, market);

            switch (option.type) {
                case OptionType::Call: return Valuation{bs_call(p), delta_call(p)};
                case OptionType::Put:  return Valuation{bs_put(p),  delta_put(p)};
            }
            // Only reachable if an invalid value was cast into OptionType.
            // Also silences "control reaches end of non-void function" (-Werror).
            throw std::invalid_argument("EuropeanOption: unknown option type");
        }

    }  // namespace

    void validate(const MarketData& market) {
        // !(x > 0) instead of (x <= 0) so that NaN is rejected too.
        if (!(market.spot > 0.0) || !std::isfinite(market.spot))
            throw std::invalid_argument("MarketData: spot must be finite and > 0");
        if (!(market.vol >= 0.0) || !std::isfinite(market.vol))
            throw std::invalid_argument("MarketData: vol must be finite and >= 0");
        // Rates can be negative, they only need to be finite.
        if (!std::isfinite(market.rate))
            throw std::invalid_argument("MarketData: rate must be finite");
        if (!std::isfinite(market.q))
            throw std::invalid_argument("MarketData: dividend yield q must be finite");
    }

    void validate(const EuropeanOption& option) {
        if (!(option.strike > 0.0) || !std::isfinite(option.strike))
            throw std::invalid_argument("EuropeanOption: strike must be finite and > 0");
        if (!(option.maturity >= 0.0) || !std::isfinite(option.maturity))
            throw std::invalid_argument("EuropeanOption: maturity must be finite and >= 0");
    }
    Valuation value(const EuropeanOption& option, const MarketData& market) {
        validate(market);
        validate(option);
        return value_impl(option, market);
    }

    Valuation value(const Instrument& instrument, const MarketData& market) {
        validate(market);

        // std::visit looks at which type the variant currently holds and calls the
        // lambda with that concrete object (here, a const EuropeanOption&).
        //
        // The lambda calls value_impl, NOT value, on purpose. If it called value()
        // and a new type were added to Instrument without its own overload, the
        // compiler would silently convert it back into an Instrument and call this
        // same function again -> infinite recursion at runtime. value_impl has no
        // Instrument overload, so a missing type is a compile error instead.
        return std::visit(
            [&market](const auto& inst) {
                validate(inst);
                return value_impl(inst, market);
            },
            instrument);
    }

}  // namespace pricing
