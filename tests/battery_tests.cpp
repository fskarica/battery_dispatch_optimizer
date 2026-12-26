#include "battery.hpp"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <string>

struct TestCase {
    std::string name;
    double actual;
    double expected;
};

bool runTest(const TestCase& test) {
    const double EPS = 1e-6;
    if (std::abs(test.actual - test.expected) <= EPS) {
        std::cout << "[PASS] " << test.name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << test.name << '\n';
    std::cout << "       Expected: " << test.expected << '\n';
    std::cout << "       Actual:   " << test.actual << '\n';
    return false;
}

int main() {
    const BatterySpec spec = {
        .capacityMWh = 2.0,
        .maxChargePowerMW = 1.0,
        .maxDischargePowerMW = 1.0,
        .chargeEfficiency = 0.95,
        .dischargeEfficiency = 0.95
    };

    const TestCase tests[] = {
        // Profit in euros
        {"Standard profitable trade", calculateProfit(1, 40, 100, 0.95, 0.95),    50.25},
        {"Loss due to efficiency",    calculateProfit(1, 100, 105, 0.95, 0.95),   -5.2375},
        {"Negative buying price",     calculateProfit(1, -50, 60, 0.95, 0.95),    104.15},
        {"Equal negative prices",     calculateProfit(1, -100, -100, 0.95, 0.95), 9.75},
        {"Perfect efficiency",        calculateProfit(2, 10, 50, 1, 1),           80},
        {"Zero energy purchased",     calculateProfit(0, 10, 100, 0.95, 0.95),    0},
        {"Different efficiencies",    calculateProfit(1, 20, 100, 0.8, 0.9),      52},

        // Grid energy in MWh
        {"Empty battery",             maxChargeFromGridMWh(spec, 0.0, 1.0),       1.0},
        {"Half-hour interval",        maxChargeFromGridMWh(spec, 0.0, 0.5),       0.5},
        {"Nearly full battery",       maxChargeFromGridMWh(spec, 1.81, 1.0),      0.2},
        {"Full battery",              maxChargeFromGridMWh(spec, 2.0, 1.0),       0.0}
    };

    const auto totalTests = std::size(tests);
    std::size_t failedTests = 0;
    for (const TestCase& test : tests) {
        failedTests += !runTest(test);
    }

    std::cout << '\n' << (totalTests - failedTests) << "/" << totalTests << " tests passed.\n";
    return failedTests > 0;
}
