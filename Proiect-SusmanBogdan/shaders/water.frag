#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec4 fragPosLightSpace;
in vec4 fragPosLightSpaceIsland;

out vec4 fColor;

uniform vec3 lightDir;
uniform vec3 lightColor;
uniform vec3 skyColor;

uniform vec3 spotPosEye;
uniform vec3 spotDirEye;
uniform vec3 spotColor;
uniform float spotCutOff;
uniform float spotOuterCutOff;

#define MAX_POINT_LIGHTS 24
uniform int numPointLights;
uniform vec3 pointLightPosEye[MAX_POINT_LIGHTS];
uniform vec3 pointLightColor;

uniform float fogDensity;
uniform vec3 fogColor;

uniform sampler2DShadow shadowMap;
uniform sampler2DShadow shadowMapIsland;

// umbra dintr-o harta de adancime (PCF 5x5 peste comparatia hardware);
// inside = false daca fragmentul e in afara zonei acoperite de harta
float shadowFromMap(sampler2DShadow map, vec4 posLightSpace, float bias, out bool inside)
{
	vec3 c = posLightSpace.xyz / posLightSpace.w * 0.5 + 0.5;
	inside = all(greaterThanEqual(c, vec3(0.0))) && all(lessThanEqual(c, vec3(1.0)));
	if (!inside)
		return 0.0;

	// fiecare esantion e deja o valoare intre 0 si 1 (interpolata biliniar) -> margini moi
	float shadow = 0.0;
	vec2 texelSize = 1.0 / vec2(textureSize(map, 0));
	for (int x = -2; x <= 2; x++)
		for (int y = -2; y <= 2; y++)
			shadow += 1.0 - texture(map, vec3(c.xy + vec2(x, y) * texelSize, c.z - bias));   // 1 = luminat, 0 = umbra
	return shadow / 25.0;
}

void main() {
    vec3 n = normalize(fNormal);
    vec3 l = normalize(lightDir);
    vec3 v = normalize(-fPosEye.xyz);

    // umbra pe apa: harta portului sau, in afara ei, harta insulei
    bool inside;
    float shadow = shadowFromMap(shadowMap, fragPosLightSpace, 0.001, inside);
    if (!inside)
        shadow = shadowFromMap(shadowMapIsland, fragPosLightSpaceIsland, 0.001, inside);
    float lit = 1.0 - shadow;

    vec3 deepColor    = vec3(0.02, 0.12, 0.18);
    vec3 shallowColor = vec3(0.05, 0.30, 0.35);

    // soare / luna
    float diff = max(dot(n, l), 0.0) * lit;
    vec3 h = normalize(l + v);
    float spec = pow(max(dot(n, h), 0.0), 128.0);

    float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);

    vec3 waterColor = mix(deepColor, shallowColor, diff * 0.5) * (0.3 + 0.7 * diff) * lightColor;
    // in umbra dispare sclipirea soarelui si apa reflecta un cer ceva mai intunecat
    vec3 color = mix(waterColor, skyColor * (1.0 - 0.3 * shadow), fresnel) + spec * lit * lightColor;

    // fasciculul farului pe apa
    vec3 toLight = spotPosEye - fPosEye.xyz;
    float dist = length(toLight);
    vec3 ls = toLight / dist;
    float theta = dot(-ls, normalize(spotDirEye));
    float intensity = clamp((theta - spotOuterCutOff) / (spotCutOff - spotOuterCutOff), 0.0, 1.0);
    float att = 1.0 / (1.0 + 0.022 * dist + 0.0019 * dist * dist);
    float spotDiff = max(dot(n, ls), 0.0);
    float spotSpec = pow(max(dot(n, normalize(ls + v)), 0.0), 128.0);
    color += intensity * att * spotColor * (spotDiff * shallowColor + spotSpec);


    // reflexiile felinarelor pe apa
    for (int i = 0; i < numPointLights; i++) {
        vec3 toP = pointLightPosEye[i] - fPosEye.xyz;
        float d = length(toP);
        vec3 lp = toP / d;
        float attP = 1.0 / (1.0 + 0.35 * d + 0.44 * d * d);
        float diffP = max(dot(n, lp), 0.0);
        float specP = pow(max(dot(n, normalize(lp + v)), 0.0), 128.0);
        color += attP * pointLightColor * (diffP * shallowColor + specP);
    }

    // ceata se aplica la final, peste toate luminile
    color = min(color, vec3(1.0));
    float distF = length(fPosEye.xyz);
    float fogFactor = clamp(exp(-pow(fogDensity * distF, 2.0)), 0.0, 1.0);
    fColor = vec4(mix(fogColor, color, fogFactor), 1.0);
}
