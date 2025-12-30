# CacheLite: High-Performance Thread-Safe LRU Cache

CacheLite is a lightweight, in-memory Key-Value store implemented in C++. It is designed to demonstrate efficient resource management, concurrency control, and system persistence.

## Key Features

* **LRU Eviction Policy:** Utilizes a combination of a Doubly Linked List and an Unordered Map to achieve $O(1)$ time complexity for `put` and `get` operations.
* **Thread Safety:** Implements `std::shared_mutex` (Reader-Writer lock) to allow concurrent reads while ensuring exclusive access for writes.
* **Persistence:** Includes a Snapshot engine to serialize cache state to disk and restore it upon initialization.
* **Modern C++:** Written using C++17 standards, utilizing RAII, Smart Pointers, and Templates.

## Implementation

### Data Structure
To satisfy the constraint of $O(1)$ access and $O(1)$ eviction:
1.  **std::unordered_map:** Maps keys to iterators.
2.  **std::list:** Stores the actual `{Key, Value}` pairs ordered by recency.

### Concurrency
* **Read Operations (`peek`):** Protected by `std::shared_lock`. Multiple threads can read simultaneously.
* **Write Operations (`put`, `get`):** Protected by `std::unique_lock`. Only one thread can modify the cache structure at a time. Note that `get` is considered a "write" because it updates the LRU order.

## Build Instructions

This project uses CMake

### Prerequisites
1.  **CMake** - [Download Here](https://cmake.org/download/)
2.  **A C++ Compiler:**
    * **Windows:** Visual Studio Community (ensure "Desktop development with C++" is checked) OR MinGW.
    * **Mac:** Xcode Command Line Tools (`xcode-select --install`).
    * **Linux:** GCC or Clang (`sudo apt install build-essential`).

### Build Guide

1.  **Open your terminal** (Command Prompt, PowerShell, or Terminal).
2.  **Navigate to the project folder:**
    ```bash
    cd path/to/CacheLite
    ```
3.  **Create a build directory** (keeps your source code clean):
    ```bash
    mkdir build
    cd build
    ```
4.  **Configure the project:**
    * This generates the build files for your specific system (e.g., Visual Studio Solution on Windows, Makefiles on Linux).
    ```bash
    cmake ..
    ```
5.  **Build the project:**
    ```bash
    cmake --build . --config Release
    ```

6.  **Run the application:**
    * **Windows (PowerShell/CMD):**
        ```powershell
        .\Release\CacheLite.exe
        ```
    * **Linux:**
        ```bash
        ./CacheLite
        ```