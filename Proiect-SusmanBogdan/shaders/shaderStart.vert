#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;
out vec4 fragPosLightSpaceIsland;   // pozitia in harta de umbre a insulei din larg

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;
uniform mat4 lightSpaceTrMatrixIsland;

// leganarea copacilor in vant (swayAmount = 0 pentru toate celelalte obiecte).
// Deplasarea creste cu patratul inaltimii: trunchiul sta pe loc, coroana se misca cel mai mult.
// Faza vine din pozitia copacului (coloana de translatie a matricei model), ca sa nu se miste toti la fel.
uniform float swayAmount;    // cat se apleaca varful (m)
uniform vec3 swayDir;        // directia vantului, in lume
uniform float swayTime;
uniform float swayHeight;    // inaltimea copacului (m, in model)

vec4 applySway(vec4 worldPos, float localY)
{
	if (swayAmount <= 0.0)
		return worldPos;
	float h = clamp(localY / swayHeight, 0.0, 1.0);
	float h2 = h * h;
	float phase = dot(model[3].xz, vec2(0.37, 0.71));
	float gust = 0.65 + 0.35 * sin(swayTime * 0.6 + phase * 0.5);                  // rafale lente
	float bend = 0.55 + 0.45 * (0.7 * sin(swayTime * 1.6 + phase) + 0.3 * sin(swayTime * 2.9 + phase * 1.7));
	vec3 side = vec3(-swayDir.z, 0.0, swayDir.x);
	vec3 offset = swayDir * (swayAmount * h2 * bend * gust)                         // se apleaca dupa vant si revine
		+ side * (swayAmount * 0.2 * h2 * sin(swayTime * 2.3 + phase * 2.0));      // putin si lateral
	// frunzele tremura mai repede decat ramurile
	offset.y += swayAmount * 0.06 * h2 * sin(swayTime * 7.0 + dot(worldPos.xyz, vec3(1.3, 0.7, 1.1)));
	return worldPos + vec4(offset, 0.0);
}

void main() 
{
	vec4 worldPos = applySway(model * vec4(vPosition, 1.0f), vPosition.y);
	fPosEye = view * worldPos;
	fNormal = normalize(normalMatrix * vNormal);
	fTexCoords = vTexCoords;
	fragPosLightSpace = lightSpaceTrMatrix * worldPos;
	fragPosLightSpaceIsland = lightSpaceTrMatrixIsland * worldPos;
	gl_Position = projection * view * worldPos;
}