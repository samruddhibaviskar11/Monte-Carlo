/*
 * Monte Carlo European Option Pricing with C++20
 * 
 * Features:
 * - Geometric Brownian Motion for asset price simulation
 * - Antithetic Variates for variance reduction
 * - Multithreading using std::async
 * - Thread-local random number generators (std::mt19937_64)
 * - Computation of option price, standard error, and execution time
 */

#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <chrono>
#include <future>
#include <algorithm>
#include <iomanip>
#include <numeric>

// ============================================================================
// Option Parameters Structure
// ============================================================================
struct OptionParams {
    double S0;          // Initial stock price
    double K;           // Strike price
    double r;           // Risk-free rate
    double sigma;       // Volatility
    double T;           // Time to maturity (years)
    
    OptionParams(double spot, double strike, double rate, double vol, double maturity)
        : S0(spot), K(strike), r(rate), sigma(vol), T(maturity) {}
};

// ============================================================================
// Option Type Enum
// ============================================================================
enum class OptionType {
    Call,
    Put
};

// ============================================================================
// Simulation Result Structure
// ============================================================================
struct SimulationResult {
    double price;           // Option price
    double standardError;   // Standard error of the estimate
    double executionTime;   // Execution time in milliseconds
    size_t numPaths;        // Number of simulation paths
};

// ============================================================================
// Monte Carlo Option Pricer Class
// ============================================================================
class MonteCarloOptionPricer {
private:
    OptionParams params_;
    size_t numPaths_;
    size_t numThreads_;
    
    // Thread-local random number generator
    static thread_local std::mt19937_64 rng_;
    static thread_local std::normal_distribution<double> normalDist_;
    
    /**
     * Simulate a single path using Geometric Brownian Motion
     * Returns the terminal stock price
     */
    double simulatePath() const {
        // Get a standard normal random variable
        double Z = normalDist_(rng_);
        
        // Geometric Brownian Motion formula:
        // S_T = S_0 * exp((r - 0.5*sigma^2)*T + sigma*sqrt(T)*Z)
        double drift = (params_.r - 0.5 * params_.sigma * params_.sigma) * params_.T;
        double diffusion = params_.sigma * std::sqrt(params_.T) * Z;
        
        return params_.S0 * std::exp(drift + diffusion);
    }
    
    /**
     * Calculate payoff for a given option type and terminal stock price
     */
    double calculatePayoff(double terminalPrice, OptionType type) const {
        switch (type) {
            case OptionType::Call:
                return std::max(terminalPrice - params_.K, 0.0);
            case OptionType::Put:
                return std::max(params_.K - terminalPrice, 0.0);
            default:
                return 0.0;
        }
    }
    
    /**
     * Run Monte Carlo simulation for a chunk of paths
     * Uses Antithetic Variates for variance reduction
     */
    std::vector<double> runSimulationChunk(size_t numPaths, OptionType type) const {
        std::vector<double> payoffs;
        payoffs.reserve(numPaths);
        
        // Process paths in pairs for antithetic variates
        for (size_t i = 0; i < numPaths / 2; ++i) {
            // Generate standard normal random variable
            double Z = normalDist_(rng_);
            
            // Calculate drift and diffusion components
            double drift = (params_.r - 0.5 * params_.sigma * params_.sigma) * params_.T;
            double diffusion = params_.sigma * std::sqrt(params_.T);
            
            // Original path
            double S_T1 = params_.S0 * std::exp(drift + diffusion * Z);
            double payoff1 = calculatePayoff(S_T1, type);
            payoffs.push_back(payoff1);
            
            // Antithetic path (use -Z instead of Z)
            double S_T2 = params_.S0 * std::exp(drift + diffusion * (-Z));
            double payoff2 = calculatePayoff(S_T2, type);
            payoffs.push_back(payoff2);
        }
        
        return payoffs;
    }
    
public:
    /**
     * Constructor
     * @param params Option parameters
     * @param numPaths Number of simulation paths (will be rounded to nearest even number)
     * @param numThreads Number of threads for parallel execution
     */
    MonteCarloOptionPricer(const OptionParams& params, size_t numPaths, size_t numThreads = 0)
        : params_(params), numPaths_(numPaths), numThreads_(numThreads) {
        
        // Ensure numPaths is even for antithetic variates
        if (numPaths_ % 2 != 0) {
            numPaths_++;
        }
        
        // Default to hardware concurrency if not specified
        if (numThreads_ == 0) {
            numThreads_ = std::thread::hardware_concurrency();
            if (numThreads_ == 0) numThreads_ = 4; // Fallback
        }
    }
    
