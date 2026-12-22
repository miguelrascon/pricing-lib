# C++ Derivatives Pricing Library

![CI](https://github.com/miguelrascon/pricing-lib/actions/workflows/ci.yml/badge.svg)

A C++17 quantitative finance library. It currently prices European options with the Black-Scholes closed form and combines them into portfolios and option strategies.

This is a learning project developed alongside a Master's programme in quantitative finance. Next steps: the remaining Greeks, implied volatility, Black-76 and digital options; later, binomial trees, Monte Carlo and PDE solvers.

## Features

| Layer | What it does |
|---|---|
| Black-Scholes kernel | Price and delta of European calls and puts, with a continuous dividend yield `q` |
| Instruments | `EuropeanOption` valued against a `MarketData`; `Instrument` is a `std::variant`, open to new types |
| Portfolio | Any list of long and short positions, valued as the quantity-weighted sum |
| Strategies | Bull call spread, bear put spread, straddle, butterfly |

- Input validation (`std::invalid_argument` for out-of-domain or non-finite parameters).
- Degenerate cases handled: at expiry (`T = 0`) and zero volatility (`σ = 0`).
- Tests against Hull's reference values, payoffs at expiry, put-call parity, no-arbitrage bounds and finite-difference deltas.

## Project structure

```
include/pricing/   Public headers
  math.h           Normal pdf and cdf
  pricing.h        Black-Scholes kernel
  instruments.h    MarketData, EuropeanOption, Instrument, Valuation
  portfolio.h      Position, Portfolio
  strategies.h     Strategy builders
src/               Library implementation + example app (main.cpp)
tests/             Unit tests (Catch2)
```

Each layer uses only the ones below it: strategies → portfolio → instruments → kernel.

## Build and test

Requirements: CMake ≥ 3.14 and a C++17 compiler (GCC, Clang or MSVC). Catch2 is downloaded automatically.

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Optional: `-DPRICING_WARNINGS_AS_ERRORS=ON` treats compiler warnings as errors (used in CI).

## Usage

Value an option, build a strategy and combine them in one portfolio:

```cpp
#include "pricing/strategies.h"

// spot, rate, vol, dividend yield
pricing::MarketData market{100.0, 0.05, 0.2, 0.015};

// type, strike, maturity in years
pricing::EuropeanOption put{pricing::OptionType::Put, 105.0, 0.75};
pricing::Valuation v = pricing::value(put, market);  // price 8.0871, delta -0.5116

// strike_low, strike_high, maturity
pricing::Portfolio book = pricing::make_bull_call_spread(95.0, 105.0, 0.75);
book.push_back(pricing::Position{put, -2.0});        // short two puts

pricing::Valuation total = pricing::value(book, market);  // price -11.1032, delta 1.2415
```

The Black-Scholes functions can also be called directly:

```cpp
#include "pricing/pricing.h"

// spot, strike, rate, vol, time (dividend yield defaults to 0)
pricing::BSParams p{100.0, 100.0, 0.05, 0.2, 1.0};
double call  = pricing::bs_call(p);     // 10.4506
double delta = pricing::delta_call(p);  // 0.6368
```

## References

- J. Hull, *Options, Futures, and Other Derivatives*.

## Author

Miguel Rascón Ramiro (miguelrasconramiro@gmail.com)
