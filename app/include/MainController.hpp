#ifndef MAINCONTROLLER_HPP
#define MAINCONTROLLER_HPP

#include <engine/core/Engine.hpp>
#include <engine/graphics/Bloom.hpp>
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

enum class EventState {
    Idle,
    TrainApproaching,
    TrainArrived,
    DoorsOpen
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

    EventState event_state() const {
        return m_event_state;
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

    void update_event_chain(float dt);

    void draw_scene();

    void draw_platform();

    void draw_ceiling();

    void draw_rails();

    void draw_pillars();

    void draw_lamps();

    void send_light_uniforms(engine::resources::Shader *shader);

    std::vector<PointLight> m_point_lights;
    SpotLight m_spot_light{};
    bool m_cursor_enabled{true};

    EventState m_event_state{EventState::Idle};
    float m_event_timer{0.0f};
    std::vector<float> m_point_light_base_intensity;
    glm::vec3 m_spot_light_base_position{};
    float m_spot_light_base_intensity{};

    engine::graphics::Bloom m_bloom;
};

}// namespace app

#endif//MAINCONTROLLER_HPP