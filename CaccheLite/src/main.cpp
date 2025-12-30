#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include "../include/CacheLite.hpp"

// Define a simple cache for String keys and Integer values
using CacheType = CacheLite<std::string, int>;

void worker_writer(CacheType& cache, int start_id, int count) {
    for (int i = 0; i < count; ++i) {
        std::string key = "user_" + std::to_string(start_id + i);
        int value = (start_id + i) * 10;
        
        cache.put(key, value);
        
        // Simulate some work
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void worker_reader(CacheType& cache, int start_id, int count) {
    for (int i = 0; i < count; ++i) {
        std::string key = "user_" + std::to_string(start_id + i);
        
        auto result = cache.get(key);
        if (result) {
            // Just for demo purposes, we usually wouldn't print inside a fast thread
            // std::cout << "Read found: " << key << " -> " << *result << "\n";
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

int main() {
    std::cout << "Starting CacheLite Demo...\n";
    
    // Create a cache with capacity of 5 items
    CacheType myCache(5);

    // 1. Basic Operations
    std::cout << "[Main] Populating initial data...\n";
    myCache.put("config_a", 100);
    myCache.put("config_b", 200);
    myCache.put("config_c", 300);

    // 2. Multithreaded Stress Test
    std::cout << "[Main] Launching worker threads...\n";
    std::vector<std::thread> threads;

    // Launch 2 writers and 2 readers
    threads.emplace_back(worker_writer, std::ref(myCache), 1, 10); // Writes user_1 to user_10
    threads.emplace_back(worker_writer, std::ref(myCache), 11, 10); // Writes user_11 to user_20
    threads.emplace_back(worker_reader, std::ref(myCache), 1, 20); // Reads user_1 to user_20
    threads.emplace_back(worker_reader, std::ref(myCache), 1, 20); 

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }
    
    std::cout << "[Main] Threads finished. Cache size: " << myCache.size() << "\n";

    // 3. Test LRU Eviction
    // We wrote 20 users + 3 configs, but capacity is 5. 
    // The cache should only hold the most recently accessed items.
    
    // 4. Persistence Test
    std::string snapshot_file = "cache_dump.txt";
    std::cout << "[Main] Saving snapshot to " << snapshot_file << "...\n";
    if (myCache.saveSnapshot(snapshot_file)) {
        std::cout << "[Main] Snapshot saved successfully.\n";
    } else {
        std::cerr << "[Error] Failed to save snapshot.\n";
    }

    std::cout << "[Main] Clearing cache via reload simulation...\n";
    CacheType newCache(5);
    newCache.loadSnapshot(snapshot_file);
    std::cout << "[Main] Loaded snapshot into new cache instance. Size: " << newCache.size() << "\n";

    // Verify content (peek to avoid changing order)
    auto val = newCache.peek("config_a"); // Likely evicted, should be nullopt
    if (!val) std::cout << "-> 'config_a' was evicted as expected (LRU).\n";
    
    return 0;
}