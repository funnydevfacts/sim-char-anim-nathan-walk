// sim-char-anim-nathan-walk
// Character Animation course project: 10-joint forward-kinematics walk model for NathanHuman.
//
// The engine calls evaluateWalkCycle() once per frame with the current simulation time and
// asks for parent-relative joint rotations (radians). We synthesize a walking gait from sine
// waves only -- no forces, no dynamics, no contact physics. Pure forward kinematics.

#include "SimCharAnimNathanWalkPlugin.h"

#include <model/AnimationModel.h>
#include <model/ModelFactoryRegistry.h>
#include <plugin/IModelPluginService.h>
#include <plugin/PluginContext.h>
#include <plugin/IPluginServices.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_set>

namespace arkheon::sample::simcharanimnathanwalk {
namespace {

constexpr double kPi = 3.14159265358979323846;

// Simple file logger so we can prove, independent of the engine logger, whether the model
// registered and whether evaluate() is actually called each frame.
void diagLog(const std::string& msg) {
    static std::mutex mtx;
    std::lock_guard<std::mutex> lock(mtx);
    std::ofstream f("C:/N8RO/plugin_diag.log", std::ios::app);
    if (f) {
        f << msg << '\n';
    }
}

// --- Jump tuning constants (radians) ---
// Symmetric two-foot jump. On THIS model path the working axis for fore/aft leg motion is X
// (proven by the verified walk): hip flex = +X, knee flex = -X (bends back), ankle pitch = X.
constexpr double kJumpPeriod = 1.30;  // seconds per crouch->launch->tuck->land cycle
constexpr double kHipFlex    = 0.85;  // thigh forward rotation at deep bend
constexpr double kKneeFlex   = 1.30;  // knee flexion at deep bend
constexpr double kAnkleFlex  = 0.25;  // ankle pitch follow
constexpr double kArmReach   = 0.35;  // slight forward arm reach at deep bend
constexpr double kElbowBend  = 0.40;  // constant slight elbow flex

// Arm-down rest pose so the arms aren't stuck in a T-pose.
constexpr double kArmRestX = 1.25;
constexpr double kArmRestZ = 1.65;

// DIAGNOSTIC: freeze a constant deep pose (no jump motion) so the leg axes are easy to read
// in the viewer. Set to false to restore the animated jump cycle.
constexpr bool   kStaticDiag = true;
constexpr double kStaticBend = 0.85;

[[nodiscard]] bool hasJoint(
    const std::unordered_set<std::string>& availableJointIds,
    const char* jointId) {
    if (!jointId || *jointId == '\0') {
        return false;
    }
    if (availableJointIds.empty()) {
        return true;
    }
    return availableJointIds.find(jointId) != availableJointIds.end();
}

// Piecewise-linear "leg bend" envelope over the normalized jump phase u in [0,1).
// 0 = legs straight (launch / mid-air apex), 1 = deep bend (crouch / airborne tuck / landing).
[[nodiscard]] double legBendEnvelope(double u) {
    static constexpr double knots[][2] = {
        {0.00, 0.15}, {0.18, 1.00}, {0.34, -0.05}, {0.50, 0.35},
        {0.64, 0.05}, {0.74, 1.00}, {0.88, 0.20}, {1.00, 0.15},
    };
    constexpr int n = static_cast<int>(sizeof(knots) / sizeof(knots[0]));
    if (u <= knots[0][0]) return knots[0][1];
    if (u >= knots[n - 1][0]) return knots[n - 1][1];
    for (int i = 0; i < n - 1; ++i) {
        if (u >= knots[i][0] && u <= knots[i + 1][0]) {
            const double f = (u - knots[i][0]) / (knots[i + 1][0] - knots[i][0]);
            return knots[i][1] + (knots[i + 1][1] - knots[i][1]) * f;
        }
    }
    return knots[n - 1][1];
}

// Forward-kinematics JUMP cycle for the 10 required joints (symmetric two-foot jump).
[[nodiscard]] bool evaluateWalkCycle(
    const arkheon::astsim::AnimationModelInput& input,
    arkheon::astsim::AnimationModelOutput& output) {
    std::unordered_set<std::string> availableJointIds;
    availableJointIds.reserve(input.entity.joints.size());
    for (const auto& joint : input.entity.joints) {
        availableJointIds.insert(joint.jointId);
    }

    const double t = input.simulationTimeSeconds;
    double u = std::fmod(t, kJumpPeriod) / kJumpPeriod;
    if (u < 0.0) {
        u += 1.0;
    }

    static double lastLogT = -1.0e9;
    if (t - lastLogT >= 1.0) {
        lastLogT = t;
        diagLog("[EVAL] t=" + std::to_string(t) + " u=" + std::to_string(u)
            + " bend=" + std::to_string(legBendEnvelope(u))
            + " availableJoints=" + std::to_string(availableJointIds.size()));
    }

    // -------- "Just do something lively" mode --------
    // Goal: clearly visible, energetic motion -- flapping arms + moving legs. Exact anatomical
    // axis does not matter here; any changing value visibly animates the joint. We oscillate
    // every joint with simple sine waves so the whole body is obviously alive.
    const double phase    = t * 3.2;                              // lively tempo
    const double armWave  = std::sin(phase);                      // -1..1, arm flap
    const double legWave  = std::sin(phase);                      // leg march
    const double kneeWave = std::max(0.0, std::sin(phase * 2.0)); // quick knee pumps (>=0)

    output.clearExistingJointOverrides = true;
    output.jointOverrides.clear();

    // Arms flap up/down (big shoulder swing on Z, mirrored sides).
    if (hasJoint(availableJointIds, "leftShoulder")) {
        output.jointOverrides.push_back({"leftShoulder", 0.0, 0.0, -(1.0 + 0.9 * armWave)});
    }
    if (hasJoint(availableJointIds, "rightShoulder")) {
        output.jointOverrides.push_back({"rightShoulder", 0.0, 0.0, (1.0 + 0.9 * armWave)});
    }
    // Elbows bend in and out.
    if (hasJoint(availableJointIds, "leftElbow")) {
        output.jointOverrides.push_back({"leftElbow", 0.7 + 0.6 * armWave, 0.0, 0.0});
    }
    if (hasJoint(availableJointIds, "rightElbow")) {
        output.jointOverrides.push_back({"rightElbow", 0.7 + 0.6 * armWave, 0.0, 0.0});
    }
    // Hips march fore/aft (Y, anti-phase left/right).
    if (hasJoint(availableJointIds, "leftHip")) {
        output.jointOverrides.push_back({"leftHip", 0.0, 0.6 * legWave, 0.0});
    }
    if (hasJoint(availableJointIds, "rightHip")) {
        output.jointOverrides.push_back({"rightHip", 0.0, -0.6 * legWave, 0.0});
    }
    // Knees pump (Z, mirrored).
    if (hasJoint(availableJointIds, "leftKnee")) {
        output.jointOverrides.push_back({"leftKnee", 0.0, 0.0, -1.0 * kneeWave});
    }
    if (hasJoint(availableJointIds, "rightKnee")) {
        output.jointOverrides.push_back({"rightKnee", 0.0, 0.0, 1.0 * kneeWave});
    }
    // Ankles small follow.
    if (hasJoint(availableJointIds, "leftAnkle")) {
        output.jointOverrides.push_back({"leftAnkle", 0.0, 0.0, -0.2 * kneeWave});
    }
    if (hasJoint(availableJointIds, "rightAnkle")) {
        output.jointOverrides.push_back({"rightAnkle", 0.0, 0.0, 0.2 * kneeWave});
    }

    return !output.jointOverrides.empty();
}

} // namespace

int SimCharAnimNathanWalkPlugin::getInterfaceVersion() const {
    return 1;
}

arkheon::astlib::PluginMetadata SimCharAnimNathanWalkPlugin::getMetadata() const {
    arkheon::astlib::PluginMetadata metadata;
    metadata.setPluginId("sim-char-anim-nathan-walk");
    metadata.setVersion("1.0.0");
    metadata.setAuthor("Student project");
    return metadata;
}

void SimCharAnimNathanWalkPlugin::initialize(arkheon::astlib::PluginContext& context) {
    initialized_ = true;
    shutdown_ = false;
    animationRegistered_ = false;
    modelType_ = "animationModelNathanHuman";
    animationCode_ = "Walk Cycle";

    diagLog("==== [INIT] plugin initialize called, services=" + std::string(context.services ? "yes" : "null") + " ====");

    modelFactoryRegistry_ = nullptr;
    if (context.services) {
        auto* rawService = context.services->getService(arkheon::astsim::IModelPluginService::kPluginServiceId);
        auto* service = static_cast<arkheon::astsim::IModelPluginService*>(rawService);
        modelFactoryRegistry_ = service ? &service->modelFactoryRegistry() : nullptr;
        diagLog(std::string("[INIT] modelPluginService=") + (service ? "yes" : "null")
            + " modelFactoryRegistry=" + (modelFactoryRegistry_ ? "yes" : "null"));
    }
    if (!modelFactoryRegistry_) {
        diagLog("[INIT] ABORT: no modelFactoryRegistry");
        return;
    }

    auto* prototypeBase = modelFactoryRegistry_->getRegisteredPrototype(modelType_);
    auto* prototypeAnimationModel = dynamic_cast<arkheon::astsim::IAnimationModel*>(prototypeBase);
    diagLog(std::string("[INIT] modelType='") + modelType_ + "' prototypeBase="
        + (prototypeBase ? "yes" : "null") + " asAnimationModel="
        + (prototypeAnimationModel ? "yes" : "null"));
    if (!prototypeAnimationModel) {
        diagLog("[INIT] ABORT: prototype is not an IAnimationModel (model not loaded yet or name mismatch)");
        return;
    }

    animationRegistered_ = prototypeAnimationModel->registerAnimation(
        animationCode_,
        evaluateWalkCycle);
    diagLog(std::string("[INIT] registerAnimation('") + animationCode_ + "') = "
        + (animationRegistered_ ? "TRUE (success)" : "FALSE (failed)"));
}

void SimCharAnimNathanWalkPlugin::tick(double dt) {
    static_cast<void>(dt);
    if (!initialized_ || shutdown_ || !modelFactoryRegistry_) {
        return;
    }
}

void SimCharAnimNathanWalkPlugin::shutdown() {
    if (modelFactoryRegistry_) {
        if (animationRegistered_) {
            auto* prototypeBase = modelFactoryRegistry_->getRegisteredPrototype(modelType_);
            auto* prototypeAnimationModel = dynamic_cast<arkheon::astsim::IAnimationModel*>(prototypeBase);
            if (prototypeAnimationModel) {
                static_cast<void>(prototypeAnimationModel->registerAnimation(
                    animationCode_,
                    arkheon::astsim::IAnimationModel::AnimationEvaluationFunction {}));
            }
        }
    }
    animationRegistered_ = false;
    shutdown_ = true;
    modelFactoryRegistry_ = nullptr;
}

} // namespace arkheon::sample::simcharanimnathanwalk

extern "C" {

ARKHEON_ASTLIB_API arkheon::astlib::IPlugin* create_plugin() {
    return new arkheon::sample::simcharanimnathanwalk::SimCharAnimNathanWalkPlugin();
}

ARKHEON_ASTLIB_API void destroy_plugin(arkheon::astlib::IPlugin* plugin) {
    if (plugin) {
        delete plugin;
    }
}

ARKHEON_ASTLIB_API const char* get_plugin_signature() {
    return "ARKHEON_PLUGIN_V1";
}

} // extern "C"
