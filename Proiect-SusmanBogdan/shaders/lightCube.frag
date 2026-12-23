#version 410 core

out vec4 fColor;

// culoare proprie (obiect care "emite" lumina): nu depinde de nicio sursa de lumina
uniform vec3 emissiveColor;

void main()
{
    fColor = vec4(emissiveColor, 1.0f);
}