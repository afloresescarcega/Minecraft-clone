R"zzz(
#version 330 core
uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform float time;
in vec4 vertex_position;

void main() {
    float angle = (time - floor(time)) * -3.14 * 2.0;
    float s = sin(angle);
    float c = cos(angle);
    mat4 rot = mat4(c, -s, 0.0, 0.0,
                    s,  c, 0.0, 0.0,
                    0.0, 0.0, 1.0, 0.0,
                    0.0, 0.0, 0.0, 1.0);
    gl_Position = projection * view * model * rot * vertex_position;
}
)zzz"
