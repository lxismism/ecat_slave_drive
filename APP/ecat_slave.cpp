/**
 * @file ecat_slave.cpp
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "ecat_app.hpp"
#include "soes_bridge.hpp"

#include <atomic>
#include <cstdint>

extern "C" {
#include "esc.h"
#include "ecat_slv.h"
}

/* LAN9252 / ESC DC registers */
#define ESCREG_ESC_CONFIG         0x0141u
#define DC_SYNC_OUT               0x04u
#define ESCREG_CYCLIC_UNIT_CONTROL 0x0980u
#define SYNC_OUT_PDI_CONTROL      0x01u
#define ESCREG_SYNC_START_TIME    0x0990u
#define SYNC_START_OFFSET         (2342840u * 2u)

namespace {

esc_cfg_t g_cfg = {};
ecat::EcatSlave* g_self = nullptr;

void pdiIrqThunk(void *user)
{
    static_cast<ecat::EcatSlave *>(user)->onPdiIrq();
}

void sync0IrqThunk(void *user)
{
    static_cast<ecat::EcatSlave *>(user)->onSync0Irq();
}

void sync1IrqThunk(void *user)
{
    static_cast<ecat::EcatSlave *>(user)->onSync1Irq();
}

} // namespace

extern "C" void ecat_irq_enable(uint32_t mask)
{
    if (g_self != nullptr) {
        g_self->enableInterrupt(mask);
    }
}

extern "C" void ecat_irq_disable(uint32_t mask)
{
    if (g_self != nullptr) {
        g_self->disableInterrupt(mask);
    }
}

extern "C" uint16_t ecat_dc_check(void)
{
    if (g_self == nullptr) {
        return ALERR_DCINVALIDSYNCCFG;
    }
    return g_self->onDcCheck();
}

