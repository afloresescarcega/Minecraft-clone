R"zzz(
#version 330 core
in vec4 light_direction;
flat in vec3 face_normal;
in vec4 world_position;
uniform vec3 world_displacement;
uniform usampler2D noise_permutation;
out vec4 fragment_color;

int permutation(int index) {
    return int(texelFetch(noise_permutation, ivec2(index & 255, 0), 0).r);
}

float Fade(in float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float Lerp(in float t, in float a, in float b) {
    return a + t * (b - a);
}

float gradient(in int hash, in float x, in float y, in float z) {
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : (h == 12 || h == 14 ? x : z);
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

float perlin(in vec3 xyz) {
    int X = int(floor(xyz.x)) & 255;
    int Y = int(floor(xyz.y)) & 255;
    int Z = int(floor(xyz.z)) & 255;

    float x = xyz.x - floor(xyz.x);
    float y = xyz.y - floor(xyz.y);
    float z = xyz.z - floor(xyz.z);

    float u = Fade(x);
    float v = Fade(y);
    float w = Fade(z);

    int A  = permutation(X) + Y;
    int AA = permutation(A) + Z;
    int AB = permutation(A + 1) + Z;
    int B  = permutation(X + 1) + Y;
    int BA = permutation(B) + Z;
    int BB = permutation(B + 1) + Z;

    return Lerp(w, Lerp(v, Lerp(u, gradient(permutation(AA), x, y, z),
        gradient(permutation(BA), x - 1, y, z)),
        Lerp(u, gradient(permutation(AB), x, y - 1, z),
        gradient(permutation(BB), x - 1, y - 1, z))),
        Lerp(v, Lerp(u, gradient(permutation(AA + 1), x, y, z - 1),
        gradient(permutation(BA + 1), x - 1, y, z - 1)),
        Lerp(u, gradient(permutation(AB + 1), x, y - 1, z - 1),
        gradient(permutation(BB + 1), x - 1, y - 1, z - 1))));
}

void main() {
    vec4 pos = world_position;
    float check_width = 5.0;
    float noise = perlin(pos.xyz + check_width * floor(world_displacement / check_width) + .3);
    vec3 color;
    if (pos.y < 44.0) {
        color = pos.y < 30.0 + 10.0 * noise ? vec3(.56, .55, .49) : vec3(0.6, 0.46, 0.32) + .2 * noise;
    } else {
        color = vec3(.12, .19, .08) + .1 * noise;
    }
    float dot_nl = clamp(dot(normalize(light_direction.xyz), face_normal), 0.2, 1.0);
    fragment_color = vec4(clamp(dot_nl * color, 0.0, 1.0), 1.0);
}
)zzz"
