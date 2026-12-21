/**
 * @file soes_bridge.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 
 * @version 0.1
 * @date 2026-12-21 11:19
 * 
 * @copyright Copyright (c) 2026
 * 
 */


#pragma once

namespace Module { class Lan9252; }
namespace ecat { class EcatApp; }

namespace soes_bridge {

void bind(Module::Lan9252& lan, ecat::EcatApp& app) noexcept;

} // namespace soes_bridge