#include <MainController.hpp>
#include <engine/graphics/GraphicsController.hpp>
#include <engine/graphics/OpenGL.hpp>
#include <engine/platform/PlatformController.hpp>
#include <engine/resources/ResourcesController.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <spdlog/spdlog.h>
#include <string>

namespace app {

void MainController::initialize() {
    engine::graphics::OpenGL::enable_depth_testing();
    setup_lights();

    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    m_bloom.initialize(platform->window()->width(), platform->window()->height());

    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    camera->Position = glm::vec3(0.0f, 1.7f, 10.0f);
}

bool MainController::loop() {
    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    if (platform->key(engine::platform::KeyId::KEY_ESCAPE).state() == engine::platform::Key::State::JustPressed) {
        return false;
    }
    return true;
}

void MainController::poll_events() {
    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    if (platform->key(engine::platform::KeyId::KEY_F1).state() == engine::platform::Key::State::JustPressed) {
        m_cursor_enabled = !m_cursor_enabled;
        platform->set_enable_cursor(m_cursor_enabled);
    }
    if (platform->key(engine::platform::KeyId::KEY_E).state() == engine::platform::Key::State::JustPressed) {
        if (m_event_state == EventState::Idle) {
            m_event_state = EventState::TrainApproaching;
            m_event_timer = 0.0f;
            spdlog::info("Event chain: Idle -> TrainApproaching");
        }
    }
}

void MainController::update() {
    update_camera();
    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    update_event_chain(platform->dt());
}

void MainController::begin_draw() {
}

void MainController::draw() {
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();

    m_bloom.begin_scene_capture();
    engine::graphics::OpenGL::clear_buffers();
    draw_scene();
    draw_lamps();
    m_bloom.end_scene_capture();

    bool horizontal = true;
    bool first_iteration = true;
    const int blur_amount = 10;
    auto blur_shader = resources->shader("blur");
    blur_shader->use();
    for (int i = 0; i < blur_amount; ++i) {
        m_bloom.bind_pingpong_framebuffer(horizontal ? 1 : 0);
        blur_shader->set_bool("horizontal", horizontal);
        if (first_iteration) {
            m_bloom.bind_bright_texture(0);
            first_iteration = false;
        } else {
            m_bloom.bind_pingpong_texture(horizontal ? 0 : 1, 0);
        }
        blur_shader->set_int("image", 0);
        m_bloom.draw_quad();
        horizontal = !horizontal;
    }

    m_bloom.bind_default_framebuffer();
    engine::graphics::OpenGL::clear_buffers();
    auto combine_shader = resources->shader("bloom_final");
    combine_shader->use();
    m_bloom.bind_scene_texture(0);
    combine_shader->set_int("scene", 0);
    m_bloom.bind_pingpong_texture(horizontal ? 0 : 1, 1);
    combine_shader->set_int("bloom_blur", 1);
    combine_shader->set_float("exposure", 0.65f);
    m_bloom.draw_quad();
}

void MainController::end_draw() {
    engine::core::Controller::get<engine::platform::PlatformController>()->swap_buffers();
}

void MainController::setup_lights() {
    m_point_lights = {
            PointLight{glm::vec3(-8.0f, 5.0f, -8.0f), glm::vec3(1.0f, 0.85f, 0.6f), 2.0f, 1.0f, 0.09f, 0.032f},
            PointLight{glm::vec3(-4.0f, 5.0f, -8.0f), glm::vec3(1.0f, 0.85f, 0.6f), 2.0f, 1.0f, 0.09f, 0.032f},
            PointLight{glm::vec3(0.0f, 5.0f, -8.0f), glm::vec3(1.0f, 0.85f, 0.6f), 2.0f, 1.0f, 0.09f, 0.032f},
            PointLight{glm::vec3(4.0f, 5.0f, -8.0f), glm::vec3(1.0f, 0.85f, 0.6f), 2.0f, 1.0f, 0.09f, 0.032f},
            PointLight{glm::vec3(8.0f, 5.0f, -8.0f), glm::vec3(1.0f, 0.85f, 0.6f), 2.0f, 1.0f, 0.09f, 0.032f},
    };
    m_point_light_base_intensity.clear();
    for (const auto &light: m_point_lights) {
        m_point_light_base_intensity.push_back(light.intensity);
    }

    m_spot_light = SpotLight{
            glm::vec3(0.0f, 1.5f, -20.0f),
            glm::vec3(0.0f, 0.0f, 1.0f),
            glm::vec3(1.0f, 0.95f, 0.8f),
            2.0f,
            glm::cos(glm::radians(15.0f)),
            glm::cos(glm::radians(20.0f)),
            1.0f, 0.09f, 0.032f};
    m_spot_light_base_position = m_spot_light.position;
    m_spot_light_base_intensity = m_spot_light.intensity;
}

void MainController::update_event_chain(float dt) {
    const float approach_duration = 2.5f;
    const float arrival_duration = 2.5f;
    const float doors_open_duration = 3.0f;

    switch (m_event_state) {
        case EventState::Idle:
            break;

        case EventState::TrainApproaching: {
            m_event_timer += dt;
            float t = glm::clamp(m_event_timer / approach_duration, 0.0f, 1.0f);
            glm::vec3 target_position = m_spot_light_base_position + glm::vec3(0.0f, 0.0f, 15.0f);
            m_spot_light.position = glm::mix(m_spot_light_base_position, target_position, t);
            m_spot_light.intensity = glm::mix(m_spot_light_base_intensity, m_spot_light_base_intensity * 1.5f, t);
            if (m_event_timer >= approach_duration) {
                m_event_state = EventState::TrainArrived;
                m_event_timer = 0.0f;
                spdlog::info("Event chain: TrainApproaching -> TrainArrived");
            }
            break;
        }

        case EventState::TrainArrived: {
            m_event_timer += dt;
            float flicker = 1.0f + 0.3f * std::sin(m_event_timer * 20.0f);
            for (size_t i = 0; i < m_point_lights.size(); ++i) {
                m_point_lights[i].intensity = m_point_light_base_intensity[i] * flicker;
            }
            if (m_event_timer >= arrival_duration) {
                m_event_state = EventState::DoorsOpen;
                m_event_timer = 0.0f;
                spdlog::info("Event chain: TrainArrived -> DoorsOpen");
            }
            break;
        }

        case EventState::DoorsOpen: {
            m_event_timer += dt;
            for (size_t i = 0; i < m_point_lights.size(); ++i) {
                m_point_lights[i].intensity = m_point_light_base_intensity[i];
            }
            if (m_event_timer >= doors_open_duration) {
                m_event_state = EventState::Idle;
                m_event_timer = 0.0f;
                m_spot_light.position = m_spot_light_base_position;
                m_spot_light.intensity = m_spot_light_base_intensity;
                spdlog::info("Event chain: DoorsOpen -> Idle");
            }
            break;
        }
    }
}

void MainController::send_light_uniforms(engine::resources::Shader *shader) {
    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    shader->set_vec3("view_pos", camera->Position);
    shader->set_int("point_light_count", static_cast<int>(m_point_lights.size()));
    for (size_t i = 0; i < m_point_lights.size(); ++i) {
        std::string prefix = "point_lights[" + std::to_string(i) + "].";
        shader->set_vec3(prefix + "position", m_point_lights[i].position);
        shader->set_vec3(prefix + "color", m_point_lights[i].color);
        shader->set_float(prefix + "intensity", m_point_lights[i].intensity);
        shader->set_float(prefix + "constant", m_point_lights[i].constant);
        shader->set_float(prefix + "linear", m_point_lights[i].linear);
        shader->set_float(prefix + "quadratic", m_point_lights[i].quadratic);
    }
    shader->set_bool("spot_light_enabled", true);
    shader->set_vec3("spot_light.position", m_spot_light.position);
    shader->set_vec3("spot_light.direction", m_spot_light.direction);
    shader->set_vec3("spot_light.color", m_spot_light.color);
    shader->set_float("spot_light.intensity", m_spot_light.intensity);
    shader->set_float("spot_light.cutoff", m_spot_light.cutoff);
    shader->set_float("spot_light.outer_cutoff", m_spot_light.outer_cutoff);
    shader->set_float("spot_light.constant", m_spot_light.constant);
    shader->set_float("spot_light.linear", m_spot_light.linear);
    shader->set_float("spot_light.quadratic", m_spot_light.quadratic);
}

void MainController::draw_scene() {
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("lit");
    shader->use();
    shader->set_mat4("projection", graphics->projection_matrix());
    shader->set_mat4("view", graphics->camera()->view_matrix());
    send_light_uniforms(shader);

    draw_platform();
    draw_ceiling();
    draw_rails();
    draw_pillars();
}

void MainController::draw_platform() {
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("lit");
    auto floor = engine::core::Controller::get<engine::resources::ResourcesController>()->model("floor");

    const float tile_size = 4.0f;
    const float scale_factor = tile_size / 2.0f;
    for (int xi = -2; xi <= 2; ++xi) {
        for (int zi = -6; zi <= 1; ++zi) {
            glm::mat4 tile_model(1.0f);
            tile_model = glm::translate(tile_model, glm::vec3(xi * tile_size, 0.0f, zi * tile_size));
            tile_model = glm::scale(tile_model, glm::vec3(scale_factor));
            shader->set_mat4("model", tile_model);
            shader->set_vec3("object_color", glm::vec3(0.35f, 0.35f, 0.38f));
            floor->draw(shader);
        }
    }
}

void MainController::draw_ceiling() {
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("lit");
    auto floor = engine::core::Controller::get<engine::resources::ResourcesController>()->model("floor");

    const float tile_size = 4.0f;
    const float scale_factor = tile_size / 2.0f;
    for (int xi = -2; xi <= 2; ++xi) {
        for (int zi = -6; zi <= 1; ++zi) {
            glm::mat4 tile_model(1.0f);
            tile_model = glm::translate(tile_model, glm::vec3(xi * tile_size, 5.4f, zi * tile_size));
            tile_model = glm::rotate(tile_model, glm::radians(180.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            tile_model = glm::scale(tile_model, glm::vec3(scale_factor));
            shader->set_mat4("model", tile_model);
            shader->set_vec3("object_color", glm::vec3(0.18f, 0.18f, 0.2f));
            floor->draw(shader);
        }
    }
}

void MainController::draw_rails() {
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("lit");
    auto rail = engine::core::Controller::get<engine::resources::ResourcesController>()->model("rail");

    glm::mat4 rail_model(1.0f);
    rail_model = glm::translate(rail_model, glm::vec3(0.0f, 0.0f, 9.0f));
    rail_model = glm::rotate(rail_model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    rail_model = glm::scale(rail_model, glm::vec3(1.5f));
    shader->set_mat4("model", rail_model);
    shader->set_vec3("object_color", glm::vec3(0.3f, 0.2f, 0.15f));
    rail->draw(shader);
}

void MainController::draw_pillars() {
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("lit");
    auto pillar = engine::core::Controller::get<engine::resources::ResourcesController>()->model("pillar");

    float pillar_x_positions[] = {-8.0f, -4.0f, 0.0f, 4.0f, 8.0f};
    for (float x: pillar_x_positions) {
        glm::mat4 pillar_model(1.0f);
        pillar_model = glm::translate(pillar_model, glm::vec3(x, 0.0f, -8.0f));
        shader->set_mat4("model", pillar_model);
        shader->set_vec3("object_color", glm::vec3(0.6f, 0.6f, 0.62f));
        pillar->draw(shader);
    }
}

void MainController::draw_lamps() {
    auto shader = engine::core::Controller::get<engine::resources::ResourcesController>()->shader("emissive");
    auto graphics = engine::core::Controller::get<engine::graphics::GraphicsController>();
    auto light_model = engine::core::Controller::get<engine::resources::ResourcesController>()->model("light");

    shader->use();
    shader->set_mat4("projection", graphics->projection_matrix());
    shader->set_mat4("view", graphics->camera()->view_matrix());

    for (const auto &light: m_point_lights) {
        glm::mat4 lamp_model(1.0f);
        lamp_model = glm::translate(lamp_model, light.position);
        shader->set_mat4("model", lamp_model);
        shader->set_vec3("emissive_color", light.color * 3.0f);
        light_model->draw(shader);
    }
}

void MainController::update_camera() {
    auto platform = engine::core::Controller::get<engine::platform::PlatformController>();
    auto camera = engine::core::Controller::get<engine::graphics::GraphicsController>()->camera();
    float dt = platform->dt();
    if (platform->key(engine::platform::KEY_W).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::FORWARD, dt);
    }
    if (platform->key(engine::platform::KEY_S).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::BACKWARD, dt);
    }
    if (platform->key(engine::platform::KEY_A).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::LEFT, dt);
    }
    if (platform->key(engine::platform::KEY_D).state() == engine::platform::Key::State::Pressed) {
        camera->move_camera(engine::graphics::Camera::Movement::RIGHT, dt);
    }
    auto mouse = platform->mouse();
    camera->rotate_camera(mouse.dx, mouse.dy);
    camera->zoom(mouse.scroll);
}

}// namespace app
