# Smart Cooling System

A C++17 simulation of an embedded cooling system. It converts simulated ADC readings to temperature, adjusts the fan speed, and runs the fan at full speed when a sensor fault occurs. No physical hardware is required.

## Build and Run

Open a terminal in the folder containing `main.cpp` and run the following commands.

```sh
clang++ -std=c++17 -Wall -Wextra main.cpp -o cooling
./cooling
```

Debug output is enabled by default. To run with only temperatures, fan states, and error messages, build with `DEBUG_MODE=0`.

```sh
clang++ -std=c++17 -Wall -Wextra -DDEBUG_MODE=0 main.cpp -o cooling-quiet
./cooling-quiet
```

## How It Works

The program reads nine simulated ADC values from an array. It models a TMP36 temperature sensor connected to a 12-bit ADC with a 3.3 V reference.

```text
Voltage = ADC × 3.3 / 4095
Temperature (°C) = (Voltage − 0.5) × 100
```

| Condition | Fan PWM | Status |
| --- | ---: | --- |
| Below 35 °C | 0% | OFF |
| 35 °C to below 50 °C | 30% | LOW |
| 50 °C to below 65 °C | 60% | MEDIUM |
| 65 °C and above | 100% | HIGH |
| ADC is 0 or outside 0–4095 | 100% | FAIL-SAFE |

`TemperatureSensor` stores the latest ADC reading and calculates the temperature. `CoolingFan` stores the PWM value and uses the `clampValue` template to keep it between 0 and 100.

If the sensor throws an exception, the program prints `ERROR: SENSOR FAULT`, sets the fan to 100%, and continues to the next reading. Both objects are created with `new` and released with `delete`.

## Test Checklist

1. **Normal temperature.** Reading 1 should show `25.03 C` and `Fan PWM: 0% | OFF`.
2. **Fan speed thresholds.** Readings 2, 4, and 6 should show 30%, 60%, and 100%, respectively. For exact boundary checks, temporarily print the results of `calculateFanSpeed(35.0)`, `calculateFanSpeed(50.0)`, and `calculateFanSpeed(65.0)` from `main()`. Expect `30`, `60`, and `100`.
3. **Sensor fault.** Reading 8 should show `ERROR: SENSOR FAULT` and `Fan PWM: 100% | FAIL-SAFE`.
4. **Recovery after a fault.** Reading 9 should show `25.03 C` and `Fan PWM: 0% | OFF`.
5. **Object cleanup.** With debug output enabled, look for `CoolingFan destroyed.` and `TemperatureSensor destroyed.` at shutdown.
6. **Debug output disabled.** Run the `cooling-quiet` build. Temperatures, fan states, and errors should remain visible while reading numbers, ADC values, and voltages are hidden.

Reading 5 displays `65.00 C` after rounding. Its calculated temperature is approximately 64.9963 °C, so the fan stays at 60%.