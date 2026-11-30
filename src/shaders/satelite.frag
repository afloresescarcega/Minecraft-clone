R"zzz(
#version 330 core
uniform float time;
out vec4 fragment_color;

void main() {
    fragment_color = mod(floor(time), 2.0) == 0.0 ? vec4(1.0, 1.0, 0.0, 1.0) : vec4(1.0, 1.0, 1.0, 1.0);
}
)zzz"
