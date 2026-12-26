#include "battery.hpp"

#include <algorithm>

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

double maxChargeFromGridMWh(
    const BatterySpec& spec,
    double storedEnergyMWh,
    double durationHours
) {
    const double powerLimitMWh = spec.maxChargePowerMW * durationHours;
    const double remainingCapacityMWh = spec.capacityMWh - storedEnergyMWh;
    // Both limits must be measured at the grid connection, before charging losses.
    const double gridEnergyToFillMWh = remainingCapacityMWh / spec.chargeEfficiency;
    return std::min(powerLimitMWh, gridEnergyToFillMWh);
}
