# Custom Memory Allocators 

This project contains implementations of custom memory allocation routines, progressively adding features and sophistication. The code targets POSIX environments and uses low-level primitives like `sbrk` and `mmap`.

### Contents
- `malloc_1.cpp`: Minimal allocator using `sbrk`. Implements `smalloc` only.
- `malloc_2.cpp`: Simple free-list allocator layered on `sbrk`. Implements `smalloc`, `scalloc`, `srealloc`, `sfree` and basic statistics helpers.
- `malloc_3.cpp`: Buddy allocator with a pool initialized via `sbrk`, plus `mmap` for large allocations. Implements full API and statistics.

### Supported API
Each implementation exposes a subset of the same API:

```c++
void* smalloc(size_t size);
void* scalloc(size_t num, size_t size);   // zero-initialized allocation
void  sfree(void* p);
void* srealloc(void* p, size_t size);

// Statistics helpers (availability varies by file)
size_t _num_free_blocks();
size_t _num_free_bytes();
size_t _num_allocated_blocks();
size_t _num_allocated_bytes();
size_t _num_meta_data_bytes();
size_t _size_meta_data();
```

Notes:
- `malloc_1.cpp` only provides `smalloc`.
- `malloc_2.cpp` and `malloc_3.cpp` provide the full set shown above (with minor internal differences).

### Platform requirements
- POSIX environment (Linux, macOS, or Windows via WSL/MinGW).
- Headers used: `unistd.h`, `sys/mman.h` (for buddy allocator), `<cstring>`, `<iostream>`.
- Windows native MSVC does not provide `sbrk`/`mmap`; prefer WSL or MinGW.

### Build instructions (CLI)
Choose one allocator file to build into your application.

- Build an object file:
```bash
# Example: build the buddy allocator
g++ -std=c++17 -O2 -Wall -Wextra -c malloc_3.cpp -o malloc_3.o
```

- Link with your program:
```bash
# Suppose you have main.cpp that uses the s* allocation API
g++ -std=c++17 -O2 -Wall -Wextra main.cpp malloc_3.o -o app
```

- Run:
```bash
./app
```

If you are on Windows, use WSL with Ubuntu and the same commands, or MinGW (ensure `mmap` and `sbrk` availability or stick to WSL).

### Quick test program
You can use this minimal driver to sanity-check the allocator. Save as `main.cpp` next to the allocator file you compile.

```c++
#include <cstdio>
#include <cstring>
#include <cstddef>

// Declare allocator API
extern "C" {
    void* smalloc(size_t size);
    void* scalloc(size_t num, size_t size);
    void  sfree(void* p);
    void* srealloc(void* p, size_t size);
    size_t _num_free_blocks();
    size_t _num_free_bytes();
    size_t _num_allocated_blocks();
    size_t _num_allocated_bytes();
    size_t _num_meta_data_bytes();
    size_t _size_meta_data();
}

int main() {
    void* p = smalloc(64);
    std::memset(p, 0xAB, 64);
    p = srealloc(p, 128);
    void* z = scalloc(4, 32);
    sfree(z);
    sfree(p);

    std::printf("allocated blocks: %zu\n", _num_allocated_blocks());
    std::printf("allocated bytes:  %zu\n", _num_allocated_bytes());
    std::printf("free blocks:      %zu\n", _num_free_blocks());
    std::printf("free bytes:       %zu\n", _num_free_bytes());
    std::printf("metadata bytes:   %zu (each: %zu)\n", _num_meta_data_bytes(), _size_meta_data());
    return 0;
}
```

Build and run with the buddy allocator, for example:
```bash
g++ -std=c++17 -O2 -Wall -Wextra -c malloc_3.cpp -o malloc_3.o
g++ -std=c++17 -O2 -Wall -Wextra main.cpp malloc_3.o -o app
./app
```

### CLion usage
If you are using CLion and CMake, create a `CMakeLists.txt` that builds your chosen allocator together with your test or assignment code. A minimal example:

```cmake
cmake_minimum_required(VERSION 3.16)
project(hw4_allocators CXX)
set(CMAKE_CXX_STANDARD 17)
add_executable(app main.cpp malloc_3.cpp)
```

### Caveats
- These allocators are simplified for coursework; they are not production-ready.
- Not thread-safe.
- Assumptions around alignment and metadata size are implementation-specific.
- `sbrk` is deprecated on some platforms; this code is for learning purposes.


