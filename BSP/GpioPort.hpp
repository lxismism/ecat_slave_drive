/**
 * @file GpioPort.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 其实我本不想写这个文件，因为这样感觉有点过度封装，并没有让调用更加清晰方便，
    但是考虑到以后不一定所有人都用hal库，本着做解耦的原则，还是写了这个文件
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include "main.h"
#include <cstdint>
namespace bsp {

class GpioPort final{
public:

    explicit GpioPort(GPIO_TypeDef *port, uint16_t pin) noexcept
        : port_(port), pin_(pin) {}    
    ~GpioPort() = default;

    void Pullup(void) noexcept { HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_SET); };
    void Pulldown(void) noexcept{ HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_RESET); };

    /* 返回当前电平：true = 高，false = 低 */
    bool read() noexcept { return HAL_GPIO_ReadPin(port_, pin_) == GPIO_PIN_SET; };

private:
    GPIO_TypeDef *port_;
    uint16_t pin_;

};

} // namespace bsp