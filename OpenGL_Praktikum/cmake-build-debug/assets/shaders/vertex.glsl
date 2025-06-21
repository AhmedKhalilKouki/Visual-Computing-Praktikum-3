#version 330 core

layout (location = 0) in vec3 vertex;
layout (location = 1) in vec3 color;

out vec4 passOn;

uniform mat4 model;
//uniform mat4 view;
//uniform mat4 projection;

void main(){
    gl_Position = model * vec4(vertex,1.0);
    passOn = vec4(color,1.0);

}
