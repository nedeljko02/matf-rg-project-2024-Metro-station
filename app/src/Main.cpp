#include <MainController.hpp>
#include <engine/core/Engine.hpp>

namespace app {
class MetroStationApp final : public engine::core::App {
    void app_setup() override {
        auto main_controller = register_controller<MainController>();
        main_controller->after(engine::core::Controller::get<engine::core::EngineControllersEnd>());
    }
};
}

int main(int argc, char **argv) {
    return std::make_unique<app::MetroStationApp>()->run(argc, argv);
}