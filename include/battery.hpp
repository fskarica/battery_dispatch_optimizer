#pragma once

#include <optional>

struct BatterySpec {
    double capacityMWh;
    double maxChargePowerMW;
    double maxDischargePowerMW;
    double chargeEfficiency;
    double dischargeEfficiency;
};

struct EnergyFlow {
    double boughtMWh;
    double soldMWh;
};

// The stateful battery will use the same limits as the standalone calculations.
class Battery {
private:
    BatterySpec spec{};
    double storedEnergyMWh = 0.0;

public:
    Battery(const BatterySpec& batterySpec, double initialEnergyMWh);
    double getStoredEnergyMWh() const;
    double getCapacityMWh() const;
    double getRemainingCapacityMWh() const;
    double getStateOfCharge() const;
    std::optional<EnergyFlow> apply(
        double targetEnergyMWh,
        double durationHours
    );
};

// Assumes a valid spec. Impossible transitions return nullopt. Idling returns zero flows.
std::optional<EnergyFlow> calculateEnergyFlow(
    const BatterySpec& spec,
    double currentEnergyMWh,
    double targetEnergyMWh,
    double durationHours
);

double calculateProfit(
    double boughtMWh,
    double buyPriceEurPerMWh,
    double sellPriceEurPerMWh,
    double chargeEfficiency,
    double dischargeEfficiency
);

// Both grid limits assume a valid spec, storage within capacity and a nonnegative duration.
double maxChargeFromGridMWh(
    const BatterySpec& spec,
    double storedEnergyMWh,
    double durationHours
);

double maxDischargeToGridMWh(
    const BatterySpec& spec,
    double storedEnergyMWh,
    double durationHours
);
