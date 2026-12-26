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

### Charge and discharge demo

```bash
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/battery.cpp -o build/demo.exe
./build/demo.exe
```

The demo uses two one-hour intervals and fixed example prices. An empty 2 MWh battery buys 1 MWh at 40 EUR/MWh and stores 0.95 MWh. In the next interval it discharges completely, selling 0.9025 MWh at 100 EUR/MWh. With 95% efficiency in each direction, the trade earns 90.25 EUR in revenue and 50.25 EUR in profit before fees and battery wear.

### Automated tests

```bash
mkdir -p build
g++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude tests/battery_tests.cpp src/battery.cpp -o build/tests.exe
./build/tests.exe
```

The tests cover battery validation, profit after efficiency losses, negative prices, and charging and discharging limits. They also check that rejected moves leave the stored energy unchanged. The test program returns 0 if all checks pass and 1 if any fail.
