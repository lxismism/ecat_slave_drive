/**
 * @file Exti.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include "stm32f4xx_hal.h"
#include <cstddef>
#include <cstdint>

namespace bsp {

class Exti final {
public:
    using Callback = void (*)(void *user);

    Exti(IRQn_Type irq, uint16_t pin) noexcept;
    ~Exti();

    Exti(const Exti &) = delete;
    Exti &operator=(const Exti &) = delete;

    void setCallback(Callback cb, void *user) noexcept;
    void enable() noexcept;
    void disable() noexcept;

    static void dispatch(uint16_t pin) noexcept;

private:
    static constexpr std::size_t kMaxExti = 16u;
    static Exti *instances_[kMaxExti];

    IRQn_Type irq_;
    uint16_t pin_;
    Callback cb_{nullptr};
    void *user_{nullptr};
};

} // namespace bsp