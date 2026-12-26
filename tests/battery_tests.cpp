#include "battery.hpp"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>

constexpr double testTolerance = 1e-9;

struct TestCase {
    std::string name;
    double actual;
    double expected;
};

bool runTest(const TestCase& test) {
    if (std::abs(test.actual - test.expected) <= testTolerance) {
        std::cout << "[PASS] " << test.name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << test.name << '\n';
    std::cout << "       Expected: " << test.expected << '\n';
    std::cout << "       Actual:   " << test.actual << '\n';
    return false;
}

struct ConstructorTest {
    std::string name;
    BatterySpec spec;
    double initialEnergyMWh;
    bool shouldAccept;
};

bool runConstructorTest(const ConstructorTest& test) {
    bool accepted = true;
    try {
        const Battery battery(test.spec, test.initialEnergyMWh);
    } catch (const std::invalid_argument&) {
        accepted = false;
    }

    if (accepted == test.shouldAccept) {
        std::cout << "[PASS] " << test.name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << test.name << '\n';
    std::cout << "       Expected: " << (test.shouldAccept ? "valid battery" : "std::invalid_argument") << '\n';
    std::cout << "       Actual:   " << (accepted ? "valid battery" : "std::invalid_argument") << '\n';
    return false;
}

struct EnergyFlowTest {
    std::string name;
    BatterySpec spec;
    double currentEnergyMWh;
    double targetEnergyMWh;
    double durationHours;
    std::optional<EnergyFlow> expected;
};

void printFlow(const std::optional<EnergyFlow>& flow) {
    if (flow) {
        std::cout << "bought " << flow->boughtMWh << " MWh, sold " << flow->soldMWh << " MWh\n";
    } else {
        std::cout << "invalid transition\n";
    }
}

bool checkFlow(
    const std::string& name,
    const std::optional<EnergyFlow>& actual,
    const std::optional<EnergyFlow>& expected
) {
    bool passed = !actual && !expected;
    if (actual && expected) {
        passed = std::abs(actual->boughtMWh - expected->boughtMWh) <= testTolerance &&
                 std::abs(actual->soldMWh - expected->soldMWh) <= testTolerance;
    }

    if (passed) {
        std::cout << "[PASS] " << name << '\n';
        return true;
    }

    std::cout << "[FAIL] " << name << '\n';
    std::cout << "       Expected: ";
    printFlow(expected);
    std::cout << "       Actual:   ";
    printFlow(actual);
    return false;
}

bool runEnergyFlowTest(const EnergyFlowTest& test) {
    const auto actual = calculateEnergyFlow(
        test.spec, test.currentEnergyMWh, test.targetEnergyMWh, test.durationHours
    );
    return checkFlow(test.name, actual, test.expected);
}

struct ApplyStep {
    std::string name;
    double targetEnergyMWh;
    double durationHours;
    std::optional<EnergyFlow> expectedFlow;
    double expectedStoredEnergyMWh;
};

int main() {
    const BatterySpec spec = {
        .capacityMWh = 2.0,
        .maxChargePowerMW = 1.0,
        .maxDischargePowerMW = 1.0,
        .chargeEfficiency = 0.95,
        .dischargeEfficiency = 0.95
    };

    const Battery battery(spec, 1.5);
    const Battery secondBattery(spec, 0.4);

    const TestCase tests[] = {
        // Each battery has its own stored energy. State of charge is a fraction.
        {"Stored energy in MWh",      battery.getStoredEnergyMWh(),               1.5},
        {"Capacity in MWh",           battery.getCapacityMWh(),                   2.0},
        {"Remaining capacity in MWh", battery.getRemainingCapacityMWh(),          0.5},
        {"State of charge",           battery.getStateOfCharge(),                 0.75},
        {"Second battery charge",     secondBattery.getStateOfCharge(),           0.2},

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
        {"Full battery",              maxChargeFromGridMWh(spec, 2.0, 1.0),       0.0},
        {"Discharge from empty",      maxDischargeToGridMWh(spec, 0.0, 1.0),      0.0},
        {"Discharge storage limit",   maxDischargeToGridMWh(spec, 0.5, 1.0),      0.475},
        {"Discharge half-hour limit", maxDischargeToGridMWh(spec, 2.0, 0.5),      0.5}
    };

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const ConstructorTest constructorTests[] = {
        // Each row gives the name, spec, initial energy (MWh) and whether construction should succeed.
        // BatterySpec fields are capacity, charge MW, discharge MW, charge efficiency and discharge efficiency.
        {"Start empty",                      spec,                             0.0, true},
        {"Start full",                       spec,                             2.0, true},
        {"Negative initial energy",          spec,                            -0.1, false},
        {"Start above capacity",             spec,                             2.1, false},
        {"Zero capacity",                    { 0.0,  1.0,  1.0,  0.95,  0.95}, 0.0, false},
        {"Zero charge power",                { 2.0,  0.0,  1.0,  0.95,  0.95}, 1.0, false},
        {"Zero discharge power",             { 2.0,  1.0,  0.0,  0.95,  0.95}, 1.0, false},
        {"Zero charge efficiency",           { 2.0,  1.0,  1.0,   0.0,  0.95}, 1.0, false},
        {"Zero discharge efficiency",        { 2.0,  1.0,  1.0,  0.95,   0.0}, 1.0, false},
        {"Charge efficiency of one",         { 2.0,  1.0,  1.0,   1.0,  0.95}, 1.0, true},
        {"Charge efficiency above one",      { 2.0,  1.0,  1.0,  1.01,  0.95}, 1.0, false},
        {"Discharge efficiency of one",      { 2.0,  1.0,  1.0,  0.95,   1.0}, 1.0, true},
        {"Discharge efficiency above one",   { 2.0,  1.0,  1.0,  0.95,  1.01}, 1.0, false},

        {"NaN capacity",                     { nan,  1.0,  1.0,  0.95,  0.95}, 1.0, false},
        {"NaN charge power",                 { 2.0,  nan,  1.0,  0.95,  0.95}, 1.0, false},
        {"NaN discharge power",              { 2.0,  1.0,  nan,  0.95,  0.95}, 1.0, false},
        {"NaN charge efficiency",            { 2.0,  1.0,  1.0,   nan,  0.95}, 1.0, false},
        {"NaN discharge efficiency",         { 2.0,  1.0,  1.0,  0.95,   nan}, 1.0, false},
        {"NaN initial energy",               spec,                             nan, false},

        {"+Inf capacity",                    { inf,  1.0,  1.0,  0.95,  0.95}, 1.0, false},
        {"+Inf charge power",                { 2.0,  inf,  1.0,  0.95,  0.95}, 1.0, false},
        {"+Inf discharge power",             { 2.0,  1.0,  inf,  0.95,  0.95}, 1.0, false},
        {"+Inf charge efficiency",           { 2.0,  1.0,  1.0,   inf,  0.95}, 1.0, false},
        {"+Inf discharge efficiency",        { 2.0,  1.0,  1.0,  0.95,   inf}, 1.0, false},
        {"+Inf initial energy",              spec,                             inf, false},

        {"-Inf capacity",                    {-inf,  1.0,  1.0,  0.95,  0.95}, 1.0, false},
        {"-Inf charge power",                { 2.0, -inf,  1.0,  0.95,  0.95}, 1.0, false},
        {"-Inf discharge power",             { 2.0,  1.0, -inf,  0.95,  0.95}, 1.0, false},
        {"-Inf charge efficiency",           { 2.0,  1.0,  1.0,  -inf,  0.95}, 1.0, false},
        {"-Inf discharge efficiency",        { 2.0,  1.0,  1.0,  0.95,  -inf}, 1.0, false},
        {"-Inf initial energy",              spec,                            -inf, false},
    };

    const BatterySpec asymmetric{2.0, 1.0, 0.4, 0.9, 0.8};
    const EnergyFlowTest flowTests[] = {
        // Name, spec, current MWh, target MWh, hours, expected grid purchases and sales in MWh
        {"Idle",                        spec, 1.0, 1.0,   1.0, EnergyFlow{0.0, 0.0}},
        {"Charge with losses",          spec, 1.0, 1.5,   1.0, EnergyFlow{0.52631578947, 0.0}},
        {"Charge at half-hour limit",   spec, 1.0, 1.475, 0.5, EnergyFlow{0.5, 0.0}},
        {"Charge exceeds grid limit",   spec, 0.0, 1.0,   1.0, std::nullopt},
        {"Discharge with losses",       spec, 1.0, 0.5,   1.0, EnergyFlow{0.0, 0.475}},
        {"Discharge exceeds limit",     spec, 2.0, 0.0,   1.0, std::nullopt},
        {"Empty over two hours",        spec, 2.0, 0.0,   2.0, EnergyFlow{0.0, 1.9}},

        // Allow tiny rounding errors at the grid limit but reject larger excesses.
        {"Discharge rounding at limit", spec, 1.0, 0.5, 0.475 - 5e-10, EnergyFlow{0.0, 0.475}},
        {"Discharge beyond tolerance",  spec, 1.0, 0.5, 0.475 - 2e-9,  std::nullopt},
        {"Charge beyond tolerance",     spec, 0.0, 0.475, 0.5 - 2e-9,  std::nullopt},

        // Discharge is limited to 0.4 MW at the grid. Removing 0.5 MWh delivers 0.4 MWh.
        {"Discharge at grid limit",     asymmetric, 1.0, 0.5, 1.0, EnergyFlow{0.0, 0.4}},
        {"Lower discharge power",       asymmetric, 1.0, 0.4, 1.0, std::nullopt},
        {"Higher charge power",         asymmetric, 0.0, 0.9, 1.0, EnergyFlow{1.0, 0.0}},

        {"Start below zero",            spec, -0.1, 0.0, 1.0, std::nullopt},
        {"Start over capacity",         spec,  2.1, 2.0, 1.0, std::nullopt},
        {"Target below zero",           spec,  0.0,-0.1, 1.0, std::nullopt},
        {"Target over capacity",        spec,  2.0, 2.1, 1.0, std::nullopt},
        {"Idle for zero hours",         spec,  1.0, 1.0, 0.0, std::nullopt},
        {"Negative duration",           spec,  1.0, 1.0,-1.0, std::nullopt},
        {"NaN current level",           spec,  nan, 1.0, 1.0, std::nullopt},
        {"NaN target level",            spec,  1.0, nan, 1.0, std::nullopt},
        {"NaN duration",                spec,  1.0, 1.0, nan, std::nullopt},
        {"Infinite duration",           spec,  1.0, 1.0, inf, std::nullopt},
    };

    // Run in order on one battery. Each step checks both the grid flow and the stored energy.
    Battery cyclingBattery(spec, 0.0);
    const ApplyStep steps[] = {
        {"Charge from empty",     0.95, 1.0, EnergyFlow{1.0, 0.0},    0.95},
        {"Reject overfill",       2.10, 2.0, std::nullopt,            0.95},
        {"Reject fast discharge", 0.00, 0.5, std::nullopt,            0.95},
        {"Idle after rejection",  0.95, 1.0, EnergyFlow{0.0, 0.0},    0.95},
        {"Discharge to empty",    0.00, 1.0, EnergyFlow{0.0, 0.9025}, 0.00}
    };

    const auto totalTests = std::size(tests) + std::size(constructorTests)
                          + std::size(flowTests) + 2 * std::size(steps);
    std::size_t failedTests = 0;
    for (const TestCase& test : tests) {
        failedTests += !runTest(test);
    }

    for (const ConstructorTest& test : constructorTests) {
        failedTests += !runConstructorTest(test);
    }

    for (const EnergyFlowTest& test : flowTests) {
        failedTests += !runEnergyFlowTest(test);
    }

    for (const ApplyStep& step : steps) {
        const auto flow = cyclingBattery.apply(step.targetEnergyMWh, step.durationHours);
        failedTests += !checkFlow(step.name + " (flow)", flow, step.expectedFlow);
        failedTests += !runTest({
            step.name + " (stored energy)", cyclingBattery.getStoredEnergyMWh(), step.expectedStoredEnergyMWh
        });
    }

    std::cout << '\n' << (totalTests - failedTests) << "/" << totalTests << " tests passed.\n";
    return failedTests > 0;
}
