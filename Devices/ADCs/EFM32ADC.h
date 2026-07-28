#pragma once

#include "LLE_ADC.h"
#include "em_adc.h"

#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>

#if defined(ADC_COUNT) && (ADC_COUNT > 0)

namespace LowLevelEmbedded
{
    template <std::unsigned_integral ValueT>
    class EFM32ADC final : public IADC<ValueT>
    {
    public:
        using ConfigureChannelCallback =
            bool (*)(
                ADC_InitSingle_TypeDef& configuration,
                uint8_t channel,
                void* context);

        EFM32ADC(
            ADC_TypeDef* adc,
            const ADC_InitSingle_TypeDef& single_configuration,
            ConfigureChannelCallback configure_channel,
            unitsnet_cpp::ElectricPotential reference_voltage,
            uint8_t resolution_bits = 12,
            uint8_t max_channels = 8,
            uint32_t max_poll_iterations = 100000,
            void* callback_context = nullptr)
            : adc_(adc),
              single_configuration_(single_configuration),
              configure_channel_(configure_channel),
              callback_context_(callback_context),
              reference_voltage_(reference_voltage),
              resolution_bits_(resolution_bits),
              max_channels_(max_channels),
              max_poll_iterations_(max_poll_iterations)
        {
            const uint32_t numeric_max =
                std::numeric_limits<ValueT>::max();
            const uint32_t resolution_max = resolution_bits_ >= 32
                ? std::numeric_limits<uint32_t>::max()
                : (uint32_t{1} << resolution_bits_) - 1U;
            max_adc_value_ = static_cast<ValueT>(
                resolution_max < numeric_max ? resolution_max : numeric_max);
        }

        ValueT ReadADC(uint8_t channel) override
        {
            last_read_succeeded_ = false;
            if (adc_ == nullptr || configure_channel_ == nullptr ||
                channel >= max_channels_)
            {
                return 0;
            }

            ADC_InitSingle_TypeDef configuration = single_configuration_;
            if (!configure_channel_(
                    configuration,
                    channel,
                    callback_context_))
            {
                return 0;
            }

            ADC_InitSingle(adc_, &configuration);
            ADC_Start(adc_, adcStartSingle);

            uint32_t poll_count = 0;
            while ((adc_->STATUS & ADC_STATUS_SINGLEDV) == 0U &&
                   poll_count < max_poll_iterations_)
            {
                ++poll_count;
            }
            if ((adc_->STATUS & ADC_STATUS_SINGLEDV) == 0U)
            {
                return 0;
            }

            uint32_t result = ADC_DataSingleGet(adc_);
            if (result > static_cast<uint32_t>(max_adc_value_))
            {
                result = static_cast<uint32_t>(max_adc_value_);
            }
            last_read_succeeded_ = true;
            return static_cast<ValueT>(result);
        }

        ValueT GetMaxADCValue() override
        {
            return max_adc_value_;
        }

        uint8_t GetMaxChannels() override
        {
            return max_channels_;
        }

        unitsnet_cpp::ElectricPotential ReadVoltage(uint8_t channel) override
        {
            const ValueT result = ReadADC(channel);
            return unitsnet_cpp::ElectricPotential::from_volts(
                static_cast<float>(result) * reference_voltage_.volts() /
                static_cast<float>(max_adc_value_));
        }

        IADCChannel<ValueT>* CreateChannelObject(uint8_t channel) override
        {
            return new ADCChannel_base<ValueT>(this, channel);
        }

        [[nodiscard]] bool LastReadSucceeded() const
        {
            return last_read_succeeded_;
        }

        [[nodiscard]] ADC_TypeDef* Handle() const
        {
            return adc_;
        }

        void SetReferenceVoltage(
            unitsnet_cpp::ElectricPotential reference_voltage)
        {
            reference_voltage_ = reference_voltage;
        }

        void SetMaxPollIterations(uint32_t max_poll_iterations)
        {
            max_poll_iterations_ = max_poll_iterations;
        }

    private:
        ADC_TypeDef* adc_;
        ADC_InitSingle_TypeDef single_configuration_;
        ConfigureChannelCallback configure_channel_;
        void* callback_context_;
        unitsnet_cpp::ElectricPotential reference_voltage_;
        uint8_t resolution_bits_;
        uint8_t max_channels_;
        uint32_t max_poll_iterations_;
        ValueT max_adc_value_;
        bool last_read_succeeded_ = false;
    };
} // namespace LowLevelEmbedded

#endif
