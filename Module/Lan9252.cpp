/**
 * @file Lan9252.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21 06:04
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "Lan9252.hpp"

#include <cstdint>
#include <cstring>

namespace Module {

namespace {

/* LAN9252 SPI commands */
constexpr uint8_t kCmdFastRead = 0x0Bu;
constexpr uint8_t kCmdSerialWrite = 0x02u;

/* LAN9252 host registers */
constexpr uint16_t kRegIdRev = 0x0050u;
constexpr uint16_t kRegByteTest = 0x0064u;
constexpr uint16_t kRegHwCfg = 0x0074u;
constexpr uint16_t kRegResetCtrl = 0x01F8u;

constexpr uint32_t kChipId = 0x9252u;
constexpr uint32_t kByteTestValue = 0x87654321u;
constexpr uint32_t kResetCtrlRst = (1u << 6);
constexpr uint32_t kDigitalReset = 0x00000001u;
constexpr uint32_t kReady = (1u << 27);

/* LAN9252 CSR interface registers */
constexpr uint16_t kCsrDataReg = 0x0300u;
constexpr uint16_t kCsrCmdReg = 0x0304u;
constexpr uint32_t kCsrCmdBusy = (1u << 31);
constexpr uint32_t kCsrCmdRead = ((1u << 31) | (1u << 30));
constexpr uint32_t kCsrCmdWrite = (1u << 31);

/* LAN9252 PRAM FIFO registers */
constexpr uint16_t kPramRdFifoReg = 0x0000u;
constexpr uint16_t kPramWrFifoReg = 0x0020u;
constexpr uint16_t kPramRdAddrLenReg = 0x0308u;
constexpr uint16_t kPramRdCmdReg = 0x030Cu;
constexpr uint16_t kPramWrAddrLenReg = 0x0310u;
constexpr uint16_t kPramWrCmdReg = 0x0314u;

constexpr uint32_t kPramCmdBusy = (1u << 31);
constexpr uint32_t kPramCmdAbort = (1u << 30);
constexpr uint32_t kPramCmdAvail = (1u << 0);

constexpr uint32_t kTimeoutMs = 100u;
constexpr uint32_t kResetDelayMs = 10u;

constexpr uint32_t csrSize(uint16_t len) noexcept
{
    return static_cast<uint32_t>(len) << 16;
}

constexpr uint32_t pramSize(uint16_t len) noexcept
{
    return static_cast<uint32_t>(len) << 16;
}

constexpr uint32_t pramAddr(uint16_t addr) noexcept
{
    return static_cast<uint32_t>(addr) & 0xFFFFu;
}

constexpr uint32_t pramCount(uint32_t status) noexcept
{
    return (status >> 8) & 0x1Fu;
}

} // namespace

Lan9252::Lan9252(bsp::SpiBus& spi,
                 bsp::GpioPort& cs,
                 bsp::GpioPort& rst,
                 bsp::Clock& clock) noexcept
    : spi_(spi), cs_(cs), rst_(rst), clock_(clock){}

bool Lan9252::reset()noexcept{
    rst_.setLow();
    clock_.delayMs(kResetDelayMs);
    rst_.setHigh();
    clock_.delayMs(kResetDelayMs);
    return true;
}

