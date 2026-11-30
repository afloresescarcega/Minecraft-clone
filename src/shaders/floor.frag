R"zzz(
#version 330 core
in vec4 light_direction;
flat in vec3 face_normal;
in vec4 world_position;
uniform vec3 world_displacement;
uniform usampler2D noise_permutation;

int permutation(int index) {
    return int(texelFetch(noise_permutation, ivec2(index & 255, 0), 0).r);
}
out vec4 fragment_color;


float Fade(in float t)
{
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float Lerp(in float t, in float a, in float b)
{
    return a + t * (b - a);
}

float gradient(in int hash, in float x, in float y, in float z)
{
    int h = int(hash & 15);
    float u = 0.0;
    float v = 0.0;
    if(h < 8){
        u = x;
    } else {
        u = y;
    }

    if(h < 4){
        v = y;
    } else {
        if(h == 12 || h == 14){
            v = x;
        } else {
            v = z;
        }
    }
    // float u = h < 8 ? x : y;
    // float v = h < 4 ? y : h == 12 || h == 14 ? x : z;

    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

float perlin(in vec3 xyz){


    float x = xyz.x;
    float y = xyz.y;
    float z = xyz.z;
    
    int X = int(floor(x)) & 255;
    int Y = int(floor(y)) & 255;
    int Z = int(floor(z)) & 255;

    x -= floor(x);
    y -= floor(y);
    z -= floor(z);

    float u = Fade(x);
    float v = Fade(y);
    float w = Fade(z);

    int A  = permutation(X & 255) + Y;
    int AA = permutation(A & 255) + Z;
    int AB = permutation((A + 1) & 255) + Z;
    int B  = permutation((X + 1) & 255) + Y;
    int BA = permutation(B & 255) + Z;
    int BB = permutation((B + 1) & 255) + Z;

    return Lerp(w, Lerp(v, Lerp(u, gradient(permutation(AA & 255), x, y, z),
        gradient(permutation(BA & 255), x - 1, y, z)),
        Lerp(u, gradient(permutation(AB & 255), x, y - 1, z),
        gradient(permutation(BB & 255), x - 1, y - 1, z))),
        Lerp(v, Lerp(u, gradient(permutation((AA + 1) & 255), x, y, z - 1),
        gradient(permutation((BA + 1) & 255), x - 1, y, z - 1)),
        Lerp(u, gradient(permutation((AB + 1) & 255), x, y - 1, z - 1),
        gradient(permutation((BB + 1) & 255), x - 1, y - 1, z - 1))));
}

void main() {
    // fragment_color = vec4((1/world_position.x), 1.0 * (1/world_position.y), 1.0 * (1/world_position.z), 1.0);
	vec4 pos = world_position;
	float check_width = 5.0;
	// float i = floor(pos.x / check_width);
	// float j  = floor(pos.z / check_width);
    vec3 color;
    if(pos.y < 44.0){ // dirt
        if(pos.y < 30.0 + 10.0 * perlin(pos.xyz + check_width * floor(world_displacement/check_width) + .3)) { // cobble stone
            color = vec3(.56, .55, .49);
        } else { // grass
            color = vec3(0.6, 0.46, 0.32) +  .2 * perlin(pos.xyz + check_width * floor(world_displacement/check_width) + .3);
        }
    } else { // stone
        color = vec3(.12, .19, .08) +  .1 * perlin(pos.xyz + check_width * floor(world_displacement/check_width) + .3); // green floor
    }
	// vec3 color = mod(i + j, 2) * vec3(1.0, 1.0, 1.0);
	float dot_nl = dot(normalize(light_direction.xyz), face_normal);
	dot_nl = clamp(dot_nl, 0.2, 1.0);
	//color = clamp(dot_nl * color , 0.0, 1.0);
    color = clamp(dot_nl * color , 0.0, 1.0);
    fragment_color = vec4(color, 1.0);
	
}
)zzz"
