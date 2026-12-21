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
    Obj.txcounter = test;
}

void DebugApp::onInputs() noexcept
{
    Obj.rxcounter = test;
}

bool DebugApp::onDcCheck() noexcept
{
    return true;
}

} // namespace ecat
