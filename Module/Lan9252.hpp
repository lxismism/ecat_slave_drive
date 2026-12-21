/**
 * @file Lan9252.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20 03:27
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include "GpioPort.hpp"
#include "SpiBus.hpp"
#include "bsp_clock.hpp"
#include <cstdint>

namespace Module {

class Lan9252 {


public:
    
    Lan9252(bsp::SpiBus& spi, bsp::GpioPort &cs, 
        bsp::GpioPort &rst, bsp::Clock &clock) noexcept;
    Lan9252(const Lan9252&) = delete;
    Lan9252& operator=(const Lan9252&) = delete;

    bool init() noexcept;
    bool reset() noexcept;

    bool read32(uint16_t addr, uint32_t &value) noexcept;
    bool write32(uint16_t addr, uint32_t value) noexcept;

    bool readCsr(uint16_t addr, void *buf, uint16_t len) noexcept;
    bool writeCsr(uint16_t addr,const void *buf, uint16_t len) noexcept;

    bool readPram(uint16_t addr, void *buf, uint16_t len) noexcept;
    bool writePram(uint16_t addr,const void *buf, uint16_t len) noexcept;


private:
    bool waitCsrNotBusy() noexcept;
    bool waitPramNotBusy(uint16_t cmd_reg) noexcept;
    bool waitPramAvail(uint16_t cmd_reg, uint32_t& status) noexcept;
    bool pramAbort(uint16_t cmd_reg) noexcept;

    bsp::SpiBus& spi_;
    bsp::GpioPort& cs_;
    bsp::GpioPort& rst_;
    bsp::Clock& clock_;

};



} //Module