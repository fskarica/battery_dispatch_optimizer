#include "battery.hpp"

#include <algorithm>
#include <stdexcept>
#include <cmath>
#include <optional>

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

std::optional<EnergyFlow> Battery::apply(
    double targetEnergyMWh,
    double durationHours
) {
    const auto energyFlow = calculateEnergyFlow(spec, storedEnergyMWh, targetEnergyMWh, durationHours);
    if (energyFlow) {
        storedEnergyMWh = targetEnergyMWh;
    }
    return energyFlow;
}

std::optional<EnergyFlow> calculateEnergyFlow(
    const BatterySpec& spec,
    double currentEnergyMWh,
    double targetEnergyMWh,
    double durationHours
) {
    if (!std::isfinite(currentEnergyMWh) || currentEnergyMWh < 0.0 || currentEnergyMWh > spec.capacityMWh) {
        return std::nullopt;
    }
    if (!std::isfinite(targetEnergyMWh) || targetEnergyMWh < 0.0 || targetEnergyMWh > spec.capacityMWh) {
        return std::nullopt;
    }
    if (!std::isfinite(durationHours) || durationHours <= 0.0) {
        return std::nullopt;
    }

    // Compare grid energy on both sides, allowing for rounding at the power limit.
    constexpr double gridLimitToleranceMWh = 1e-9;
    EnergyFlow energyFlow{};

    if (targetEnergyMWh > currentEnergyMWh) {
        energyFlow.boughtMWh = (targetEnergyMWh - currentEnergyMWh) / spec.chargeEfficiency;
        const double maxBoughtMWh = maxChargeFromGridMWh(spec, currentEnergyMWh, durationHours);
        if (!std::isfinite(energyFlow.boughtMWh) ||
            energyFlow.boughtMWh > maxBoughtMWh + gridLimitToleranceMWh) {
            return std::nullopt;
        }
    } else if (targetEnergyMWh < currentEnergyMWh) {
        energyFlow.soldMWh = (currentEnergyMWh - targetEnergyMWh) * spec.dischargeEfficiency;
        const double maxSoldMWh = maxDischargeToGridMWh(spec, currentEnergyMWh, durationHours);
        if (energyFlow.soldMWh > maxSoldMWh + gridLimitToleranceMWh) {
            return std::nullopt;
        }
    }

    return energyFlow;
}

double calculateProfit(
    double boughtMWh,
    double buyPriceEurPerMWh,
    double sellPriceEurPerMWh,
    double chargeEfficiency,
    double dischargeEfficiency
) {
    const double purchaseCostEur = boughtMWh * buyPriceEurPerMWh;
    const double soldMWh = boughtMWh * chargeEfficiency * dischargeEfficiency;
    const double sellingRevenueEur = soldMWh * sellPriceEurPerMWh;
    return sellingRevenueEur - purchaseCostEur;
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

double maxDischargeToGridMWh(
    const BatterySpec& spec,
    double storedEnergyMWh,
    double durationHours
) {
    const double powerLimitMWh = spec.maxDischargePowerMW * durationHours;
    const double availableGridEnergyMWh = storedEnergyMWh * spec.dischargeEfficiency;
    return std::min(powerLimitMWh, availableGridEnergyMWh);
}
