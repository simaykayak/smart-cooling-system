#include <iomanip>
#include <iostream>
#include <exception>
#include <stdexcept>

#ifndef DEBUG_MODE
#define DEBUG_MODE 1
#endif

#if DEBUG_MODE
constexpr char systemName[] = "EMBEDDED COOLING SYSTEM";
#endif
constexpr int adcResolutionBits = 12;
constexpr int maxAdcValue = (1 << adcResolutionBits) - 1;
constexpr double referenceVoltage = 3.3;

double adcToVoltage(int adc) {
    return adc * referenceVoltage / maxAdcValue;
}

double voltageToTemperature(double voltage) {
    return (voltage - 0.5) * 100.0;
}

int calculateFanSpeed(double temperature) {
    if (temperature < 35.0) {
        return 0;
    } else if (temperature < 50.0) {
        return 30;
    } else if (temperature < 65.0) {
        return 60;
    } else {
        return 100;
    }
}

template <typename T>
T clampValue(T value, T minimum, T maximum) {
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

class TemperatureSensor {
public:
    TemperatureSensor() {
#if DEBUG_MODE
        std::cout << "TemperatureSensor initialized.\n";
#endif
    }

    ~TemperatureSensor() {
#if DEBUG_MODE
        std::cout << "TemperatureSensor destroyed.\n";
#endif
    }

    void updateAdc(int adc) {
        adc_ = adc;
    }

    double voltage() const {
        if (adc_ <= 0 || adc_ > maxAdcValue) {
            throw std::runtime_error("SENSOR FAULT");
        }
        return adcToVoltage(adc_);
    }

    double temperature() const {
        return voltageToTemperature(voltage());
    }

private:
    int adc_ = 0;
};

class CoolingFan {
public:
    CoolingFan() {
#if DEBUG_MODE
        std::cout << "CoolingFan initialized.\n";
#endif
    }

    ~CoolingFan() {
#if DEBUG_MODE
        std::cout << "CoolingFan destroyed.\n";
#endif
    }

    void applySpeed(int pwm, bool failSafe = false) {
        failSafe_ = failSafe;
        pwm_ = clampValue(pwm, 0, 100);
    }

    void printStatus() const {
        const char* status = "HIGH";
        if (failSafe_) {
            status = "FAIL-SAFE";
        } else if (pwm_ == 0) {
            status = "OFF";
        } else if (pwm_ <= 30) {
            status = "LOW";
        } else if (pwm_ <= 60) {
            status = "MEDIUM";
        }
        std::cout << "Fan PWM: " << pwm_ << "% | " << status << '\n';
    }

private:
    int pwm_ = 0;
    bool failSafe_ = false;
};

int main() {
#if DEBUG_MODE
    std::cout << "=== " << systemName << " ===\n"
              << "System initialized.\n";
#endif

    TemperatureSensor* sensor = nullptr;
    CoolingFan* fan = nullptr;
    int exitCode = 0;

    try {
        sensor = new TemperatureSensor;
        fan = new CoolingFan;

        const int adcValues[] = {931, 1055, 1179, 1303, 1427, 1489, 1241, 0, 931};
#if DEBUG_MODE
        int readNumber = 0;
#endif

        for (int adc : adcValues) {
            sensor->updateAdc(adc);
#if DEBUG_MODE
            std::cout << "\n[READ " << ++readNumber << "]\n"
                      << "ADC: " << adc << '\n';
#endif
            try {
                const double temperature = sensor->temperature();
                fan->applySpeed(calculateFanSpeed(temperature));
#if DEBUG_MODE
                std::cout << std::fixed << std::setprecision(3)
                          << "Voltage: " << sensor->voltage() << " V\n";
#endif
                std::cout << std::fixed << std::setprecision(2)
                          << "Temperature: " << temperature << " C\n";
            } catch (const std::runtime_error& error) {
                fan->applySpeed(100, true);
                std::cout << "ERROR: " << error.what() << '\n';
            }
            fan->printStatus();
        }
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        exitCode = 1;
    }

    // Oluşturulamayan nesnenin işaretçisi nullptr kalır.
    delete fan;
    delete sensor;

#if DEBUG_MODE
    std::cout << "\nSystem shutdown.\n";
#endif
    return exitCode;
}