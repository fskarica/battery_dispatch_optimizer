#pragma once

struct BatterySpec {
    double capacityMWh;
    double maxChargePowerMW;
    double maxDischargePowerMW;
    double chargeEfficiency;
    double dischargeEfficiency;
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
};

double calculateProfit(
    double energyBought,
    double buyPrice,
    double sellPrice,
    double chargeEfficiency,
    double dischargeEfficiency
);

// Assumes valid battery specifications, storage within capacity and a nonnegative duration.
double maxChargeFromGridMWh(
    const BatterySpec& spec,
    double storedEnergyMWh,
    double durationHours
);
