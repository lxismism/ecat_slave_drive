/**
 * @file SpiBus.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20 19:16
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "SpiBus.hpp"
#include "cmsis_gcc.h"
#include "stm32f4xx_hal.h"
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace bsp {

static constexpr std::size_t kMaxSpi = 6U;
SpiBus *map_[kMaxSpi] = {nullptr};

SpiBus::SpiBus(SPI_HandleTypeDef &impl) noexcept
    : impl_(impl) {}

SpiBus::~SpiBus() noexcept {
    for(std::size_t i = 0; i < kMaxSpi; ++i){
        if(map_[i] == this){
            map_[i] = nullptr;
        }
    }
}
    
bool SpiBus::init() noexcept{
    if(impl_.Instance == nullptr){
        return false;
    }

    SpiBus *existing = fromHandle(&impl_);
    if(existing == this){
        return true;
    }

    if(existing != nullptr){
        return false;
    }

    for(std::size_t i = 0; i < kMaxSpi; ++i){
        if(map_[i] == nullptr){
            map_[i] = this;
            return true;
        }
    }

    return false;


}

SpiBus *SpiBus::fromHandle(SPI_HandleTypeDef *hspi) noexcept{
    if(hspi == nullptr){
        return nullptr;
    }

    for(std::size_t i = 0; i < kMaxSpi; ++i){
        SpiBus *bus = map_[i];
        if((bus != nullptr) && (&bus->impl_ == hspi)){
            return bus;
        }
    }

    return nullptr;

}

bool SpiBus::transfer(const uint8_t *tx, uint8_t *rx, std::size_t len, uint32_t timeout_ms) noexcept {
    if(len == 0) return false;
    if(tx == nullptr || rx == nullptr) return false;
    if(len > 0xFFFF) return false;
    if(dma_busy_.load(std::memory_order_acquire)) return false;

    return HAL_SPI_TransmitReceive(&impl_, tx, rx,
         static_cast<uint16_t>(len), timeout_ms) == HAL_OK;

}

bool SpiBus::write(const uint8_t *tx, std::size_t len, uint32_t timeout_ms) noexcept {
    if(len == 0) return false;
    if(tx == nullptr) return false;
    if(len > 0xFFFF) return false;
    if(dma_busy_.load(std::memory_order_acquire)) return false;

    return HAL_SPI_Transmit(&impl_, tx, 
        static_cast<uint16_t>(len), timeout_ms) == HAL_OK;

}

bool SpiBus::startTransferDma(const uint8_t *tx, uint8_t *rx, 
    std::size_t len, DmaCallback cb, void *user) noexcept {
    
    if(len == 0) return false;
    if(tx == nullptr || rx == nullptr) return false;
    if(len > 0xFFFF) return false;
    bool expected = false;
    if(!dma_busy_.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return false;
    
    dma_done_.store(false, std::memory_order_release);
    dma_error_.store(false, std::memory_order_release);
    dma_cb_ = cb;
    dma_ctx_ = user;

    if(HAL_SPI_TransmitReceive_DMA(&impl_, tx, 
        rx, static_cast<uint16_t>(len)) != HAL_OK){
        
        dma_busy_.store(false, std::memory_order_release);
        dma_cb_ = nullptr;
        dma_ctx_ = nullptr;
        
            //done和error这两个flag不用在这处理么？

        return false;
    }
    return true;

}

bool SpiBus::transferDma(const uint8_t *tx, uint8_t *rx, 
        std::size_t len, uint32_t timeout_ms) noexcept {
        
    if(len == 0) return false;
    if(!startTransferDma(tx, rx, len, nullptr, nullptr))
        return false;
    
    const uint32_t start = HAL_GetTick();
    while (!dma_done_.load(std::memory_order_acquire) &&
        !dma_error_.load(std::memory_order_acquire)) {
        if(HAL_GetTick() - start > timeout_ms){
            abortDma();
            return false;
        }
        __NOP();
    }

    return !dma_error_.load(std::memory_order_acquire);
}

bool SpiBus::isDmaBusy() const noexcept{
    return dma_busy_.load(std::memory_order_acquire);
}

void SpiBus::abortDma() noexcept{
    if(dma_busy_.exchange(false, std::memory_order_acq_rel)){
        dma_cb_ = nullptr;
        dma_ctx_ = nullptr;
        (void)HAL_SPI_Abort(&impl_);
    }
}

void SpiBus::onTxRxCplt() noexcept{
    const DmaCallback cb = dma_cb_;
    void *const user = dma_ctx_;

    dma_cb_ = nullptr;
    dma_ctx_ = nullptr;

    dma_done_.store(true, std::memory_order_release);
    dma_busy_.store(false, std::memory_order_release);

    if(cb != nullptr){
        cb(user, true);
    }

}

void SpiBus::onError() noexcept{

    const DmaCallback cb = dma_cb_;
    void *const user = dma_ctx_;

    dma_cb_ = nullptr;
    dma_ctx_ = nullptr;

    dma_error_.store(true, std::memory_order_release);
    dma_busy_.store(false, std::memory_order_release);

    if(cb != nullptr){
        cb(user, false);
    }

}

} // namespace bsp


extern "C" void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi){
    bsp::SpiBus *bus = bsp::SpiBus::fromHandle(hspi);

    if(bus != nullptr){
        bus->onTxRxCplt();
    }
}

extern "C" void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi){
    bsp::SpiBus *bus = bsp::SpiBus::fromHandle(hspi);

    if(bus != nullptr){
        bus->onError();
    }

}