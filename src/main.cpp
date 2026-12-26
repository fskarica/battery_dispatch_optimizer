#include "battery.hpp"

#include <iomanip>
#include <iostream>

int main() {
    const BatterySpec spec = {
        .capacityMWh = 2.0,
        .maxChargePowerMW = 1.0,
        .maxDischargePowerMW = 1.0,
        .chargeEfficiency = 0.95,
        .dischargeEfficiency = 0.95
    };

    Battery battery(spec, 0.0);

    constexpr double buyPriceEurPerMWh = 40.0;
    constexpr double sellPriceEurPerMWh = 100.0;

    const auto chargeFlow = battery.apply(0.95, 1.0);
    if (!chargeFlow) {
        std::cerr << "Charging failed.\n";
        return 1;
    }

    const auto dischargeFlow = battery.apply(0.0, 1.0);
    if (!dischargeFlow) {
        std::cerr << "Discharging failed.\n";
        return 1;
    }

    // The battery starts and ends empty, so the difference is the energy lost.
    const double energyLostMWh = chargeFlow->boughtMWh - dischargeFlow->soldMWh;
    const double purchaseCostEur = chargeFlow->boughtMWh * buyPriceEurPerMWh;
    const double sellingRevenueEur = dischargeFlow->soldMWh * sellPriceEurPerMWh;
    const double profitEur = sellingRevenueEur - purchaseCostEur;

    std::cout << std::fixed << std::setprecision(4)
              << "Energy purchased: " << chargeFlow->boughtMWh << " MWh\n"
              << "Energy sold: " << dischargeFlow->soldMWh << " MWh\n"
              << "Energy lost: " << energyLostMWh << " MWh\n"
              << "Final stored energy: " << battery.getStoredEnergyMWh() << " MWh\n\n"
              << std::setprecision(2)
              << "Purchase cost: " << purchaseCostEur << " EUR\n"
              << "Selling revenue: " << sellingRevenueEur << " EUR\n"
              << "Profit: " << profitEur << " EUR\n";

    return 0;
}
