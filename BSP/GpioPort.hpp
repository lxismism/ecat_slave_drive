/**
 * @file GpioPort.hpp
 * @author lxlx (1729649497@qq.com)
 * @brief 其实我本不想写这个文件，因为这样感觉有点过度封装，并没有让调用更加清晰方便，
    但是考虑到以后不一定所有人都用hal库，本着做解耦的原则，还是写了这个文件
 * @version 0.1
 * @date 2026-12-20
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#pragma once

namespace bsp {

class GpioPort {
public:
    virtual ~GpioPort() = default;

    /* true = 高电平，false = 低电平 */
    virtual void write(bool high) noexcept = 0;

    /* 返回当前电平：true = 高，false = 低 */
    virtual bool read() noexcept = 0;

private:

};

} //bsp