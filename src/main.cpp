#include "battery.hpp"

#include <iostream>

int main() {
    const BatterySpec spec = {
        .capacityMWh = 2.0,
        .maxChargePowerMW = 1.0,
        .maxDischargePowerMW = 1.0,
        .chargeEfficiency = 0.95,
        .dischargeEfficiency = 0.95
    };

    const double storedEnergyMWh = 1.81;
    const double durationHours = 1.0;
    const double purchaseMWh = maxChargeFromGridMWh(spec, storedEnergyMWh, durationHours);

    std::cout << "Stored energy: " << storedEnergyMWh << " MWh\n";
    std::cout << "Maximum purchase over " << durationHours << " h: " << purchaseMWh << " MWh\n";
    std::cout << "Energy after charging: "
              << storedEnergyMWh + purchaseMWh * spec.chargeEfficiency << " MWh\n";
}
