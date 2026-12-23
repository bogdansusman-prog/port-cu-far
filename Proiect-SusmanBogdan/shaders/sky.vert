#version 410 core

layout(location=0) in vec3 vPosition;   // colturile dreptunghiului, deja in coordonate ecran (-1..1)

out vec2 fNdc;

void main()
{
	fNdc = vPosition.xy;
	gl_Position = vec4(vPosition.xy, 0.0, 1.0);
}