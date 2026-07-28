#pragma once

#include "LLE_IOPIN.h"
#include "LLE_SPI.h"
#include "em_usart.h"

#include <cstddef>
#include <cstdint>
#include <span>

#if defined(USART_COUNT) && (USART_COUNT > 0)

namespace LowLevelEmbedded
{
    class EFM32SPIAccess final : public ISPIAccess
    {
    public:
        using ConfigureModeCallback =
            bool (*)(USART_TypeDef* usart, SPIMode mode, void* context);

        explicit EFM32SPIAccess(
            USART_TypeDef* usart,
            uint8_t receive_fill = 0xFF,
            ConfigureModeCallback configure_mode = nullptr,
            void* callback_context = nullptr)
            : usart_(usart),
              receive_fill_(receive_fill),
              configure_mode_(configure_mode),
              callback_context_(callback_context)
        {
        }

        EFM32SPIAccess(
            USART_TypeDef* usart,
            IOPIN* chip_select,
            uint8_t receive_fill = 0xFF,
            ConfigureModeCallback configure_mode = nullptr,
            void* callback_context = nullptr)
            : EFM32SPIAccess(
                  usart,
                  receive_fill,
                  configure_mode,
                  callback_context)
        {
            single_chip_select_ = chip_select;
        }

        EFM32SPIAccess(
            USART_TypeDef* usart,
            std::span<IOPIN* const> chip_selects,
            uint8_t receive_fill = 0xFF,
            ConfigureModeCallback configure_mode = nullptr,
            void* callback_context = nullptr)
            : EFM32SPIAccess(
                  usart,
                  receive_fill,
                  configure_mode,
                  callback_context)
        {
            chip_selects_ = chip_selects;
        }

        void WriteSPI(
            uint8_t* data,
            size_t length,
            uint8_t cs_ID,
            SPIMode mode) override
        {
            if (!BeginTransaction(cs_ID, mode))
            {
                return;
            }

            for (size_t index = 0; index < length; ++index)
            {
                static_cast<void>(USART_SpiTransfer(usart_, data[index]));
            }
            EndTransaction();
        }

        void ReadWriteSPI(
            uint8_t* data,
            size_t length,
            uint8_t cs_ID,
            SPIMode mode) override
        {
            if (!BeginTransaction(cs_ID, mode))
            {
                return;
            }

            for (size_t index = 0; index < length; ++index)
            {
                data[index] = USART_SpiTransfer(usart_, data[index]);
            }
            EndTransaction();
        }

        void WriteThenReadSPI(
            uint8_t* writedata,
            size_t writelength,
            uint8_t* readdata,
            size_t readlength,
            uint8_t cs_ID,
            SPIMode mode) override
        {
            if (!BeginTransaction(cs_ID, mode))
            {
                return;
            }

            for (size_t index = 0; index < writelength; ++index)
            {
                static_cast<void>(
                    USART_SpiTransfer(usart_, writedata[index]));
            }
            for (size_t index = 0; index < readlength; ++index)
            {
                readdata[index] = USART_SpiTransfer(usart_, receive_fill_);
            }
            EndTransaction();
        }

        [[nodiscard]] USART_TypeDef* Handle() const
        {
            return usart_;
        }

        [[nodiscard]] bool LastTransferSucceeded() const
        {
            return last_transfer_succeeded_;
        }

        [[nodiscard]] uint8_t ReceiveFill() const
        {
            return receive_fill_;
        }

        void SetReceiveFill(uint8_t receive_fill)
        {
            receive_fill_ = receive_fill;
        }

        void SetChipSelect(IOPIN* chip_select)
        {
            single_chip_select_ = chip_select;
            chip_selects_ = {};
        }

        void SetChipSelects(std::span<IOPIN* const> chip_selects)
        {
            single_chip_select_ = nullptr;
            chip_selects_ = chip_selects;
        }

        void SetModeCallback(
            ConfigureModeCallback configure_mode,
            void* callback_context = nullptr)
        {
            configure_mode_ = configure_mode;
            callback_context_ = callback_context;
        }

    private:
        bool BeginTransaction(uint8_t cs_id, SPIMode mode)
        {
            last_transfer_succeeded_ = false;
            if (usart_ == nullptr)
            {
                return false;
            }

            if (configure_mode_ != nullptr &&
                !configure_mode_(usart_, mode, callback_context_))
            {
                return false;
            }

            active_chip_select_ = ResolveChipSelect(cs_id);
            if ((single_chip_select_ != nullptr || !chip_selects_.empty()) &&
                active_chip_select_ == nullptr)
            {
                return false;
            }
            if (active_chip_select_ != nullptr)
            {
                active_chip_select_->Set();
            }
            return true;
        }

        void EndTransaction()
        {
            if (active_chip_select_ != nullptr)
            {
                active_chip_select_->Clear();
                active_chip_select_ = nullptr;
            }
            last_transfer_succeeded_ = true;
        }

        IOPIN* ResolveChipSelect(uint8_t cs_id) const
        {
            if (single_chip_select_ != nullptr)
            {
                return single_chip_select_;
            }
            if (cs_id < chip_selects_.size())
            {
                return chip_selects_[cs_id];
            }
            return nullptr;
        }

        USART_TypeDef* usart_;
        uint8_t receive_fill_;
        IOPIN* single_chip_select_ = nullptr;
        std::span<IOPIN* const> chip_selects_;
        IOPIN* active_chip_select_ = nullptr;
        ConfigureModeCallback configure_mode_;
        void* callback_context_;
        bool last_transfer_succeeded_ = true;
    };
} // namespace LowLevelEmbedded

#endif
