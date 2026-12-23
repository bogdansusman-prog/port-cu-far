#version 410 core

out vec4 fColor;

uniform vec3 rainColor;
uniform float rainAlpha;   // cat de transparenta e o picatura

void main()
{
	fColor = vec4(rainColor, rainAlpha);
}