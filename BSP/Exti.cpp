/**
 * @file Exti.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */


#include "Exti.hpp"

namespace bsp {

Exti *Exti::instances_[kMaxExti] = {};

Exti::Exti(IRQn_Type irq, uint16_t pin) noexcept
    : irq_(irq), pin_(pin)
{
    for (std::size_t i = 0; i < kMaxExti; ++i) {
        if (instances_[i] == nullptr) {
            instances_[i] = this;
            return;
        }
    }
}

Exti::~Exti()
{
    for (std::size_t i = 0; i < kMaxExti; ++i) {
        if (instances_[i] == this) {
            instances_[i] = nullptr;
            return;
        }
    }
}

void Exti::setCallback(Callback cb, void *user) noexcept
{
    cb_ = cb;
    user_ = user;
}

void Exti::enable() noexcept
{
    HAL_NVIC_ClearPendingIRQ(irq_);
    HAL_NVIC_EnableIRQ(irq_);
}

void Exti::disable() noexcept
{
    HAL_NVIC_DisableIRQ(irq_);
}

void Exti::dispatch(uint16_t pin) noexcept
{
    for (std::size_t i = 0; i < kMaxExti; ++i) {
        Exti *inst = instances_[i];
        if ((inst != nullptr) && (inst->pin_ == pin) && (inst->cb_ != nullptr)) {
            inst->cb_(inst->user_);
            return;
        }
    }
}

} // namespace bsp

extern "C" void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    bsp::Exti::dispatch(GPIO_Pin);
}