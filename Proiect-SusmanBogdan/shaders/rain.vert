#version 410 core

layout(location=0) in vec3 vPosition;   // deja in coordonate lume

uniform mat4 view;
uniform mat4 projection;

void main()
{
	gl_Position = projection * view * vec4(vPosition, 1.0);
}