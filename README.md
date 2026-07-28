# LowLevelCPP_EFM32

[![CPM.cmake ready](https://img.shields.io/badge/CPM.cmake-ready-blue.svg)](https://github.com/cpm-cmake/CPM.cmake)

Silicon Labs emlib adapters for
[LowLevelCPPClasses](https://github.com/JeroenVandezande/LowLevelCPPClasses).
The generic interfaces and device drivers remain in the core package; this
repository contains only EFM32-specific implementations.

## Implementations

* `EFM32IOPin` and `EFM32IOInvertedPin`: GPIO adapters using `em_gpio`.
* `EFM32I2CAccess`: blocking, polled controller-mode I2C adapter using `em_i2c`.
* `EFM32SPIAccess`: blocking USART-SPI adapter using `em_usart`, with
  `IOPIN`-based chip selection and an optional mode callback.
* `EFM32ADC`: adapter for the classic ADC peripheral using `ADC_TypeDef` and
  `em_adc`.
* `EFM32IADC`: adapter for the newer Incremental ADC peripheral using
  `IADC_TypeDef` and `em_iadc`.
* `EFM32DAC` and `EFM32VDAC`: DAC adapters using `em_dac` and `em_vdac`.

The application remains responsible for enabling clocks, routing pins, and
initializing peripherals. Series 2 EUSART peripherals are not yet wrapped.

## Requirements

* A C++20-compatible compiler
* CMake 3.31.6 or newer when resolving LowLevelCPPClasses
* LowLevelCPPClasses
* Silicon Labs Gecko SDK emlib and the selected device headers

## Add with CPM.cmake

```cmake
if (NOT COMMAND CPMAddPackage)
    set(CPM_VERSION 0.43.1)
    message("Downloading CPM Package Manager version ${CPM_VERSION}")
    file(
        DOWNLOAD
        https://github.com/cpm-cmake/CPM.cmake/releases/download/v${CPM_VERSION}/CPM.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/CPM_${CPM_VERSION}.cmake
    )
    include("${CMAKE_CURRENT_BINARY_DIR}/CPM_${CPM_VERSION}.cmake")
endif()

CPMAddPackage("gh:JeroenVandezande/LowLevelCPPClasses@4.0.0")

CPMAddPackage(
    NAME LowLevelCPP_EFM32
    GITHUB_REPOSITORY JeroenVandezande/LowLevelCPP_EFM32
    GIT_TAG main
)

target_link_libraries(your_target
    PRIVATE
        LowLevelCPP::EFM32
)
```

There is no EFM32 package release tag yet, so this example tracks `main`.
Replace it with a release tag when one becomes available. The Gecko SDK remains
an application-provided dependency.

LowLevelCPPClasses v4 uses UnitsNet-CPP quantities for ADC and DAC voltages.
Pass the converter reference as `ElectricPotential::from_volts(...)`;
`ReadVoltage()` returns an `ElectricPotential`, while raw converter values
remain integer counts.

## Local CMake integration

```cmake
add_subdirectory(path/to/LowLevelCPPClasses)
add_subdirectory(path/to/LowLevelCPP_EFM32)

target_link_libraries(your_target
    PRIVATE
        LowLevelCPP::EFM32
)
```

## Usage

Include only the adapters supported by the selected EFM32 device:

```cpp
#include "EFM32ADC.h"
#include "EFM32IADC.h"
#include "EFM32DAC.h"
#include "EFM32I2CAccess.h"
#include "EFM32IOPin.h"
#include "EFM32SPIAccess.h"
```

An inverted pin is the natural representation of a typical active-low SPI chip
select:

```cpp
LowLevelEmbedded::EFM32IOInvertedPin display_cs(gpioPortA, 4);
LowLevelEmbedded::EFM32SPIAccess spi(USART0, &display_cs);
```

ADC input selection differs between EFM32 families. Supply a callback that maps
the generic channel number to the appropriate fields in
`ADC_InitSingle_TypeDef`:

```cpp
bool ConfigureADCChannel(
    ADC_InitSingle_TypeDef& configuration,
    uint8_t channel,
    void*)
{
    if (channel > 7)
    {
        return false;
    }

    configuration.input = static_cast<ADC_SingleInput_TypeDef>(
        static_cast<unsigned int>(adcSingleInputCh0) + channel);
    return true;
}

ADC_InitSingle_TypeDef single = ADC_INITSINGLE_DEFAULT;
LowLevelEmbedded::EFM32ADC<uint16_t> adc(
    ADC0,
    single,
    ConfigureADCChannel,
    unitsnet_cpp::ElectricPotential::from_volts(1.25f));
```

The callback example applies to devices with `ADC_SingleInput_TypeDef`.
Series 1 devices using `posSel`/`negSel` should set those fields instead.

On devices with the newer IADC peripheral, configure and initialize single
conversion mode once in the application. The adapter callback maps each
logical channel to an `IADC_SingleInput_t`. Configure the single-conversion
result as right-aligned, matching `IADC_INITSINGLE_DEFAULT`:

```cpp
bool ConfigureIADCChannel(
    IADC_SingleInput_t& input,
    uint8_t channel,
    void*)
{
    static constexpr IADC_PosInput_t inputs[] = {
        iadcPosInputPortAPin0,
        iadcPosInputPortAPin1,
    };
    if (channel >= sizeof(inputs) / sizeof(inputs[0]))
    {
        return false;
    }

    input.posInput = inputs[channel];
    input.negInput = iadcNegInputGnd;
    return true;
}

IADC_SingleInput_t singleInput = IADC_SINGLEINPUT_DEFAULT;
LowLevelEmbedded::EFM32IADC<uint16_t> iadc(
    IADC0,
    singleInput,
    ConfigureIADCChannel,
    unitsnet_cpp::ElectricPotential::from_volts(1.21f),
    12,
    2);
```

`EFM32ADC` and `EFM32IADC` are separate because they represent different
hardware peripherals and EMLIB APIs. Neither name implies that one must replace
the other on a device that provides the classic ADC.

## Delay initialization

When the Gecko SDK sleeptimer service is present, initialize the normal
Silicon Labs time base after clocks and platform services have started:

```cpp
#include "EFM32Delay.h"

LowLevelEmbedded::EFM32::InitDelays();
```

The no-argument overload uses `sl_sleeptimer_get_tick_count()` and converts its
ticks to milliseconds. Its millisecond delay uses
`sl_sleeptimer_delay_millisecond()`. To use an RTOS, an older EMLIB project, or
application-owned timing functions, pass both providers:

```cpp
LowLevelEmbedded::EFM32::InitDelays(
    ApplicationMillisecondsSinceStartup,
    ApplicationDelayMilliseconds);
```

Passing only the uptime provider installs a blocking millisecond delay based
on that counter. Supplying both callbacks allows an RTOS delay to yield.

This initializes all three shared LowLevelCPPClasses callbacks. Microsecond
delays use the CMSIS DWT cycle counter, with a SysTick fallback on Cortex-M0
devices.
