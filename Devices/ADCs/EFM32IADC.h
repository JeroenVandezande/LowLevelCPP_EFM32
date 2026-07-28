#pragma once

#include "LLE_ADC.h"
#include "em_iadc.h"

#include <concepts>
#include <cstdint>
#include <limits>

#if defined(IADC_COUNT) && (IADC_COUNT > 0)

namespace LowLevelEmbedded
{
    template <std::unsigned_integral ValueT>
    class EFM32IADC final : public IADC<ValueT>
    {
    public:
        using ConfigureChannelCallback =
            bool (*)(
                IADC_SingleInput_t& input,
                uint8_t channel,
                void* context);

        EFM32IADC(
            IADC_TypeDef* iadc,
            const IADC_SingleInput_t& single_input,
            ConfigureChannelCallback configure_channel,
            unitsnet_cpp::ElectricPotential reference_voltage,
            uint8_t resolution_bits = 12,
            uint8_t max_channels = 8,
            uint32_t max_poll_iterations = 100000,
            void* callback_context = nullptr)
            : iadc_(iadc),
              single_input_(single_input),
              configure_channel_(configure_channel),
              callback_context_(callback_context),
              reference_voltage_(reference_voltage),
              max_channels_(max_channels),
              max_poll_iterations_(max_poll_iterations),
              max_adc_value_(ResolutionMax(resolution_bits))
        {
        }

        ValueT ReadADC(uint8_t channel) override
        {
            last_read_succeeded_ = false;
            if (iadc_ == nullptr || configure_channel_ == nullptr ||
                channel >= max_channels_)
            {
                return 0;
            }

            IADC_SingleInput_t input = single_input_;
            if (!configure_channel_(input, channel, callback_context_))
            {
                return 0;
            }

            IADC_updateSingleInput(iadc_, &input);
            uint8_t stale_results = IADC_getSingleFifoCnt(iadc_);
            while (stale_results != 0U)
            {
                static_cast<void>(IADC_pullSingleFifoData(iadc_));
                --stale_results;
            }

            IADC_command(iadc_, iadcCmdStartSingle);

            uint32_t poll_count = 0;
            while ((IADC_getStatus(iadc_) & IADC_STATUS_SINGLEFIFODV) == 0U &&
                   poll_count < max_poll_iterations_)
            {
                ++poll_count;
            }
            if ((IADC_getStatus(iadc_) & IADC_STATUS_SINGLEFIFODV) == 0U)
            {
                return 0;
            }

            uint32_t result = IADC_pullSingleFifoResult(iadc_).data;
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

        [[nodiscard]] IADC_TypeDef* Handle() const
        {
            return iadc_;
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
        static ValueT ResolutionMax(uint8_t resolution_bits)
        {
            const uint32_t type_max = std::numeric_limits<ValueT>::max();
            const uint32_t resolution_max = resolution_bits >= 32
                ? std::numeric_limits<uint32_t>::max()
                : (uint32_t{1} << resolution_bits) - 1U;
            return static_cast<ValueT>(
                resolution_max < type_max ? resolution_max : type_max);
        }

        IADC_TypeDef* iadc_;
        IADC_SingleInput_t single_input_;
        ConfigureChannelCallback configure_channel_;
        void* callback_context_;
        unitsnet_cpp::ElectricPotential reference_voltage_;
        uint8_t max_channels_;
        uint32_t max_poll_iterations_;
        ValueT max_adc_value_;
        bool last_read_succeeded_ = false;
    };
} // namespace LowLevelEmbedded

#endif
