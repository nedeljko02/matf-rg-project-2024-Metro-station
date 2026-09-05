//#shader vertex
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}

//#shader fragment
#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;

in vec3 FragPos;
in vec3 Normal;

uniform vec3 object_color;
uniform vec3 view_pos;

#define MAX_POINT_LIGHTS 6

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float cutoff;
    float outer_cutoff;
    float constant;
    float linear;
    float quadratic;
};

uniform PointLight point_lights[MAX_POINT_LIGHTS];
uniform int point_light_count;
uniform SpotLight spot_light;
uniform bool spot_light_enabled;

vec3 calc_point_light(PointLight light, vec3 normal, vec3 frag_pos, vec3 view_dir) {
    vec3 light_dir = normalize(light.position - frag_pos);
    float diff = max(dot(normal, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, normal);
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), 32.0);
    float dist = length(light.position - frag_pos);
    float attenuation = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
    vec3 diffuse = diff * light.color * object_color;
    vec3 specular = spec * light.color * 0.5;
    return (diffuse + specular) * light.intensity * attenuation;
}

vec3 calc_spot_light(SpotLight light, vec3 normal, vec3 frag_pos, vec3 view_dir) {
    vec3 light_dir = normalize(light.position - frag_pos);
    float diff = max(dot(normal, light_dir), 0.0);
    vec3 reflect_dir = reflect(-light_dir, normal);
    float spec = pow(max(dot(view_dir, reflect_dir), 0.0), 32.0);
    float dist = length(light.position - frag_pos);
    float attenuation = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
    float theta = dot(light_dir, normalize(-light.direction));
    float eps = light.cutoff - light.outer_cutoff;
    float intensity_factor = clamp((theta - light.outer_cutoff) / eps, 0.0, 1.0);
    vec3 diffuse = diff * light.color * object_color;
    vec3 specular = spec * light.color * 0.5;
    return (diffuse + specular) * light.intensity * attenuation * intensity_factor;
}

void main() {
    vec3 normal = normalize(Normal);
    vec3 view_dir = normalize(view_pos - FragPos);
    vec3 result = 0.05 * object_color;
    for (int i = 0; i < point_light_count; ++i) {
        result += calc_point_light(point_lights[i], normal, FragPos, view_dir);
    }
    if (spot_light_enabled) {
        result += calc_spot_light(spot_light, normal, FragPos, view_dir);
    }
    FragColor = vec4(result, 1.0);

    float brightness = dot(result, vec3(0.2126, 0.7152, 0.0722));
    if (brightness > 0.8) {
        BrightColor = vec4(result, 1.0);
    } else {
        BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
    }
}