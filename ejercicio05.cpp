// EJERCICIO 5: Metodo Join() con one-shot synchronization
// COMPILACION: g++ -std=c++17 ejercicio05.cpp -pthread -o ejercicio05
// EJECUCION: ./ejercicio05

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>

int main () {
    std::promise<void> promise;
    std::future<void> future = promise.get_future();

    auto child = [&] () -> void {
        std::cout << "child" << std::endl;
        promise.set_value(); // listo
    };

    std::thread thread(child);
    thread.detach();
    future.get(); // thread sleeps
    std::cout << "parent" << std::endl;
    return 0;   
}