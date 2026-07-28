#pragma once

#include "LLE_DAC.h"
#include "em_dac.h"
#include "em_vdac.h"

#include <concepts>
#include <cstdint>
#include <limits>

namespace LowLevelEmbedded
{
#if defined(DAC_COUNT) && (DAC_COUNT > 0)
    template <std::unsigned_integral ValueT>
    class EFM32DAC final : public IDAC<ValueT>
    {
    public:
        EFM32DAC(
            DAC_TypeDef* dac,
            unitsnet_cpp::ElectricPotential reference_voltage,
            uint8_t max_channels = 2,
            uint8_t resolution_bits = 12)
            : dac_(dac),
              reference_voltage_(reference_voltage),
              max_channels_(max_channels),
              max_value_(ResolutionMax(resolution_bits))
        {
        }

        bool WriteDAC(uint8_t channel, ValueT value) override
        {
            if (dac_ == nullptr || channel >= max_channels_ ||
                value > max_value_)
            {
                return false;
            }
            DAC_ChannelOutputSet(dac_, channel, value);
            return true;
        }

        ValueT GetMaxDAValue() override
        {
            return max_value_;
        }

        uint8_t GetMaxChannels() override
        {
            return max_channels_;
        }

        bool WriteDACVoltage(
            uint8_t channel,
            unitsnet_cpp::ElectricPotential value) override
        {
            if (value.volts() < 0.0F ||
                value.volts() > reference_voltage_.volts())
            {
                return false;
            }
            return WriteDAC(
                channel,
                static_cast<ValueT>(
                    value.volts() * static_cast<float>(max_value_) /
                    reference_voltage_.volts()));
        }

        IDACChannel<ValueT>* CreateChannelObject(uint8_t channel) override
        {
            return new DACChannel_base<ValueT>(this, channel);
        }

    private:
        static ValueT ResolutionMax(uint8_t resolution_bits)
        {
            const uint32_t type_max = std::numeric_limits<ValueT>::max();
            const uint32_t resolution_max = resolution_bits >= 32
                ? std::numeric_limits<uint32_t>::max()
                : (uint32_t{1} << resolution_bits) - 1U;
            return static_cast<ValueT>(
                resolution_max < type_max ? resolution_max : type_max);
        }

        DAC_TypeDef* dac_;
        unitsnet_cpp::ElectricPotential reference_voltage_;
        uint8_t max_channels_;
        ValueT max_value_;
    };
#endif

#if defined(VDAC_COUNT) && (VDAC_COUNT > 0)
    template <std::unsigned_integral ValueT>
    class EFM32VDAC final : public IDAC<ValueT>
    {
    public:
        EFM32VDAC(
            VDAC_TypeDef* vdac,
            unitsnet_cpp::ElectricPotential reference_voltage,
            uint8_t max_channels = 2,
            uint8_t resolution_bits = 12)
            : vdac_(vdac),
              reference_voltage_(reference_voltage),
              max_channels_(max_channels),
              max_value_(ResolutionMax(resolution_bits))
        {
        }

        bool WriteDAC(uint8_t channel, ValueT value) override
        {
            if (vdac_ == nullptr || channel >= max_channels_ ||
                value > max_value_)
            {
                return false;
            }
            VDAC_ChannelOutputSet(vdac_, channel, value);
            return true;
        }

        ValueT GetMaxDAValue() override
        {
            return max_value_;
        }

        uint8_t GetMaxChannels() override
        {
            return max_channels_;
        }

        bool WriteDACVoltage(
            uint8_t channel,
            unitsnet_cpp::ElectricPotential value) override
        {
            if (value.volts() < 0.0F ||
                value.volts() > reference_voltage_.volts())
            {
                return false;
            }
            return WriteDAC(
                channel,
                static_cast<ValueT>(
                    value.volts() * static_cast<float>(max_value_) /
                    reference_voltage_.volts()));
        }

        IDACChannel<ValueT>* CreateChannelObject(uint8_t channel) override
        {
            return new DACChannel_base<ValueT>(this, channel);
        }

    private:
        static ValueT ResolutionMax(uint8_t resolution_bits)
        {
            const uint32_t type_max = std::numeric_limits<ValueT>::max();
            const uint32_t resolution_max = resolution_bits >= 32
                ? std::numeric_limits<uint32_t>::max()
                : (uint32_t{1} << resolution_bits) - 1U;
            return static_cast<ValueT>(
                resolution_max < type_max ? resolution_max : type_max);
        }

        VDAC_TypeDef* vdac_;
        unitsnet_cpp::ElectricPotential reference_voltage_;
        uint8_t max_channels_;
        ValueT max_value_;
    };
#endif
} // namespace LowLevelEmbedded
