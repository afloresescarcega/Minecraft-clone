R"zzz(#version 330 core
layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;
uniform mat4 projection;
uniform mat4 model;
uniform mat4 view;
uniform vec4 light_position;
in vec4 vs_light_direction[];
in vec4 vs_camera_direction[];
in vec4 vs_normal[];
in vec2 vs_uv[];
out vec4 face_normal;
out vec4 light_direction;
out vec4 camera_direction;
out vec4 world_position;
out vec4 vertex_normal;
out vec2 uv_coords;
out float height;

void main() {
	int n = 0;

    // Vertices of the triangle ------
	vec3 a = gl_in[0].gl_Position.xyz;
	vec3 b = gl_in[1].gl_Position.xyz;
	vec3 c = gl_in[2].gl_Position.xyz;

    // Normals -----------------------
	vec3 u = normalize(b - a);
	vec3 v = normalize(c - a);

    /*
    * Consistent manner of choosing a same point for two triangles on a plane
    */
    float max_x = max(a.x, max(b.x, c.x));
    float max_y = max(a.y, max(b.y, c.y));
    float max_z = max(a.z, max(b.z, c.z));

    float check_width = 5.0;
    float i = floor(max_x / check_width);
	float j = floor(max_z / check_width);
    // temp.y = temp.y + (mod(i + j, 2) * check_width);

    // end of checkerboarding

    // vec3[3] temp;
    // temp[0] = vec3(gl_in[0].gl_Position.x, perlin(gl_in[0].gl_Position.xyz), gl_in[0].gl_Position.z);
    // temp[1] = vec3(gl_in[1].gl_Position.x, perlin(gl_in[1].gl_Position.xyz), gl_in[1].gl_Position.z);
    // temp[2] = vec3(gl_in[2].gl_Position.x, perlin(gl_in[2].gl_Position.xyz), gl_in[2].gl_Position.z);
    
    vec4[3] temp;

    temp[0] = vec4(a, 1.0);
    temp[1] = vec4(b, 1.0);
    temp[2] = vec4(c, 1.0);
    
    // float new_height = perlin(vec3(max_x, max_y, max_z));

    
    float new_height;
    if(max_x < 1.0){
        new_height = a.x;    
    } else {
        new_height = 1 / a.x;
    }
    temp[0].y = temp[0].y;
    temp[1].y = temp[1].y;
    temp[2].y = temp[2].y;

	face_normal = normalize(vec4(normalize(cross(u, v)), 0.0));
	for (n = 0; n < gl_in.length(); n++) {
        light_direction = normalize(vs_light_direction[n]);
        camera_direction = normalize(vs_camera_direction[n]);
        world_position = temp[n];
        vertex_normal = vs_normal[n];
        uv_coords = vs_uv[n];
        gl_Position = projection * view * model * temp[n];
        height = new_height;
        // conditionally render a whole cube if one of
        // the max_x or max_y is odd
        //if( perlin(vec3(max_x, max_y, max_z)) <= 0.5){
            EmitVertex();
        //}
	}
	EndPrimitive();
}
)zzz"
