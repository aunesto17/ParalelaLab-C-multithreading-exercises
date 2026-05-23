// EJERCICIO 3: Implementación paralela de la aproximación de Riemann Zeta
// COMPILACION: g++ -std=c++17 ejercicio03.cpp -pthread -o ejercicio03
// EJECUCION: ./ejercicio03

#include <iostream>
#include <vector>
#include <cmath>
#include <cstdint>
#include <thread>
#include <mutex>
#include <vector>

// version secuencial
double Riemann_Zeta(double s, uint64_t k) {
    double result = 0.0;
    for (uint64_t i = 1; i < k; i++) {
        for (uint64_t j = 1; j < k; j++) {
            // (2 * (i % 2) - 1) 1 para i impar, -1 para i par
            result += (2.0 * (i % 2) - 1.0) / std::pow(i + j, s);
        }
    }
    return result * std::pow(2.0, s);
}

template <
    typename index_t,
    typename value_t>
void dynamic_Parallel_Riemann(
    std::vector<value_t>& X,
    index_t n,
    index_t num_threads = 8,
    index_t chunk_size = 4) {
    // declare mutex and current lower index
    std::mutex mutex;
    index_t global_upper = n; // comenzamos del final

    auto dynamic_block_cyclic = [&] ( ) -> void {
        uint64_t lower = 0;
        // while there are still rows to compute
        while (lower < n) {
            uint64_t upper_bound, lower_bound;
            {
                std::lock_guard<std::mutex> lock_guard(mutex);
                if(global_upper == 0) break; 
                upper_bound = global_upper;
                lower_bound = (global_upper >= chunk_size) ? global_upper - chunk_size : 0;
                global_upper = lower_bound;
            } // liberamos al lock

            for (uint64_t k = lower_bound; k < upper_bound; k++) {
                X[k] = Riemann_Zeta(2.0, k); 
            }
        }
    };
    // business as usual
    std::vector<std::thread> threads;

    for (index_t id = 0; id < num_threads; id++) {
        threads.emplace_back(dynamic_block_cyclic);
    }

    for (auto& thread : threads) {
        thread.join();
    }
    
}



int main() {
    // rango de k
    const uint64_t n = 1000; 
    
    // guardar resultados
    std::vector<double> X(n);

    //for (uint64_t k = 0; k < n; k++) {
    //    X[k] = Riemann_Zeta(2.0, k); // converge a pi^2 / 6
    //
    
    dynamic_Parallel_Riemann(X, n);

    std::cout << "aprox para k=" << n - 1 << " is " << X[n - 1] << std::endl;
    std::cout << "valor esperado de (pi^2 / 6) es 1.64493 aprox" << std::endl;

    return 0;
}