    /**
     * Price the option using Monte Carlo simulation
     * @param type Option type (Call or Put)
     * @return Simulation result with price, standard error, and execution time
     */
    SimulationResult price(OptionType type) {
        auto startTime = std::chrono::high_resolution_clock::now();
        
        // Distribute paths across threads
        size_t pathsPerThread = numPaths_ / numThreads_;
        size_t remainingPaths = numPaths_ % numThreads_;
        
        // Launch asynchronous tasks
        std::vector<std::future<std::vector<double>>> futures;
        futures.reserve(numThreads_);
        
        for (size_t i = 0; i < numThreads_; ++i) {
            size_t chunkSize = pathsPerThread;
            if (i < remainingPaths) {
                chunkSize++; // Distribute remaining paths
            }
            
            // Ensure chunk size is even for antithetic variates
            if (chunkSize % 2 != 0 && i < numThreads_ - 1) {
                chunkSize++;
            }
            
            // Launch async task
            futures.push_back(std::async(std::launch::async, 
                [this, chunkSize, type]() {
                    // Initialize thread-local RNG with unique seed
                    static thread_local bool initialized = false;
                    if (!initialized) {
                        std::random_device rd;
                        rng_.seed(rd() + std::hash<std::thread::id>{}(std::this_thread::get_id()));
                        initialized = true;
                    }
                    return runSimulationChunk(chunkSize, type);
                }
            ));
        }
        
        // Collect results from all threads
        std::vector<double> allPayoffs;
        allPayoffs.reserve(numPaths_);
        
        for (auto& future : futures) {
            std::vector<double> payoffs = future.get();
            allPayoffs.insert(allPayoffs.end(), payoffs.begin(), payoffs.end());
        }
        
        // Calculate statistics
        double sumPayoffs = std::accumulate(allPayoffs.begin(), allPayoffs.end(), 0.0);
        double meanPayoff = sumPayoffs / allPayoffs.size();
        
        // Calculate variance
        double sumSquaredDiff = 0.0;
        for (double payoff : allPayoffs) {
            double diff = payoff - meanPayoff;
            sumSquaredDiff += diff * diff;
        }
        double variance = sumSquaredDiff / (allPayoffs.size() - 1);
        
        // Discount the mean payoff to present value
        double optionPrice = meanPayoff * std::exp(-params_.r * params_.T);
        
        // Calculate standard error
        double standardError = std::sqrt(variance / allPayoffs.size()) * std::exp(-params_.r * params_.T);
        
        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        
        return SimulationResult{
            optionPrice,
            standardError,
            static_cast<double>(duration.count()),
            allPayoffs.size()
        };
    }
    
    /**
     * Get Black-Scholes analytical price for comparison
     */
    double getBlackScholesPrice(OptionType type) const {
        double d1 = (std::log(params_.S0 / params_.K) + 
                    (params_.r + 0.5 * params_.sigma * params_.sigma) * params_.T) / 
                    (params_.sigma * std::sqrt(params_.T));
        double d2 = d1 - params_.sigma * std::sqrt(params_.T);
        
        // Standard normal CDF approximation
        auto normalCDF = [](double x) {
            return 0.5 * std::erfc(-x / std::sqrt(2.0));
        };
        
        if (type == OptionType::Call) {
            return params_.S0 * normalCDF(d1) - 
                   params_.K * std::exp(-params_.r * params_.T) * normalCDF(d2);
        } else {
            return params_.K * std::exp(-params_.r * params_.T) * normalCDF(-d2) - 
                   params_.S0 * normalCDF(-d1);
        }
    }
};

// Initialize thread-local static members
thread_local std::mt19937_64 MonteCarloOptionPricer::rng_(std::random_device{}());
thread_local std::normal_distribution<double> MonteCarloOptionPricer::normalDist_(0.0, 1.0);

