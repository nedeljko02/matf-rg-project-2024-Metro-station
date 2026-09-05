// clang-format off
#include <glad/glad.h>
// clang-format on
#include <engine/core/Engine.hpp>
#include <engine/graphics/Bloom.hpp>
#include <engine/resources/ResourcesController.hpp>

namespace engine::graphics {

void Bloom::initialize(int width, int height) {
    m_width = width;
    m_height = height;

    glGenFramebuffers(1, &m_hdr_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_hdr_fbo);
    uint32_t color_buffers[2];
    glGenTextures(2, color_buffers);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, color_buffers[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, color_buffers[i], 0);
    }
    m_scene_color_texture = color_buffers[0];
    m_bright_color_texture = color_buffers[1];
    uint32_t attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);

    glGenRenderbuffers(1, &m_depth_rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_depth_rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_depth_rbo);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glGenFramebuffers(2, m_pingpong_fbo);
    glGenTextures(2, m_pingpong_texture);
    for (int i = 0; i < 2; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_pingpong_fbo[i]);
        glBindTexture(GL_TEXTURE_2D, m_pingpong_texture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_pingpong_texture[i], 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    float quad_vertices[] = {
            -1.0f, 1.0f, 0.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f,
            1.0f, -1.0f, 1.0f, 0.0f,
            -1.0f, 1.0f, 0.0f, 1.0f,
            1.0f, -1.0f, 1.0f, 0.0f,
            1.0f, 1.0f, 1.0f, 1.0f};
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *) (2 * sizeof(float)));
    glBindVertexArray(0);

    // Bloom is responsible for its own shaders, same as e.g. the skybox
    // component - the user of this class should not need to know which
    // shaders bloom needs internally.
    auto resources = engine::core::Controller::get<engine::resources::ResourcesController>();
    m_blur_shader = resources->shader("blur");
    m_combine_shader = resources->shader("bloom_final");
}

void Bloom::destroy() {
    glDeleteFramebuffers(1, &m_hdr_fbo);
    glDeleteFramebuffers(2, m_pingpong_fbo);
    glDeleteTextures(1, &m_scene_color_texture);
    glDeleteTextures(1, &m_bright_color_texture);
    glDeleteTextures(2, m_pingpong_texture);
    glDeleteRenderbuffers(1, &m_depth_rbo);
    glDeleteVertexArrays(1, &m_quad_vao);
    glDeleteBuffers(1, &m_quad_vbo);
}

void Bloom::begin() {
    glBindFramebuffer(GL_FRAMEBUFFER, m_hdr_fbo);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Bloom::end() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Bloom::pass() {
    blur_pass();
    combine_pass();
}

void Bloom::blur_pass() {
    const int blur_amount = 10;
    bool horizontal = true;
    bool first_iteration = true;

    m_blur_shader->use();
    for (int i = 0; i < blur_amount; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_pingpong_fbo[horizontal ? 1 : 0]);
        m_blur_shader->set_bool("horizontal", horizontal);

        glActiveTexture(GL_TEXTURE0);
        if (first_iteration) {
            glBindTexture(GL_TEXTURE_2D, m_bright_color_texture);
            first_iteration = false;
        } else {
            glBindTexture(GL_TEXTURE_2D, m_pingpong_texture[horizontal ? 0 : 1]);
        }
        m_blur_shader->set_int("image", 0);

        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        horizontal = !horizontal;
    }
    m_last_pingpong_index = horizontal ? 0 : 1;
}

void Bloom::combine_pass() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_combine_shader->use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_scene_color_texture);
    m_combine_shader->set_int("scene", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_pingpong_texture[m_last_pingpong_index]);
    m_combine_shader->set_int("bloom_blur", 1);

    m_combine_shader->set_float("exposure", 0.65f);

    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

}// namespace engine::graphics