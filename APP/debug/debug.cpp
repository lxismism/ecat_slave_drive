/**
 * @file debug.cpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "debug.hpp"
#include <stdint.h>

extern "C" {
#include "utypes.h"
}

uint32_t test = 0;

namespace ecat {

void DebugApp::onOutputs() noexcept
{
    /* RxPDO is 0x7000:01 -> Obj.rxcounter, updated by SOES before this hook. */
}

void DebugApp::onInputs() noexcept
{
    /* TxPDO is 0x6000:01 -> Obj.txcounter. */
    Obj.txcounter = test;
}

bool DebugApp::onDcCheck() noexcept
{
    return true;
}

} // namespace ecat
