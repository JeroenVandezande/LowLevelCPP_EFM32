#pragma once

#include "LLE_I2C.h"
#include "em_i2c.h"

#include <cstddef>
#include <cstdint>
#include <limits>

#if defined(I2C_COUNT) && (I2C_COUNT > 0)

namespace LowLevelEmbedded
{
    class EFM32I2CAccess final : public II2CAccess
    {
    public:
        explicit EFM32I2CAccess(
            I2C_TypeDef* i2c,
            uint32_t max_poll_iterations = 100000)
            : i2c_(i2c), max_poll_iterations_(max_poll_iterations)
        {
        }

        bool I2C_ReadMethod(
            uint8_t address,
            uint8_t* data,
            size_t length) override
        {
            if (!ValidLength(length) || length == 0)
            {
                return false;
            }

            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_READ;
            sequence.buf[0].data = data;
            sequence.buf[0].len = static_cast<uint16_t>(length);
            return Execute(sequence);
        }

        bool I2C_WriteMethod(
            uint8_t address,
            uint8_t* data,
            size_t length) override
        {
            if (!ValidLength(length))
            {
                return false;
            }

            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_WRITE;
            sequence.buf[0].data = data;
            sequence.buf[0].len = static_cast<uint16_t>(length);
            return Execute(sequence);
        }

        bool I2C_ReadWriteMethod(
            uint8_t address,
            uint8_t* data,
            size_t readLength,
            size_t writeLength) override
        {
            if (!ValidLength(readLength) || !ValidLength(writeLength) ||
                readLength == 0)
            {
                return false;
            }

            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_WRITE_READ;
            sequence.buf[0].data = data;
            sequence.buf[0].len = static_cast<uint16_t>(writeLength);
            sequence.buf[1].data = data;
            sequence.buf[1].len = static_cast<uint16_t>(readLength);
            return Execute(sequence);
        }

        bool I2C_Mem_Read(
            uint8_t address,
            uint8_t memAddress,
            uint8_t memAddSize,
            uint8_t* data,
            size_t length) override
        {
            if (memAddSize != 1 || !ValidLength(length) || length == 0)
            {
                return false;
            }

            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_WRITE_READ;
            sequence.buf[0].data = &memAddress;
            sequence.buf[0].len = 1;
            sequence.buf[1].data = data;
            sequence.buf[1].len = static_cast<uint16_t>(length);
            return Execute(sequence);
        }

        bool I2C_Mem_Write(
            uint8_t address,
            uint8_t memAddress,
            uint8_t memAddSize,
            uint8_t* data,
            size_t length) override
        {
            if (memAddSize != 1 || !ValidLength(length))
            {
                return false;
            }

            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_WRITE_WRITE;
            sequence.buf[0].data = &memAddress;
            sequence.buf[0].len = 1;
            sequence.buf[1].data = data;
            sequence.buf[1].len = static_cast<uint16_t>(length);
            return Execute(sequence);
        }

        bool I2C_IsDeviceReady(uint8_t address) override
        {
            I2C_TransferSeq_TypeDef sequence{};
            sequence.addr = address;
            sequence.flags = I2C_FLAG_WRITE;
            sequence.buf[0].data = nullptr;
            sequence.buf[0].len = 0;
            return Execute(sequence);
        }

        [[nodiscard]] I2C_TypeDef* Handle() const
        {
            return i2c_;
        }

        [[nodiscard]] I2C_TransferReturn_TypeDef LastResult() const
        {
            return last_result_;
        }

        [[nodiscard]] uint32_t MaxPollIterations() const
        {
            return max_poll_iterations_;
        }

        void SetMaxPollIterations(uint32_t max_poll_iterations)
        {
            max_poll_iterations_ = max_poll_iterations;
        }

    private:
        static bool ValidLength(size_t length)
        {
            return length <= std::numeric_limits<uint16_t>::max();
        }

        bool Execute(I2C_TransferSeq_TypeDef& sequence)
        {
            if (i2c_ == nullptr)
            {
                last_result_ = i2cTransferUsageFault;
                return false;
            }

            last_result_ = I2C_TransferInit(i2c_, &sequence);
            uint32_t poll_count = 0;
            while (last_result_ == i2cTransferInProgress &&
                   poll_count < max_poll_iterations_)
            {
                last_result_ = I2C_Transfer(i2c_);
                ++poll_count;
            }

            if (last_result_ == i2cTransferInProgress)
            {
                last_result_ = i2cTransferSwFault;
            }
            return last_result_ == i2cTransferDone;
        }

        I2C_TypeDef* i2c_;
        uint32_t max_poll_iterations_;
        I2C_TransferReturn_TypeDef last_result_ = i2cTransferDone;
    };
} // namespace LowLevelEmbedded

#endif
