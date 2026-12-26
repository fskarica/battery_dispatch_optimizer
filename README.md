# Battery Dispatch Optimizer

A C++ project exploring battery energy storage optimization
using historical European electricity market prices.

## Project goals

- Model battery capacity, power limits and efficiency losses.
- Optimize charging and discharging schedules.
- Compare trading strategies using historical electricity prices.
- Investigate algorithmic performance and correctness.

## Status

Work in progress.

## Build and run

Use a C++20 compiler from the repository root. In Git Bash, build the demo and tests separately. Both use the battery calculations in `src/battery.cpp`.

### Charging demo

```bash
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/battery.cpp -o build/demo.exe
./build/demo.exe
```

With 1.81 MWh stored in a 2 MWh battery, buying 0.20 MWh at 95% charging efficiency fills the remaining 0.19 MWh.

### Automated tests

```bash
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude tests/battery_tests.cpp src/battery.cpp -o build/tests.exe
./build/tests.exe
```

The tests cover profit after efficiency losses, negative prices and limits on charging. The test program returns 0 if all checks pass and 1 if any fail.
