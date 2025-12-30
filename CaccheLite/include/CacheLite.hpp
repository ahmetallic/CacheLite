#ifndef CACHELITE_HPP
#define CACHELITE_HPP

#include <iostream>
#include <unordered_map>
#include <list>
#include <shared_mutex>
#include <mutex>
#include <optional>
#include <fstream>
#include <string>
#include <filesystem>

// Template class for a thread-safe LRU Cache
template <typename Key, typename Value>
class CacheLite {
public:
    // Constructor: defined capacity
    explicit CacheLite(size_t capacity) : capacity_(capacity) {}

    // 1. Thread-Safe "Put" Operation
    void put(const Key& key, const Value& value) {
        // Unique lock for exclusive write access
        std::unique_lock<std::shared_mutex> lock(mutex_);

        // If key exists, update value and move to front (most recently used)
        auto it = cache_map_.find(key);
        if (it != cache_map_.end()) {
            lru_list_.erase(it->second);
            lru_list_.push_front({key, value});
            cache_map_[key] = lru_list_.begin();
            return;
        }

        // If capacity is full, evict the least recently used item (back of list)
        if (cache_map_.size() >= capacity_) {
            auto last = lru_list_.end();
            last--; // Point to the last element
            cache_map_.erase(last->first); // Remove from map
            lru_list_.pop_back(); // Remove from list
        }

        // Insert new item at the front
        lru_list_.push_front({key, value});
        cache_map_[key] = lru_list_.begin();
    }

    // 2. Thread-Safe "Get" Operation
    // Returns std::optional to handle "not found" cases cleanly
    std::optional<Value> get(const Key& key) {
        // We need a write lock here because "Get" modifies the LRU order (moves item to front)
        std::unique_lock<std::shared_mutex> lock(mutex_);

        auto it = cache_map_.find(key);
        if (it == cache_map_.end()) {
            return std::nullopt;
        }

        // Move the accessed item to the front of the list
        lru_list_.splice(lru_list_.begin(), lru_list_, it->second);
        
        return it->second->second;
    }

    // 3. Thread-Safe "Peek" (Does not update LRU order)
    // Allows shared access (multiple readers allowed)
    std::optional<Value> peek(const Key& key) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        
        auto it = cache_map_.find(key);
        if (it == cache_map_.end()) {
            return std::nullopt;
        }
        return it->second->second;
    }

    // 4. Persistence: Save Snapshot
    // Simple serialization: Key Value per line
    bool saveSnapshot(const std::string& filename) {
        std::shared_lock<std::shared_mutex> lock(mutex_); // Read lock only
        std::ofstream outFile(filename);
        if (!outFile.is_open()) return false;

        // Iterate from back (least recent) to front (most recent) 
        // to preserve approximate order on reload, or just dump all.
        for (const auto& pair : lru_list_) {
            outFile << pair.first << " " << pair.second << "\n";
        }
        return true;
    }

    // 5. Persistence: Load Snapshot
    bool loadSnapshot(const std::string& filename) {
        std::unique_lock<std::shared_mutex> lock(mutex_); // Write lock
        std::ifstream inFile(filename);
        if (!inFile.is_open()) return false;

        Key k;
        Value v;
        // Clear current cache before loading? 
        // For this implementation, we will merge or overwrite.
        while (inFile >> k >> v) {
            // Internal put logic without re-locking
            // We duplicate logic here to avoid deadlock by calling public put() recursively
            // Reuse the logic:
            auto it = cache_map_.find(k);
            if (it != cache_map_.end()) {
                lru_list_.erase(it->second);
            } else if (cache_map_.size() >= capacity_) {
                auto last = lru_list_.end();
                last--;
                cache_map_.erase(last->first);
                lru_list_.pop_back();
            }
            lru_list_.push_front({k, v});
            cache_map_[k] = lru_list_.begin();
        }
        return true;
    }

    size_t size() const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return cache_map_.size();
    }

private:
    size_t capacity_;
    
    // Doubly linked list stores the actual data: {Key, Value}
    // Front = Most Recently Used, Back = Least Recently Used
    std::list<std::pair<Key, Value>> lru_list_;

    // Map stores iterators to the list nodes for O(1) access
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> cache_map_;

    // Mutex for thread safety
    // 'mutable' allows it to be used in const functions like peek()
    mutable std::shared_mutex mutex_; 
};

#endif // CACHELITE_HPP