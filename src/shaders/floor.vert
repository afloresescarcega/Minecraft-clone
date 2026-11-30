R"zzz(
#version 330 core
uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform vec4 light_position;
in vec4 vertex_position;
in vec3 normal;
flat out vec3 face_normal;
out vec4 world_position;
out vec4 light_direction;
void main() {
    face_normal = normal;
    world_position = vertex_position;
    light_direction = normalize(light_position - vertex_position);
    gl_Position = projection * view * model * vertex_position;
}
)zzz"
