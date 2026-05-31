// sim-char-anim-nathan-walk
// Character Animation course project: 10-joint forward-kinematics walk model for NathanHuman.

#pragma once

#include <plugin/IPlugin.h>

#include <string>

namespace arkheon::astsim {
class ModelFactoryRegistry;
}

namespace arkheon::sample::simcharanimnathanwalk {

class SimCharAnimNathanWalkPlugin final
    : public arkheon::astlib::IPlugin {
public:
    SimCharAnimNathanWalkPlugin() = default;
    ~SimCharAnimNathanWalkPlugin() override = default;

    [[nodiscard]] int getInterfaceVersion() const override;
    [[nodiscard]] arkheon::astlib::PluginMetadata getMetadata() const override;

    void initialize(arkheon::astlib::PluginContext& context) override;
    void tick(double dt) override;
    void shutdown() override;

private:
    bool initialized_ = false;
    bool shutdown_ = false;
    bool animationRegistered_ = false;
    std::string modelType_ = "animationModelNathanHuman";
    std::string animationCode_ = "Walk Cycle";
    arkheon::astsim::ModelFactoryRegistry* modelFactoryRegistry_ = nullptr;
};

} // namespace arkheon::sample::simcharanimnathanwalk

extern "C" {
ARKHEON_ASTLIB_API arkheon::astlib::IPlugin* create_plugin();
ARKHEON_ASTLIB_API void destroy_plugin(arkheon::astlib::IPlugin* plugin);
ARKHEON_ASTLIB_API const char* get_plugin_signature();
}
