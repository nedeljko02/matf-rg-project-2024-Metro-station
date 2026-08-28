#ifndef MAINCONTROLLER_HPP
#define MAINCONTROLLER_HPP

#include <engine/core/Engine.hpp>
#include <vector>

namespace app {

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    glm::vec3 position;
    glm::vec3 direction;
    glm::vec3 color;
    float intensity;
    float cutoff;
    float outer_cutoff;
    float constant;
    float linear;
    float quadratic;
};

class MainController final : public engine::core::Controller {
public:
    std::string_view name() const override {
        return "app::MainController";
    }

    std::vector<PointLight> &point_lights() {
        return m_point_lights;
    }

    SpotLight &spot_light() {
        return m_spot_light;
    }

private:
    void initialize() override;

    bool loop() override;

    void poll_events() override;

    void update() override;

    void begin_draw() override;

    void draw() override;

    void end_draw() override;

    void update_camera();

    void setup_lights();

    void draw_scene();

    void draw_platform();

    void draw_pillars();

    void send_light_uniforms(engine::resources::Shader *shader);

    std::vector<PointLight> m_point_lights;
    SpotLight m_spot_light{};
    bool m_cursor_enabled{true};
};

}// namespace app

#endif//MAINCONTROLLER_HPP