// ============================================================================
// Helper Functions
// ============================================================================

void printResult(const std::string& optionName, const SimulationResult& result, 
                 double analyticalPrice) {
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << optionName << " Option Results\n";
    std::cout << std::string(70, '=') << "\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Monte Carlo Price:     $" << result.price << "\n";
    std::cout << "Standard Error:         $" << result.standardError << "\n";
    std::cout << "95% Confidence Interval: [$" 
              << result.price - 1.96 * result.standardError << ", $"
              << result.price + 1.96 * result.standardError << "]\n";
    std::cout << "Black-Scholes Price:   $" << analyticalPrice << "\n";
    std::cout << "Absolute Error:        $" << std::abs(result.price - analyticalPrice) << "\n";
    std::cout << "Relative Error:         " 
              << std::setprecision(4)
              << (std::abs(result.price - analyticalPrice) / analyticalPrice * 100.0) << "%\n";
    std::cout << "Number of Paths:        " << result.numPaths << "\n";
    std::cout << "Execution Time:         " << result.executionTime << " ms\n";
    std::cout << std::string(70, '=') << "\n";
}

// ============================================================================
// Main Function
// ============================================================================

int main() {
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║      Monte Carlo European Option Pricing - C++20                  ║\n";
    std::cout << "║      with Antithetic Variates and Multithreading                  ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════════════╝\n";
    
    // Option parameters
    double S0 = 100.0;      // Initial stock price
    double K = 100.0;       // Strike price (at-the-money)
    double r = 0.05;        // Risk-free rate (5%)
    double sigma = 0.20;    // Volatility (20%)
    double T = 1.0;         // Time to maturity (1 year)
    
    OptionParams params(S0, K, r, sigma, T);
    
    // Simulation parameters
    size_t numPaths = 1'000'000;  // 1 million paths
    size_t numThreads = std::thread::hardware_concurrency();
    
    std::cout << "\nOption Parameters:\n";
    std::cout << std::string(70, '-') << "\n";
    std::cout << "Spot Price (S0):        $" << S0 << "\n";
    std::cout << "Strike Price (K):       $" << K << "\n";
    std::cout << "Risk-Free Rate (r):      " << (r * 100) << "%\n";
    std::cout << "Volatility (σ):          " << (sigma * 100) << "%\n";
    std::cout << "Time to Maturity (T):    " << T << " year(s)\n";
    std::cout << std::string(70, '-') << "\n";
    
    std::cout << "\nSimulation Parameters:\n";
    std::cout << std::string(70, '-') << "\n";
    std::cout << "Number of Paths:         " << numPaths << "\n";
    std::cout << "Number of Threads:       " << numThreads << "\n";
    std::cout << "Variance Reduction:      Antithetic Variates\n";
    std::cout << std::string(70, '-') << "\n";
    
    // Create pricer
    MonteCarloOptionPricer pricer(params, numPaths, numThreads);
    
    // Price Call Option
    std::cout << "\n>> Pricing European Call Option...\n";
    SimulationResult callResult = pricer.price(OptionType::Call);
    double bsCallPrice = pricer.getBlackScholesPrice(OptionType::Call);
    printResult("European Call", callResult, bsCallPrice);
    
    // Price Put Option
    std::cout << "\n>> Pricing European Put Option...\n";
    SimulationResult putResult = pricer.price(OptionType::Put);
    double bsPutPrice = pricer.getBlackScholesPrice(OptionType::Put);
    printResult("European Put", putResult, bsPutPrice);
    
    // Verify Put-Call Parity
    std::cout << "\nPut-Call Parity Verification:\n";
    std::cout << std::string(70, '-') << "\n";
    double putCallDiff = callResult.price - putResult.price;
    double theoreticalDiff = S0 - K * std::exp(-r * T);
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "C - P (Monte Carlo):     $" << putCallDiff << "\n";
    std::cout << "S0 - K*e^(-rT) (Theory): $" << theoreticalDiff << "\n";
    std::cout << "Difference:              $" << std::abs(putCallDiff - theoreticalDiff) << "\n";
    std::cout << std::string(70, '-') << "\n";
    
    std::cout << "\n✓ Simulation complete!\n\n";
    
    return 0;
}
