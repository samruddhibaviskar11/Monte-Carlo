# Monte Carlo European Option Pricing (C++20)

## Overview
This project estimates the price of European Call and Put options using Monte Carlo simulation, a powerful technique for modeling uncertainty. It is implemented in modern C++20 and leverages advanced features for speed and accuracy.

---

## What is Monte Carlo Simulation?
Monte Carlo simulation is a method for estimating the outcome of uncertain processes by running many random experiments. In finance, it is used to predict prices or values that depend on random market movements.

## What is a European Option?
A European option is a financial contract that gives the holder the right (but not the obligation) to buy (Call) or sell (Put) an asset at a fixed price (the strike) on a specific future date.

## What is Geometric Brownian Motion?
Geometric Brownian Motion (GBM) is a mathematical model used to describe how stock prices move over time. It assumes prices change randomly but with a certain average direction (drift) and randomness (volatility).

---

## Project Features
- **Monte Carlo Simulation**: Estimates option prices by simulating millions of possible future asset price paths.
- **Geometric Brownian Motion**: Models the random evolution of asset prices.
- **Antithetic Variates**: Uses a variance reduction technique to improve accuracy by simulating both a random scenario and its opposite.
- **Multithreading with std::async**: Runs simulations in parallel across multiple CPU cores for faster results.
- **Thread-local Random Number Generators**: Ensures each thread has its own independent random number generator for correct and reproducible randomness.
- **Computation of Price, Standard Error, and Execution Time**: Outputs the estimated price, the uncertainty of the estimate, and how long the simulation took.
- **Black-Scholes Analytical Comparison**: Compares the simulation result with the exact mathematical solution for European options.
- **Put-Call Parity Check**: Verifies the relationship between call and put prices for consistency.
- **Clean Object-Oriented Design**: Uses C++ classes and structs for clarity and maintainability.
- **Well-Commented Code**: Every major step and formula is explained in the code.

---

## How It Works
1. **Set Option Parameters**: Choose the initial stock price, strike price, risk-free rate, volatility, and time to maturity.
2. **Simulate Asset Paths**: For each simulation, generate a possible future price using Geometric Brownian Motion.
3. **Calculate Payoff**: For each simulated price, compute the payoff of the option (how much money you would make).
4. **Variance Reduction**: For every random scenario, also simulate its opposite to reduce noise.
5. **Parallel Execution**: Split the work across all available CPU cores for speed.
6. **Aggregate Results**: Average the payoffs, discount to present value, and compute the standard error.
7. **Compare with Black-Scholes**: Show the analytical price for reference.
8. **Check Put-Call Parity**: Ensure the results are consistent with financial theory.

---

## Example Output
```
Monte Carlo Price:     $10.450
Standard Error:        $0.032
95% Confidence Interval: [$10.387, $10.513]
Black-Scholes Price:   $10.450
Absolute Error:        $0.000
Relative Error:        0.00%
Number of Paths:       1000000
Execution Time:        350 ms
```

---

## How to Build and Run
1. **Requirements**: C++20 compatible compiler (GCC, Clang, or MSVC)
2. **Build**:
   - GCC/Clang:  
     `g++ -std=c++20 -O3 -pthread monte_carlo_options.cpp -o monte_carlo_options`
   - MSVC:  
     `cl /std:c++20 /O2 /EHsc monte_carlo_options.cpp`
3. **Run**:
   - Linux/macOS: `./monte_carlo_options`
   - Windows: `monte_carlo_options.exe`

---

## File Structure
- `monte_carlo_options.cpp` — Main C++ source file with all logic and comments
- `README.md` — This documentation

---

## Why Use This Project?
- Learn how Monte Carlo methods are applied in finance
- See modern C++20 features in action (multithreading, random numbers, OOP)
- Understand variance reduction and performance optimization
- Compare simulation results with analytical solutions

---

## License
This project is provided for educational purposes.
