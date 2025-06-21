#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec3 aNormal;

// Outputs for the fragment shader
out vec3 passOnColor;
out vec3 Normal_view;   // Normal in view space
out vec3 LightDir_view; // Light direction in view space
out vec3 ViewDir_view;  // View direction in view space

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform vec3 lightPos; // Light position in world space

void main()
{
    // Calculate fragment position and normal in view space
    vec4 fragPos_view4 = view * model * vec4(aPos, 1.0);
    mat4 normalMatrix = transpose(inverse(view * model));
    Normal_view = vec3(normalMatrix * vec4(aNormal, 0.0));

    // Calculate light direction in view space
    vec4 lightPos_view4 = view * vec4(lightPos, 1.0);
    LightDir_view = vec3(lightPos_view4 - fragPos_view4);

    // Calculate view direction in view space (camera is at 0,0,0)
    ViewDir_view = -vec3(fragPos_view4);

    // Pass color to fragment shader
    passOnColor = aColor;

    // Final vertex position for clipping
    gl_Position = projection * fragPos_view4;
}