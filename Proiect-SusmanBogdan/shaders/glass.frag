#version 410 core

out vec4 fColor;

uniform vec3 glassColor;
uniform float glassAlpha;   // 0 = invizibil, 1 = opac

void main()
{
	fColor = vec4(glassColor, glassAlpha);
}