/**
 * @file soes_bridge.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21 11:20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "soes_bridge.hpp"
#include "ecat_app.hpp"
#include "Lan9252.hpp"

#include <cstdint>

extern "C" {
#include "esc.h"
#include "ecat_slv.h"
}

extern "C" void Error_Handler(void);

namespace {

Module::Lan9252* g_lan9252 = nullptr;
ecat::EcatApp* g_app = nullptr;

constexpr uint16_t kPramBase = 0x1000u;

} // namespace

namespace soes_bridge {

void bind(Module::Lan9252& lan, ecat::EcatApp& app) noexcept
{
    g_lan9252 = &lan;
    g_app = &app;
}

} // namespace soes_bridge

extern "C" void ESC_read(uint16_t address, void *buf, uint16_t len)
{
    if (buf == nullptr || len == 0u || g_lan9252 == nullptr) {
        return;
    }

    if (address >= kPramBase) {
        (void)g_lan9252->readPram(address, buf, len);
    } else {
        uint8_t *out = static_cast<uint8_t *>(buf);
        uint16_t current_addr = address;
        uint16_t remaining = len;

        while (remaining > 0u) {
            uint16_t size = (remaining > 4u) ? 4u : remaining;

            if ((current_addr & 0x01u) != 0u) {
                size = 1u;
            } else if ((current_addr & 0x02u) != 0u) {
                size = ((size & 0x01u) != 0u) ? 1u : 2u;
            } else if (size == 3u) {
                size = 1u;
            }

            (void)g_lan9252->readCsr(current_addr, out, size);
            out += size;
            current_addr += size;
            remaining -= size;
        }
    }

    uint32_t alevent = 0u;
    (void)g_lan9252->readCsr(ESCREG_ALEVENT, &alevent, sizeof(alevent));
    ESCvar.ALevent = etohl(alevent);
}

extern "C" void ESC_write(uint16_t address, void *buf, uint16_t len)
{
    if (buf == nullptr || len == 0u || g_lan9252 == nullptr) {
        return;
    }

    if (address >= kPramBase) {
        (void)g_lan9252->writePram(address, buf, len);
    } else {
        const uint8_t *in = static_cast<const uint8_t *>(buf);
        uint16_t current_addr = address;
        uint16_t remaining = len;

        while (remaining > 0u) {
            uint16_t size = (remaining > 4u) ? 4u : remaining;

            if ((current_addr & 0x01u) != 0u) {
                size = 1u;
            } else if ((current_addr & 0x02u) != 0u) {
                size = ((size & 0x01u) != 0u) ? 1u : 2u;
            } else if (size == 3u) {
                size = 1u;
            }

            (void)g_lan9252->writeCsr(current_addr, in, size);
            in += size;
            current_addr += size;
            remaining -= size;
        }
    }

    uint32_t alevent = 0u;
    (void)g_lan9252->readCsr(ESCREG_ALEVENT, &alevent, sizeof(alevent));
    ESCvar.ALevent = etohl(alevent);
}

extern "C" void ESC_init(const esc_cfg_t *cfg)
{
    (void)cfg;

    if (g_lan9252 == nullptr || !g_lan9252->init()) {
        Error_Handler();
    }
}

extern "C" void ESC_reset(void)
{
    if (g_lan9252 != nullptr) {
        (void)g_lan9252->reset();
    }
}

extern "C" void cb_set_outputs(void)
{
    if (g_app != nullptr) {
        g_app->onOutputs();
    }
}

extern "C" void cb_get_inputs(void)
{
    if (g_app != nullptr) {
        g_app->onInputs();
    }
}