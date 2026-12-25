#include <iostream>
#include <string>
#include <cmath>

const double EPS = 1e-6;

double calculateProfit(
    double energyBought,
    double buyPrice,
    double sellPrice,
    double chargeEfficiency,
    double dischargeEfficiency
) {
    const double purchaseCost = energyBought * buyPrice;
    const double sellingRevenue = energyBought * chargeEfficiency * dischargeEfficiency * sellPrice;
    return sellingRevenue - purchaseCost;
}

bool runTest(
    int& totalTests,
    const std::string& testName,
    double actual,
    double expected
) {
    ++totalTests;

    if (std::abs(actual - expected) <= EPS) {
        std::cout << "[PASS] " << testName << "\n";
        return true;
    }
    else {
        std::cout << "[FAIL] " << testName << "\n";
        std::cout << "       Expected: " << expected << "\n";
        std::cout << "       Actual:   " << actual << "\n";
        return false;
    }
}

int main() {
    int totalTests = 0;
    int failedTests = 0;

    failedTests += !runTest(
        totalTests,
        "Standard profitable trade",
        calculateProfit(1, 40, 100, 0.95, 0.95),
        50.25
    );

    failedTests += !runTest(
        totalTests,
        "Loss due to efficiency",
        calculateProfit(1, 100, 105, 0.95, 0.95),
        -5.2375
    );

    failedTests += !runTest(
        totalTests,
        "Negative buying price",
        calculateProfit(1, -50, 60, 0.95, 0.95),
        104.15
    );

    failedTests += !runTest(
        totalTests,
        "Equal negative prices",
        calculateProfit(1, -100, -100, 0.95, 0.95),
        9.75
    );

    failedTests += !runTest(
        totalTests,
        "Perfect efficiency",
        calculateProfit(2, 10, 50, 1, 1),
        80
    );

    failedTests += !runTest(
        totalTests,
        "Zero energy purchased",
        calculateProfit(0, 10, 100, 0.95, 0.95),
        0
    );

    failedTests += !runTest(
        totalTests,
        "Different efficiencies",
        calculateProfit(1, 20, 100, 0.8, 0.9),
        52
    );

    std::cout << "\n" << (totalTests - failedTests) << "/" << totalTests << " tests passed.\n";
    return failedTests > 0;
}