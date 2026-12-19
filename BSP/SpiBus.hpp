/**
 * @file SpiBus.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include <cstdint>
#include <cstddef>

namespace bsp{

class SpiBus {
public:
    virtual ~SpiBus() = default;

    virtual bool transfer(const uint8_t *tx, uint8_t *rx, std::size_t len) noexcept = 0;
    virtual bool write(const uint8_t *tx, std::size_t len) noexcept = 0;

private:


};


}  //bsp