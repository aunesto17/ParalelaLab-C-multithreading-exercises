// EJERCICIO 4: Metodo Join() personalizado
// COMPILACION: g++ -std=c++17 ejercicio04.cpp -pthread -o ejercicio04
// EJECUCION: ./ejercicio04

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>

int main () {
    bool done = false;
    std::mutex m;
    std::condition_variable c;

    auto child = [&] () -> void {
        std::cout << "child" << std::endl;
        {
            std::lock_guard<std::mutex> lock(m);
            done = true;
        }
        c.notify_one();
    };

    std::thread thread(child);
    thread.detach();

    {
        std::unique_lock<std::mutex> lock(m);    
        c.wait(lock, [&](){ return done; }); // main thread sleeps
    }
    std::cout << "parent" << std::endl;
    return 0;
}