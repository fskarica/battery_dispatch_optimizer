#include "battery.hpp"

#include <algorithm>
#include <stdexcept>
#include <cmath>

Battery::Battery(
    const BatterySpec& batterySpec,
    double initialEnergyMWh
) : spec(batterySpec), storedEnergyMWh(initialEnergyMWh) {
    if (!std::isfinite(spec.capacityMWh) || spec.capacityMWh <= 0.0) {
        throw std::invalid_argument("Battery capacity must be finite and positive.");
    }
    if (!std::isfinite(spec.maxChargePowerMW) || spec.maxChargePowerMW <= 0.0) {
        throw std::invalid_argument("Maximum charging power must be finite and positive.");
    }
    if (!std::isfinite(spec.maxDischargePowerMW) || spec.maxDischargePowerMW <= 0.0) {
        throw std::invalid_argument("Maximum discharging power must be finite and positive.");
    }
    if (!std::isfinite(spec.chargeEfficiency) ||
        spec.chargeEfficiency <= 0.0 || spec.chargeEfficiency > 1.0) {
        throw std::invalid_argument("Charging efficiency must be in (0, 1].");
    }
    if (!std::isfinite(spec.dischargeEfficiency) ||
        spec.dischargeEfficiency <= 0.0 || spec.dischargeEfficiency > 1.0) {
        throw std::invalid_argument("Discharging efficiency must be in (0, 1].");
    }
    if (!std::isfinite(initialEnergyMWh) ||
        initialEnergyMWh < 0.0 || initialEnergyMWh > spec.capacityMWh) {
        throw std::invalid_argument("Initial energy must be between zero and battery capacity, inclusive.");
    }
}

double Battery::getStoredEnergyMWh() const {
    return storedEnergyMWh;
}

double Battery::getCapacityMWh() const {
    return spec.capacityMWh;
}

double Battery::getRemainingCapacityMWh() const {
    return spec.capacityMWh - storedEnergyMWh;
}

double Battery::getStateOfCharge() const {
    return storedEnergyMWh / spec.capacityMWh;
}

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
