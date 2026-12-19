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

namespace bsp {

class Clock {

public:
    virtual ~Clock() = default;

    virtual uint32_t nowMs() noexcept = 0;
    virtual void delayMs(uint32_t ms) noexcept = 0;

private:

};


} //bsp