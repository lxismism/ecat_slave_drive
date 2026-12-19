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

namespace bsp {



class Exti {
public:
    virtual ~Exti() = default;

    virtual void enable() noexcept = 0;
    virtual void disable() noexcept = 0;
};



} //bsp