bool Lan9252::read32(uint16_t addr, uint32_t &value)noexcept{

    uint8_t cmd[4] = {
        kCmdFastRead,
        static_cast<uint8_t>(addr >> 8U),
        static_cast<uint8_t>(addr & 0xFF),
        0x00U
    };

    uint8_t dummy[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t data[4]{0};
    cs_.setLow();
    const bool ok = spi_.write(cmd, 4U) &&
         spi_.transfer(dummy, data, 4U);
    cs_.setHigh();
    
    if(!ok){
        return false;
    }

    value = (
        (static_cast<uint32_t>(data[0]) & 0xFF) |
        (static_cast<uint32_t>(data[1]) << 8U)  |
        (static_cast<uint32_t>(data[2]) << 16U) |
        (static_cast<uint32_t>(data[3]) << 24U)
    );

    return true;

}

bool Lan9252::write32(uint16_t addr, uint32_t value)noexcept{

    uint8_t tx[7] = {
        kCmdSerialWrite,
        static_cast<uint8_t>(addr >> 8U),
        static_cast<uint8_t>(addr & 0xFF),
        static_cast<uint8_t>(value & 0xFF),
        static_cast<uint8_t>(value >> 8U),
        static_cast<uint8_t>(value >> 16U),
        static_cast<uint8_t>(value >> 24U)
    };
    cs_.setLow();
    const bool ok = spi_.write(tx, 7U);
    cs_.setHigh();

    return ok;
}

bool Lan9252::waitCsrNotBusy() noexcept{
    const uint32_t start = clock_.nowMs();
    uint32_t status = 0;
    for(;;){
        if(!read32(kCsrCmdReg, status)){
            return false;
        }
        if((status & kCsrCmdBusy) == 0U){
            return true;
        }
        if(clock_.nowMs() - start > kTimeoutMs){
            return false;
        }
    }
}


bool Lan9252::readCsr(uint16_t addr, void *buf, uint16_t len) noexcept
{
    if (buf == nullptr || addr >= 0x1000u ||
        (static_cast<uint32_t>(addr) + len) > 0x1000u ||
        (len != 1u && len != 2u && len != 4u)) {
        return false;
    }
    if (len == 2u && (addr & 0x01u) != 0u) {
        return false;
    }
    if (len == 4u && (addr & 0x03u) != 0u) {
        return false;
    }

    const uint32_t cmd = kCsrCmdRead | csrSize(len) | addr;
    if (!write32(kCsrCmdReg, cmd)) {
        return false;
    }
    if (!waitCsrNotBusy()) {
        return false;
    }

    uint32_t value = 0u;
    if (!read32(kCsrDataReg, value)) {
        return false;
    }
    std::memcpy(buf, &value, len);
    return true;
}

bool Lan9252::writeCsr(uint16_t addr, const void *buf, uint16_t len) noexcept
{
    if (buf == nullptr || addr >= 0x1000u ||
        (static_cast<uint32_t>(addr) + len) > 0x1000u ||
        (len != 1u && len != 2u && len != 4u)) {
        return false;
    }
    if (len == 2u && (addr & 0x01u) != 0u) {
        return false;
    }
    if (len == 4u && (addr & 0x03u) != 0u) {
        return false;
    }

    uint32_t value = 0u;
    std::memcpy(&value, buf, len);

    if (!write32(kCsrDataReg, value)) {
        return false;
    }

    const uint32_t cmd = kCsrCmdWrite | csrSize(len) | addr;
    if (!write32(kCsrCmdReg, cmd)) {
        return false;
    }
    return waitCsrNotBusy();
}

bool Lan9252::waitPramNotBusy(uint16_t cmd_reg) noexcept
{
    const uint32_t start = clock_.nowMs();
    uint32_t status = 0u;

    for (;;) {
        if (!read32(cmd_reg, status)) {
            return false;
        }
        if ((status & kPramCmdBusy) == 0u) {
            return true;
        }
        if ((clock_.nowMs() - start) > kTimeoutMs) {
            return false;
        }
    }
}

bool Lan9252::waitPramAvail(uint16_t cmd_reg, uint32_t& status) noexcept
{
    const uint32_t start = clock_.nowMs();

    for (;;) {
        if (!read32(cmd_reg, status)) {
            return false;
        }
        if ((status & kPramCmdAvail) != 0u) {
            return true;
        }
        if ((clock_.nowMs() - start) > kTimeoutMs) {
            return false;
        }
    }
}

bool Lan9252::pramAbort(uint16_t cmd_reg) noexcept
{
    if (!write32(cmd_reg, kPramCmdAbort)) {
        return false;
    }
    return waitPramNotBusy(cmd_reg);
}

bool Lan9252::readPram(uint16_t addr, void *buf, uint16_t len) noexcept
{
    if (buf == nullptr || addr < 0x1000u || len == 0u ||
        (static_cast<uint32_t>(addr) + len) > 0x2000u) {
        return false;
    }

    uint8_t *out = static_cast<uint8_t *>(buf);

    if (!pramAbort(kPramRdCmdReg)) {
        return false;
    }
    if (!write32(kPramRdAddrLenReg, pramSize(len) | pramAddr(addr))) {
        return false;
    }
    if (!write32(kPramRdCmdReg, kPramCmdBusy)) {
        return false;
    }

    uint32_t status = 0u;
    if (!waitPramAvail(kPramRdCmdReg, status)) {
        return false;
    }

    uint32_t cnt = pramCount(status);
    uint16_t remaining = len;
    uint16_t offset = 0u;
    const uint8_t first = static_cast<uint8_t>(addr & 0x03u);

    while (remaining > 0u) {
        if (cnt == 0u) {
            if (!waitPramAvail(kPramRdCmdReg, status)) {
                return false;
            }
            cnt = pramCount(status);
        }

        uint32_t word = 0u;
        if (!read32(kPramRdFifoReg, word)) {
            return false;
        }
        --cnt;

        uint8_t n = 0u;
        if (offset == 0u) {
            n = static_cast<uint8_t>(
                ((4u - first) > remaining) ? remaining : (4u - first));
            std::memcpy(out, reinterpret_cast<uint8_t *>(&word) + first, n);
        } else {
            n = static_cast<uint8_t>((remaining > 4u) ? 4u : remaining);
            std::memcpy(out + offset, &word, n);
        }

        remaining = static_cast<uint16_t>(remaining - n);
        offset = static_cast<uint16_t>(offset + n);
    }

    return waitPramNotBusy(kPramRdCmdReg);
}

bool Lan9252::writePram(uint16_t addr, const void *buf, uint16_t len) noexcept
{
    if (buf == nullptr || addr < 0x1000u || len == 0u ||
        (static_cast<uint32_t>(addr) + len) > 0x2000u) {
        return false;
    }

    const uint8_t *in = static_cast<const uint8_t *>(buf);

    if (!pramAbort(kPramWrCmdReg)) {
        return false;
    }
    if (!write32(kPramWrAddrLenReg, pramAddr(addr) | pramSize(len))) {
        return false;
    }
    if (!write32(kPramWrCmdReg, kPramCmdBusy)) {
        return false;
    }

    uint32_t status = 0u;
    if (!waitPramAvail(kPramWrCmdReg, status)) {
        return false;
    }

    uint32_t cnt = pramCount(status);
    uint16_t remaining = len;
    uint16_t offset = 0u;
    const uint8_t first = static_cast<uint8_t>(addr & 0x03u);

    while (remaining > 0u) {
        if (cnt == 0u) {
            if (!waitPramAvail(kPramWrCmdReg, status)) {
                return false;
            }
            cnt = pramCount(status);
        }

        uint32_t word = 0u;
        uint8_t n = 0u;
        if (offset == 0u) {
            n = static_cast<uint8_t>(
                ((4u - first) > remaining) ? remaining : (4u - first));
            std::memcpy(reinterpret_cast<uint8_t *>(&word) + first, in, n);
        } else {
            n = static_cast<uint8_t>((remaining > 4u) ? 4u : remaining);
            std::memcpy(&word, in + offset, n);
        }

        if (!write32(kPramWrFifoReg, word)) {
            return false;
        }

        remaining = static_cast<uint16_t>(remaining - n);
        offset = static_cast<uint16_t>(offset + n);
        --cnt;
    }

    return waitPramNotBusy(kPramWrCmdReg);
}

bool Lan9252::init() noexcept
{
    if (!spi_.init()) {
        return false;
    }
    if (!reset()) {
        return false;
    }

    uint32_t value = 0u;
    uint32_t start = 0u;

    /* 1. digital reset */
    if (!write32(kRegResetCtrl, kDigitalReset)) {
        return false;
    }
    start = clock_.nowMs();
    for (;;) {
        if (!read32(kRegResetCtrl, value)) {
            return false;
        }
        if ((value & kResetCtrlRst) == 0u) {
            break;
        }
        if ((clock_.nowMs() - start) > kTimeoutMs) {
            return false;
        }
    }

    /* 2. wait BYTE_TEST */
    start = clock_.nowMs();
    for (;;) {
        if (!read32(kRegByteTest, value)) {
            return false;
        }
        if (value == kByteTestValue) {
            break;
        }
        if ((clock_.nowMs() - start) > kTimeoutMs) {
            return false;
        }
    }

    /* 3. wait HW_CFG.READY */
    start = clock_.nowMs();
    for (;;) {
        if (!read32(kRegHwCfg, value)) {
            return false;
        }
        if ((value & kReady) != 0u) {
            break;
        }
        if ((clock_.nowMs() - start) > kTimeoutMs) {
            return false;
        }
    }

    /* 4. check ID_REV */
    if (!read32(kRegIdRev, value)) {
        return false;
    }
    return ((value >> 16) == kChipId) && ((value & 0xFFu) >= 1u);
}



} // namespace Module