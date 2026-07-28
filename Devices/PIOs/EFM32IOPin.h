#pragma once

#include "LLE_IOPIN.h"
#include "em_gpio.h"

namespace LowLevelEmbedded
{
    class EFM32IOPin final : public IOPIN
    {
    public:
        EFM32IOPin(GPIO_Port_TypeDef port, unsigned int pin)
            : port_(port), pin_(pin)
        {
        }

        void Set() override
        {
            GPIO_PinOutSet(port_, pin_);
        }

        void Clear() override
        {
            GPIO_PinOutClear(port_, pin_);
        }

        bool GetValue() override
        {
            return GPIO_PinInGet(port_, pin_) != 0;
        }

        void Toggle() override
        {
            GPIO_PinOutToggle(port_, pin_);
        }

    private:
        GPIO_Port_TypeDef port_;
        unsigned int pin_;
    };

    class EFM32IOInvertedPin final : public IOPIN
    {
    public:
        EFM32IOInvertedPin(GPIO_Port_TypeDef port, unsigned int pin)
            : port_(port), pin_(pin)
        {
        }

        void Set() override
        {
            GPIO_PinOutClear(port_, pin_);
        }

        void Clear() override
        {
            GPIO_PinOutSet(port_, pin_);
        }

        bool GetValue() override
        {
            return GPIO_PinInGet(port_, pin_) == 0;
        }

        void Toggle() override
        {
            GPIO_PinOutToggle(port_, pin_);
        }

    private:
        GPIO_Port_TypeDef port_;
        unsigned int pin_;
    };
} // namespace LowLevelEmbedded
