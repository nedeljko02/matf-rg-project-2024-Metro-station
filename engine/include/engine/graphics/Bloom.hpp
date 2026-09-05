#ifndef BLOOM_HPP
#define BLOOM_HPP
#include <cstdint>

namespace engine::resources {
class Shader;
}

namespace engine::graphics {

class Bloom {
public:
    void initialize(int width, int height);

    void destroy();

    void begin();

    void pass();

    void end();

private:
    void blur_pass();

    void combine_pass();

    int m_width{0};
    int m_height{0};

    uint32_t m_hdr_fbo{0};
    uint32_t m_scene_color_texture{0};
    uint32_t m_bright_color_texture{0};
    uint32_t m_depth_rbo{0};

    uint32_t m_pingpong_fbo[2]{0, 0};
    uint32_t m_pingpong_texture[2]{0, 0};
    uint32_t m_quad_vao{0};
    uint32_t m_quad_vbo{0};
    int m_last_pingpong_index{0};

    engine::resources::Shader *m_blur_shader{nullptr};
    engine::resources::Shader *m_combine_shader{nullptr};
};

}// namespace engine::graphics
#endif//BLOOM_HPP