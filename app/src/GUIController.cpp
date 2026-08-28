#include <GUIController.hpp>
#include <MainController.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <engine/platform/PlatformController.hpp>
#include <imgui.h>

namespace app {

void GUIController::initialize() {
    set_enable(false);
}

void GUIController::poll_events() {
    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    if (platform->key(engine::platform::KeyId::KEY_F2).state() == engine::platform::Key::State::JustPressed) {
        set_enable(!is_enabled());
    }
}

void GUIController::draw() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto main_controller = engine::core::Controller::get<MainController>();
    graphics->begin_gui();
    ImGui::Begin("Metro Station - Lighting");

    ImGui::Text("Point lights (platform lamps)");
    auto &point_lights = main_controller->point_lights();
    for (size_t i = 0; i < point_lights.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::Text("Lamp %d", static_cast<int>(i + 1));
        ImGui::ColorEdit3("Color", &point_lights[i].color.x);
        ImGui::SliderFloat("Intensity", &point_lights[i].intensity, 0.0f, 5.0f);
        ImGui::PopID();
    }

    ImGui::Separator();
    ImGui::Text("Spot light (train headlight)");
    auto &spot_light = main_controller->spot_light();
    ImGui::ColorEdit3("Spot color", &spot_light.color.x);
    ImGui::SliderFloat("Spot intensity", &spot_light.intensity, 0.0f, 5.0f);

    ImGui::End();
    graphics->end_gui();
}

}// namespace app