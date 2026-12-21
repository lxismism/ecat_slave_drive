/**
 * @file ecat_app.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

#include "SpiBus.hpp"
#include "bsp_clock.hpp"
#include "GpioPort.hpp"
#include "Exti.hpp"
#include "Lan9252.hpp"
#include <atomic>
#include <cstdint>

namespace ecat {

class EcatApp {

public:
    virtual ~EcatApp() = default;

    virtual void onOutputs() noexcept = 0;
    virtual void onInputs() noexcept = 0;
    virtual bool onDcCheck() noexcept = 0;


private:

};


class EcatSlave {
    
public:

    EcatSlave(Module::Lan9252& lan9252, EcatApp& app,
        bsp::Exti& pdiIrq, bsp::Exti& sync0Irq, bsp::Exti& sync1Irq,
        bsp::Clock& clock) noexcept;

    EcatSlave(const EcatSlave&) = delete;
    EcatSlave& operator=(const EcatSlave&) = delete;

    bool init() noexcept;
    void run() noexcept;
    void onPdiIrq() noexcept;
    void onSync0Irq() noexcept;
    void onSync1Irq() noexcept;

    void onOutputs() noexcept;
    void onInputs() noexcept;
    uint16_t onDcCheck() noexcept;

    void enableInterrupt(uint32_t mask) noexcept;
    void disableInterrupt(uint32_t mask) noexcept;


private:

    uint32_t enableDc() noexcept;

    Module::Lan9252& lan9252_;
    EcatApp& app_;
    bsp::Exti& pdiIrq_;
    bsp::Exti& sync0Irq_;
    bsp::Exti& sync1Irq_;
    bsp::Clock& clock_;

    std::atomic<bool> pdiPending_;
    std::atomic<bool> sync0Pending_;
    std::atomic<bool> sync1Pending_;

};





} //ecat