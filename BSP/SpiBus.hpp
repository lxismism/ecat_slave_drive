/**
 * @file SpiBus.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20 18:47
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include <cstdint>
#include <cstddef>
#include <atomic>

#include "stm32f4xx_hal.h"

namespace bsp{

class SpiBus final {

public:
    using DmaCallback = void(*)(void *user, bool success);
    explicit SpiBus(SPI_HandleTypeDef& impl) noexcept;
    ~SpiBus();
    SpiBus(const SpiBus&) = delete;
    SpiBus& operator=(const SpiBus&) = delete;

    bool init() noexcept;
    bool transfer(const uint8_t *tx, uint8_t *rx, 
        std::size_t len, uint32_t timeout_ms = 100U) noexcept;
    bool write(const uint8_t *tx, std::size_t len, uint32_t timeout_ms = 100U) noexcept;
    bool startTransferDma(const uint8_t *tx, uint8_t *rx, std::size_t len,
        DmaCallback cb = nullptr, void *user = nullptr) noexcept;
    bool transferDma(const uint8_t *tx, uint8_t *rx, std::size_t len, uint32_t timeout_ms) noexcept;

    bool isDmaBusy() const noexcept;
    void abortDma() noexcept;
    static SpiBus *fromHandle(SPI_HandleTypeDef *hspi) noexcept;
    void onTxRxCplt() noexcept;
    void onError() noexcept;


private:

    SPI_HandleTypeDef &impl_;
    
    std::atomic<bool> dma_busy_{false};
    std::atomic<bool> dma_done_{false};
    std::atomic<bool> dma_error_{false};

    DmaCallback dma_cb_{nullptr};
    void *dma_ctx_{nullptr};

};

}  // namespace bsp