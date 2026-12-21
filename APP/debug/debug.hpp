#pragma once

#include "ecat_app.hpp"

namespace ecat {

class DebugApp final : public EcatApp {
public:
    void onOutputs() noexcept override;
    void onInputs() noexcept override;
    bool onDcCheck() noexcept override;
};

} // namespace ecat