#version 330 core
out vec4 FragColor;

// Inputs from vertex shader (already in view space)
in vec3 passOnColor;
in vec3 Normal_view;
in vec3 LightDir_view;
in vec3 ViewDir_view;

// Uniforms from C++ application
uniform vec3 lightColor;
uniform vec3 matSpecular;
uniform float matShininess;

void main()
{
    // Normalize all incoming vectors
    vec3 N = normalize(Normal_view);
    vec3 L = normalize(LightDir_view);
    vec3 V = normalize(ViewDir_view);

    // --- Ambient Component ---
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;

    // --- Diffuse Component ---
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * lightColor;

    // --- Specular Component ---
    vec3 R = reflect(-L, N); // reflect expects vector from light source
    float spec = pow(max(dot(V, R), 0.0), matShininess);
    vec3 specular = matSpecular * spec * lightColor;

    // --- Combine results ---
    vec3 result = (ambient + diffuse) * passOnColor + specular;
    FragColor = vec4(result, 1.0);
}