#include <iostream>
#include <vector>
#include <cmath>
#include <cstdint>
#include <thread>
#include <mutex>
#include <algorithm>
#include <chrono>

// version secuencial
double Riemann_Zeta(double s, uint64_t k) {
    if (k == 0) return 0.0; 
    double result = 0.0;
    for (uint64_t i = 1; i < k; i++) {
        for (uint64_t j = 1; j < k; j++) {
            result += (2.0 * (i % 2) - 1.0) / std::pow(i + j, s);
        }
    }
    return result * std::pow(2.0, s);
}

// 1. STATIC BLOCK DISTRIBUTION
void static_block(std::vector<double>& X, uint64_t n, uint64_t num_threads) {
    auto block = [&](uint64_t id) {
        uint64_t chunk = (n + num_threads - 1) / num_threads;
        uint64_t lower = id * chunk;
        uint64_t upper = std::min(lower + chunk, n);
        for (uint64_t k = lower; k < upper; k++) {
            X[k] = Riemann_Zeta(2.0, k);
        }
    };
    std::vector<std::thread> threads;
    for (uint64_t id = 0; id < num_threads; id++) threads.emplace_back(block, id);
    for (auto& t : threads) t.join();
}

// 2. STATIC CYCLIC DISTRIBUTION
void static_cyclic(std::vector<double>& X, uint64_t n, uint64_t num_threads) {
    auto cyclic = [&](uint64_t id) {
        for (uint64_t k = id; k < n; k += num_threads) {
            X[k] = Riemann_Zeta(2.0, k);
        }
    };
    std::vector<std::thread> threads;
    for (uint64_t id = 0; id < num_threads; id++) threads.emplace_back(cyclic, id);
    for (auto& t : threads) t.join();
}

// 3. DYNAMIC DISTRIBUTION
void dynamic_cyclic(std::vector<double>& X, uint64_t n, uint64_t num_threads, uint64_t chunk_size) {
    std::mutex mutex;
    uint64_t global_lower = 0;
    auto dynamic = [&]() {
        uint64_t lower = 0;
        while (lower < n) {
            {
                std::lock_guard<std::mutex> lock(mutex);
                lower = global_lower;
                global_lower += chunk_size;
            }
            uint64_t upper = std::min(lower + chunk_size, n);
            for (uint64_t k = lower; k < upper; k++) {
                X[k] = Riemann_Zeta(2.0, k);
            }
        }
    };
    std::vector<std::thread> threads;
    for (uint64_t id = 0; id < num_threads; id++) threads.emplace_back(dynamic);
    for (auto& t : threads) t.join();
}

// 4. REVERSE DYNAMIC DISTRIBUTION
void reverse_dynamic(std::vector<double>& X, uint64_t n, uint64_t num_threads, uint64_t chunk_size) {
    std::mutex mutex;
    uint64_t global_upper = n; 
    auto reverse = [&]() {
        while (true) {
            uint64_t upper_bound, lower_bound;
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (global_upper == 0) break; 
                upper_bound = global_upper;
                lower_bound = (global_upper > chunk_size) ? global_upper - chunk_size : 0;
                global_upper = lower_bound; 
            }
            for (uint64_t k = lower_bound; k < upper_bound; k++) {
                X[k] = Riemann_Zeta(2.0, k);
            }
        }
    };
    std::vector<std::thread> threads;
    for (uint64_t id = 0; id < num_threads; id++) threads.emplace_back(reverse);
    for (auto& t : threads) t.join();
}

// Helper to run and time a function
template <typename Func>
void run_experiment(std::string name, Func f, std::vector<double>& X) {
    std::fill(X.begin(), X.end(), 0.0); // Reset vector
    auto start = std::chrono::high_resolution_clock::now();
    
    f(); // Run the scheduling strategy
    
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;
    std::cout << name << " took: " << duration.count() << " seconds.\n";
}

int main() {
    const uint64_t n = 3000; 
    const uint64_t num_threads = 8;
    std::vector<double> X(n);

    std::cout << "n=" << n << " con " << num_threads << " threads...\n\n";

    run_experiment("1. Static Block", [&]() { static_block(X, n, num_threads); }, X);
    run_experiment("2. Static Cyclic", [&]() { static_cyclic(X, n, num_threads); }, X);
    run_experiment("3. Dynamic (Chunk=4)", [&]() { dynamic_cyclic(X, n, num_threads, 4); }, X);
    run_experiment("4. Reverse Dynamic (Chunk=4)", [&]() { reverse_dynamic(X, n, num_threads, 4); }, X);

    return 0;
}