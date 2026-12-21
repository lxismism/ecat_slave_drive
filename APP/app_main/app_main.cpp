/**
 * @file app_main.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "app_main.h"

#include "debug.hpp"
#include "Exti.hpp"
#include "GpioPort.hpp"
#include "SpiBus.hpp"
#include "bsp_clock.hpp"
#include "Lan9252.hpp"
#include "ecat_app.hpp"

#include "main.h"
#include "spi.h"

namespace {

/* 依赖在前，被依赖的对象在后：C++ 按定义顺序构造 */
bsp::SpiBus spi_(hspi1);
bsp::GpioPort cs_(LAN9252_CS_GPIO_Port, LAN9252_CS_Pin);
bsp::GpioPort rst_(LAN9252_RST_GPIO_Port, LAN9252_RST_Pin);
bsp::Clock clock_;

Module::Lan9252 lan9252_(spi_, cs_, rst_, clock_);

bsp::Exti pdiIrq_(LAN9252_IRQ_EXTI_IRQn, LAN9252_IRQ_Pin);
bsp::Exti sync0Irq_(LAN9252_SYNC0_EXTI_IRQn, LAN9252_SYNC0_Pin);
bsp::Exti sync1Irq_(LAN9252_SYNC1_EXTI_IRQn, LAN9252_SYNC1_Pin);

ecat::DebugApp debugApp_;

ecat::EcatSlave ecatSlave_(lan9252_, debugApp_,
                           pdiIrq_, sync0Irq_, sync1Irq_, clock_);

} // namespace

extern "C" uint8_t ecat_app_init(void)
{
    return ecatSlave_.init() ? 1U : 0U;
}

extern "C" void ecat_app_run(void)
{
    ecatSlave_.run();
}
