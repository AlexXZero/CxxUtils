# CxxUtils

CxxUtils is a lightweight C++ utility library designed to streamline common tasks in C++ projects. It provides utilities for handling function traits, unicode conversion, reversed iteration, compression, custom exception handling, enhanced memory management, random number generation, and multithreading. Each utility is modular, allowing you to use only the components you need.

## Table of Contents

- [Features](#features)
- [Getting Started](#getting-started)
- [Prerequisites](#prerequisites)
- [Installation](#installation)
- [Usage](#usage)
- [Modules](#modules)
  - [Function Traits](#function-traits)
  - [Unicode Conversion](#unicode-conversion)
  - [Reversed Iteration](#reversed-iteration)
  - [Compression](#compression)
  - [Virtual File System](#virtual-file-system)
  - [Logger](#logger)
  - [Custom Exception Handling](#custom-exception-handling)
  - [Enhanced Memory Management](#enhanced-memory-management)
  - [Enum flags](#enum-flags)
  - [Periodic Task](#periodic-task)
  - [Termination Signal Handling](#termination-signal-handling)
  - [Option Parser](#option-parser)
- [License](#license)

## Features

- **Function Traits**: Simplify function type inspection with templates.
- **Unicode Conversion**: Convert between UTF-8 and Unicode (wstring).
- **Reversed Iteration**: Easily iterate over containers in reverse.
- **Compression**: Compress and decompress data using zlib.
- **Virtual File System**: Define user file systems, mount them, and open files seamlessly.
- **Logger**: Lightweight debugging macros.
- **Custom Exception Handling**: Enhanced exception handling with file and line tracking.
- **Memory Management**: Improved smart pointers, including enhanced `WeakPtr`.
- **Enum flags**: Create flags using enums with supporting And, Or and other operators.
- **Periodic Task**: Manage periodic tasks efficiently.
- **Termination Signal Handling**: Handle `SIGTERM` with custom wait functions.
- **Option Parser**: Parse argv options.

## Getting Started

Follow these instructions to set up the project locally and get it running.

### Prerequisites

Ensure you have the following tools installed:

- **CMake:** A cross-platform build system.

### Installation

1. Create a build directory and navigate into it:
    ```sh
    mkdir build
    cd build
    ```

2. Run CMake to configure the project:
    ```sh
    cmake ..
    ```

3. Build the project:
    ```sh
    make
    ```

### Usage

Include the CxxUtils directory in your project and link against any dependencies if needed (e.g., zlib for compressor.h).

Then simply include the necessary headers in your project. For example:
```cpp
#include "CxxUtils/function_traits.h"
#include "CxxUtils/logger.h"

// Example usage of function traits
void myFunction(int, double) {}

int main() {
    static_assert(CxxUtils::function_traits<decltype(myFunction)>::arity == 2, "Function should have 2 arguments.");
    CxxUtils::LogDebug("Function has expected number of arguments.");
    return 0;
}
```

## Modules

### Function Traits
Located in `function_traits.h`, this module provides templates for extracting function arity, result type, and argument types.

**Example:**
```cpp
#include "CxxUtils/function_traits.h"

void myFunction(int, double) {}

constexpr auto argCount = CxxUtils::function_traits<decltype(myFunction)>::arity;
```

### Unicode Conversion
The `unicode.h` module provides functions to convert between UTF-8 `std::string` and `std::wstring`.

**Example:**
```cpp
#include "CxxUtils/unicode.h"

std::wstring wideStr = CxxUtils::s2ws("Hello");
std::string utf8Str = CxxUtils::ws2s(wideStr);
```

### Reversed Iteration
`reversed.h` contains a C++11 wrapper to iterate over containers in reverse.

**Example:**
```cpp
#include "CxxUtils/reversed.h"
#include <vector>

std::vector<int> vec = {1, 2, 3, 4};
for (int x : CxxUtils::reverse(vec)) {
    // Process x in reverse order
}
```

### RWLock primitive for C++11
`rwlock.h` contains a C++11 implementation of mutex using pthread library

**Example:**
```cpp
#include "CxxUtils/rwlock.h"

CxxUtils::rwlock lock;
lock.wrlock(); // unique lock
lock.unlock();
lock.rdlock(); // shared lock
lock.unlock();
```

### Compression
`compressor.h` includes functions for compressing and decompressing data using zlib.

**Example:**
```cpp
#include "CxxUtils/compressor.h"
#include <vector>

std::vector<uint8_t> data = { /* your data */ };
auto compressed = CxxUtils::zlib::compress(data/*, Z_BEST_COMPRESSION*/);
auto decompressed = CxxUtils::zlib::decompress(compressed/*, sizeof(data)*/);
```

### Virtual File System

The Virtual File System (VFS) subsystem allows mounting custom file systems and accessing files as if they were part of the native filesystem. This abstraction supports various file types and locations, such as in-memory data or compressed archives.

#### Components:
- `vfs/istream.h`: Interface class for `CxxUtils::istream`, enabling custom input streams.
- `vfs/streambuf.h`: Custom implementation of `std::streambuf` for reading data from `CxxUtils::istream`.
- `vfs/ifstream.h`: A specialized input file stream that supports both virtual and native file systems. It extends `std::istream` and offers additional utilities.
- `vfs/utils.h`: Utility classes such as `SharedStdStream`, `PartStream`, and `RamStream` for handling specialized stream sources.

**Example:**
```cpp
#include <CxxUtils/vfs/vfs.h>
#include <CxxUtils/vfs/ifstream.h>

// Custom file system implementation for testing
class CustomFileSystem final : public CxxUtils::iFileSystem {
public:
    CustomFileSystem(std::initializer_list<std::pair<std::string, std::string>> files) {
        for (const auto& file : files) {
            m_files[file.first] = file.second;
        }
    }

    std::shared_ptr<CxxUtils::istream> open(const std::filesystem::path& path, std::ios::openmode mode) final {
        auto it = m_files.find(path.string());
        if (it != m_files.end()) {
            return std::make_shared<CxxUtils::ifstream>(std::istringstream(it->second));
        }

        throw std::runtime_error("Fake file not found: " + path.string());
    }

    bool exists(const std::filesystem::path& path) const final {
        return m_files.find(path.string()) != m_files.end();
    }

private:
    std::unordered_map<std::string, std::string> m_files;
};

// Fake file data for testing
static const std::initializer_list<std::pair<std::string, std::string>> testFiles = {
    {"dir1/file", "Content of file in dir1"},
    {"dir2/file1", "Content of file1 in dir2"},
    {"dir2/file2", "Content of file2 in dir2"}
};

// Register a custom file system at the mount point "mnt/test"
static CxxUtils::FileSystemRegistrar<CustomFileSystem> customFS("mnt/test", testFiles);

int main() {
    // Accessing files in the native filesystem
    CxxUtils::ifstream nativeFile("hostdir/nativeFile.txt");

    // Accessing files in the custom virtual file system
    CxxUtils::ifstream virtualFile("mnt/test/dir2/file1", std::ios::bin);

    // Reading from a file (STL-style usage)
    std::array<char, 100> buffer {};
    virtualFile.read(buffer.data(), buffer.size());

    // Using custom read API
    auto vectorBuffer = virtualFile.readVector<uint8_t>(50);

    std::istream& ref = virtualFile; // CxxUtils::ifstream is derived from std::istream
    ref.seekg(0, std::ios::beg);     // so you can use standard API as well with it

    return 0;
}
```

### Logger
`logger.h` includes debugging macros for logging messages.

**Example:**
```cpp
#include "CxxUtils/logger.h"

CxxUtils::LogPanic() << "Test panic message";
CxxUtils::LogError() << "Test error message";
CxxUtils::LogWarning() << "Test warning message";
CxxUtils::LogInfo() << "Test info message";
CxxUtils::LogDebug() << "Test debug message";
CxxUtils::LogTrace() << "Test trace message";

CxxUtils::LogWarning("Formatted %s message", "warning") << " again" << 234u << "," << 1.2;
CxxUtils::LogWarning("Formatted %s message", "warning").append(" appended %u, %0.1f", 234u, 1.2f);
```

### Custom Exception Handling
The `exception.h` module provides a custom exception class with file and line information.

**Example:**
```cpp
#include "CxxUtils/exception.h"

try {
    throw CxxUtils::Exception("An error occurred");
} catch (const CxxUtils::Exception& exception) {
    CxxUtils::LogError("Exception! %s:%d: %s: %s",
                       exception.file(), exception.line(),
                       exception.function(), exception.what());
}
```

### Enhanced Memory Management
`memory.h` contains an enhanced lightweight wrappers around reference and pointer types.

**Example:**
```cpp
#include "CxxUtils/memory.h"

CxxUtils::UniquePtr<std::vector<int>> uniquePtr = std::make_unique<std::vector<int>>();
CxxUtils::SharedPtr<std::vector<int>> sharedPtr = std::make_shared<std::vector<int>>();
CxxUtils::WeakPtr<std::vector<int>> weakPtr = sharedPtr;
CxxUtils::Instance<std::vector<int>> instance;
CxxUtils::Reference<std::vector<int>> instanceRef = instance;
```

### Enum flags
`enum_flags.h` contains template class for supporting flags based on enums

**Example:**
```cpp
#include "CxxUtils/enum_flags.h"

enum class Flags : std::uint32_t {
    None  = 0,
    Flag1 = 1 << 0,
    Flag2 = 1 << 1,
    Flag3 = 1 << 2
};

CxxUtils::EnumFlags<Flags> flags{Flags::Flag2, Flags::Flag1};
if (flags & Flags::Flag1) onFlag1Set();
```

### Periodic Task
`periotic_task.h` provides a multithreaded periodic task scheduler for efficiently managing concurrent tasks.

**Example:**
```cpp
#include "CxxUtils/periotic_task.h"

// PeriodicFunction example
CxxUtils::PeriodicFunction task(100ms, []{ CxxUtils::LogInfo() << "Periodic message"; });
task.start();

// PeriodicTask class example
class CustomPeriodicTask : final public PeriodicTask {
public:
    CustomPeriodicTask() : PeriodicTask(100ms) {}

private:
    void onExecute() final;
    void onStart() final; // optional
    void onStop() final; // optional
};

```

### Termination Signal Handling
The `sigterm.h` includes a function to wait for a `SIGTERM` or `SIGINT` signal.

**Example:**
```cpp
#include "CxxUtils/sigterm.h"

CxxUtils::TerminationSignal::wait();
```

### Option Parser
The `option_parser.h` provides the OptionParser class for parsing command-line options.

**Example:**
```cpp
#include "CxxUtils/option_parser.h"

CxxUtils::OptionParser options {argc, argv,
    CxxUtils::Option{'p', {"port",     "Set server port",       "1234"}},
    CxxUtils::Option{'l', {"login",    "Set user name",         "user"}},
    CxxUtils::Option{'s', {"password", "Set user password",     ""}},
    CxxUtils::Option{'f', {            "Set foreground mode"    }},
};

uint16_t port = options['p'];
const char *login = options['l'];
const char *password = options['s'];
bool is_foreground = options['f'];
```

## Contributing

Contributions are what make the open source community such an amazing place to learn, inspire, and create. Any contributions you make are **greatly appreciated**.

1. Fork the Project
2. Create your Feature Branch (`git checkout -b feature/AmazingFeature`)
3. Commit your Changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the Branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

## License

Distributed under the MIT License. See `LICENSE` for more information.