namespace ecat {

EcatSlave::EcatSlave(Module::Lan9252 &lan9252,
                     EcatApp &app,
                     bsp::Exti &pdiIrq,
                     bsp::Exti &sync0Irq,
                     bsp::Exti &sync1Irq,
                     bsp::Clock &clock) noexcept
    : lan9252_(lan9252),
      app_(app),
      pdiIrq_(pdiIrq),
      sync0Irq_(sync0Irq),
      sync1Irq_(sync1Irq),
      clock_(clock),
      pdiPending_(false),
      sync0Pending_(false),
      sync1Pending_(false)
{
}

bool EcatSlave::init() noexcept
{
    g_self = this;

    soes_bridge::bind(lan9252_, app_);

    pdiIrq_.setCallback(&pdiIrqThunk, this);
    sync0Irq_.setCallback(&sync0IrqThunk, this);
    sync1Irq_.setCallback(&sync1IrqThunk, this);

    g_cfg = esc_cfg_t{};
    g_cfg.user_arg = nullptr;
    g_cfg.use_interrupt = 1;
    g_cfg.watchdog_cnt = 2000;
    g_cfg.skip_default_initialization = false;
    g_cfg.esc_hw_interrupt_enable = ecat_irq_enable;
    g_cfg.esc_hw_interrupt_disable = ecat_irq_disable;
    g_cfg.esc_check_dc_handler = ecat_dc_check;
    ecat_slv_init(&g_cfg);

    /* LAN9252 host IRQ configuration (from Keten ESC_init):
     * IRQ_CFG = 0x054: enable IRQ, push-pull, active low;
     * INT_EN  = 0x05C: enable interrupt. */
    if (!lan9252_.write32(0x0054u, 0x00000101u)) {
        return false;
    }
    if (!lan9252_.write32(0x005Cu, 0x00000001u)) {
        return false;
    }
    {
        uint32_t irq_status = 0u;
        (void)lan9252_.read32(0x0058u, irq_status);
    }
    ESC_ALeventmaskwrite(0u);

    pdiIrq_.enable();
    sync0Irq_.enable();
    sync1Irq_.enable();

    return true;
}

void EcatSlave::run() noexcept
{
    if (sync0Pending_.exchange(false, std::memory_order_acq_rel)) {
        /* 触发一次 PDI 读取, 更新 ESCvar.ALevent/Time */
        ESC_read(ESCREG_LOCALTIME, (void *)&ESCvar.Time, sizeof(ESCvar.Time));
        DIG_process(DIG_PROCESS_APP_HOOK_FLAG | DIG_PROCESS_INPUTS_FLAG);
    }

    if (pdiPending_.exchange(false, std::memory_order_acq_rel)) {
        ESC_read(ESCREG_LOCALTIME, (void *)&ESCvar.Time, sizeof(ESCvar.Time));

        if ((ESCvar.ALevent & ESCREG_ALEVENT_SM2) != 0u) {
            if (ESCvar.dcsync == 0u) {
                DIG_process(DIG_PROCESS_OUTPUTS_FLAG |
                            DIG_PROCESS_APP_HOOK_FLAG |
                            DIG_PROCESS_INPUTS_FLAG |
                            DIG_PROCESS_WD_FLAG);
            } else {
                DIG_process(DIG_PROCESS_OUTPUTS_FLAG |
                            DIG_PROCESS_WD_FLAG);
            }
        }
    } else {
        ecat_slv_poll();
        DIG_process(DIG_PROCESS_WD_FLAG | DIG_PROCESS_OUTPUTS_FLAG);
    }
}

void EcatSlave::enableInterrupt(uint32_t mask) noexcept
{
    pdiIrq_.enable();

    if ((mask & ESCREG_ALEVENT_DC_SYNC0) != 0u) {
        sync0Irq_.enable();
        mask &= ~ESCREG_ALEVENT_DC_SYNC0;
    }
    if ((mask & ESCREG_ALEVENT_DC_SYNC1) != 0u) {
        sync1Irq_.enable();
    }

    ESC_ALeventmaskwrite(ESC_ALeventmaskread() | mask);
}

void EcatSlave::disableInterrupt(uint32_t mask) noexcept
{
    pdiIrq_.disable();

    if ((mask & ESCREG_ALEVENT_DC_SYNC0) != 0u) {
        sync0Irq_.disable();
        mask &= ~ESCREG_ALEVENT_DC_SYNC0;
    }
    if ((mask & ESCREG_ALEVENT_DC_SYNC1) != 0u) {
        sync1Irq_.disable();
    }

    ESC_ALeventmaskwrite(ESC_ALeventmaskread() & ~mask);
}

void EcatSlave::onPdiIrq() noexcept
{
    pdiPending_.store(true, std::memory_order_release);
}

void EcatSlave::onSync0Irq() noexcept
{
    if (ESCvar.dcsync == 0u) {
        ESCvar.dcsync = 1;
        ESCvar.synccounterlimit = 200;
    }
    sync0Pending_.store(true, std::memory_order_release);
}

void EcatSlave::onSync1Irq() noexcept
{
    sync1Pending_.store(true, std::memory_order_release);
}

void EcatSlave::onOutputs() noexcept
{
    app_.onOutputs();
}

void EcatSlave::onInputs() noexcept
{
    app_.onInputs();
}

uint32_t EcatSlave::enableDc() noexcept
{
    uint8_t data = 0u;

    /* 1. 检查主站是否使能了 DC sync output */
    ESC_read(ESCREG_ESC_CONFIG, &data, sizeof(data));
    if ((data & DC_SYNC_OUT) == 0u) {
        return 0u;
    }

    /* 2. 读取 SYNC0 周期时间，单位 ns */
    uint32_t cycleTime = 0u;
    ESC_read(ESCREG_SYNC0_CYCLE_TIME, &cycleTime, sizeof(cycleTime));
    cycleTime = etohl(cycleTime);
    if (cycleTime == 0u) {
        return 0u;
    }

    /* 3. 如果同步单元分配给 PDI，由从站配置起始时间和 SYNC0 */
    ESC_read(ESCREG_CYCLIC_UNIT_CONTROL, &data, sizeof(data));
    if (data == SYNC_OUT_PDI_CONTROL) {
        ESC_read(ESCREG_LOCALTIME, (void *)&ESCvar.Time, sizeof(ESCvar.Time));
        ESCvar.Time = etohl(ESCvar.Time);

        uint32_t startTime = ESCvar.Time + SYNC_START_OFFSET;
        ESC_write(ESCREG_SYNC_START_TIME, &startTime, sizeof(startTime));

        ESC_read(ESCREG_SYNC_ACT, &data, sizeof(data));
        data = (uint8_t)(data |
                         ESCREG_SYNC_ACT_ACTIVATED |
                         ESCREG_SYNC_SYNC0_EN);
        ESC_write(ESCREG_SYNC_ACT, &data, sizeof(data));

        bool activated = false;
        for (uint32_t timeout = 100000u; timeout > 0u; --timeout) {
            ESC_read(ESCREG_SYNC_ACT, &data, sizeof(data));
            if ((data & (ESCREG_SYNC_ACT_ACTIVATED | ESCREG_SYNC_SYNC0_EN)) ==
                (ESCREG_SYNC_ACT_ACTIVATED | ESCREG_SYNC_SYNC0_EN)) {
                activated = true;
                break;
            }
        }
        if (!activated) {
            return 0u;
        }
    }

    return cycleTime;
}

uint16_t EcatSlave::onDcCheck() noexcept
{
    ESCvar.dcsync = 1;
    ESCvar.synccounterlimit = 200;

    /* Keten's _dc_checker() sets dcsync=1 and returns 0 even if the
     * ESC_CONFIG DC_SYNC_OUT check is not yet visible at SAFEOP.
     * SYNC0 activation is configured by the master before OP. */
    (void)enableDc();
    return 0u;
}

} // namespace ecat