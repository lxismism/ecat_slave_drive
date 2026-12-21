/**
 * @file bsp_clock.hpp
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
#include <cstdint>

namespace bsp {

class Clock final{

public:
    ~Clock() = default;

    uint32_t nowMs() noexcept{ return HAL_GetTick();}
    void delayMs(uint32_t ms) noexcept{ HAL_Delay(ms);}

private:

};


} //bsp