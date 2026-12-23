#version 410 core

layout(location=0) in vec3 vPosition;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform float time;
uniform mat4 lightSpaceTrMatrix;         // harta de umbre a portului
uniform mat4 lightSpaceTrMatrixIsland;   // harta de umbre a insulei din larg

out vec3 fNormal;
out vec4 fPosEye;
out vec4 fragPosLightSpace;
out vec4 fragPosLightSpaceIsland;

// un val sinusoidal; intoarce inaltimea si, prin grad, panta lui (derivata pe x si z)
float wave(vec2 p, vec2 dir, float amp, float wavelength, float speed, out vec2 grad) {
    float k = 2.0 * 3.14159265 / wavelength;           // numarul de unda
    float phase = k * (dot(dir, p) - speed * time);    // valul se deplaseaza pe directia dir
    grad = amp * k * cos(phase) * dir;
    return amp * sin(phase);
}

void main() {
    vec2 p = vPosition.xz;
    vec2 g1, g2, g3;

    // 3 valuri cu directii, lungimi si viteze diferite -> suprafata nu pare repetitiva
    float h = wave(p, normalize(vec2( 1.0,  0.3)), 0.15, 12.0, 1.5, g1)
            + wave(p, normalize(vec2(-0.4,  1.0)), 0.08,  6.0, 1.2, g2)
            + wave(p, normalize(vec2( 0.7, -0.8)), 0.05,  3.0, 0.9, g3);
    vec2 grad = g1 + g2 + g3;

    vec3 position = vec3(vPosition.x, h, vPosition.z);
    // normala suprafetei y = h(x,z) este (-dh/dx, 1, -dh/dz)
    vec3 normal = normalize(vec3(-grad.x, 1.0, -grad.y));

    // pozitia DUPA valuri, ca umbra sa urmareasca suprafata apei
    fragPosLightSpace = lightSpaceTrMatrix * model * vec4(position, 1.0);
    fragPosLightSpaceIsland = lightSpaceTrMatrixIsland * model * vec4(position, 1.0);

    fPosEye = view * model * vec4(position, 1.0);
    fNormal = normalize(normalMatrix * normal);
    gl_Position = projection * fPosEye;
}