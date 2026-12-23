#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;
in vec4 fragPosLightSpaceIsland;

out vec4 fColor;

// lumina directionala (soare ziua, luna noaptea): directia SPRE lumina, in eye space
uniform vec3 lightDir;
uniform vec3 lightColor;

// lumina spot a farului: pozitie si directie in eye space
uniform vec3 spotPosEye;
uniform vec3 spotDirEye;
uniform vec3 spotColor;
uniform float spotCutOff;       // cos(unghiul interior) - lumina plina
uniform float spotOuterCutOff;  // cos(unghiul exterior) - aici lumina ajunge la 0

// felinarele: lumini punctiforme (pozitii in eye space)
#define MAX_POINT_LIGHTS 24
uniform int numPointLights;                          // cate sunt aprinse (0 ziua)
uniform vec3 pointLightPosEye[MAX_POINT_LIGHTS];
uniform vec3 pointLightColor;

// ceata
uniform float fogDensity;
uniform vec3 fogColor;

// 1 = flat (poligonal), 0 = smooth
uniform int flatShading;

uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2DShadow shadowMap;
uniform sampler2DShadow shadowMapIsland;   // a doua harta: doar insula din larg

float ambientStrength = 0.2f;
float specularStrength = 0.5f;
float shininess = 32.0f;

// flat: normala fetei, calculata din cum variaza pozitia intre pixelii vecini (derivate de ecran);
// smooth: normala interpolata intre varfuri
vec3 getNormal()
{
	if (flatShading == 1)
		return normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
	return normalize(fNormal);
}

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

// doua harti de umbre (idee de "cascaded shadow maps"): una stransa pe port (umbre clare),
// una doar pe insula din larg, care e prea departe pentru prima
float computeShadow(vec3 normalEye)
{
	float bias = max(0.002f * (1.0f - dot(normalEye, normalize(lightDir))), 0.0003f);
	bool inside;
	float s = shadowFromMap(shadowMap, fragPosLightSpace, bias, inside);
	if (inside)
		return s;
	return shadowFromMap(shadowMapIsland, fragPosLightSpaceIsland, bias, inside);   // 0 daca e si in afara ei
}

// Blinn-Phong pentru o singura lumina: diffuse + specular (fara ambient)
vec3 blinnPhong(vec3 normalEye, vec3 lightDirN, vec3 color, vec3 texDiffuse, vec3 texSpecular)
{
	vec3 viewDirN = normalize(-fPosEye.xyz);
	float diff = max(dot(normalEye, lightDirN), 0.0f);
	vec3 halfVector = normalize(lightDirN + viewDirN);
	float spec = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
	return color * (diff * texDiffuse + specularStrength * spec * texSpecular);
}

// lumina spot: ca o lumina punctiforma, dar doar in interiorul unui con
vec3 computeSpotLight(vec3 normalEye, vec3 texDiffuse, vec3 texSpecular)
{
	vec3 toLight = spotPosEye - fPosEye.xyz;
	float dist = length(toLight);
	vec3 lightDirN = toLight / dist;

	// theta = cosinusul unghiului dintre axa conului si directia spre fragment
	float theta = dot(-lightDirN, normalize(spotDirEye));
	// trecere lina intre conul interior si cel exterior (margini moi)
	float intensity = clamp((theta - spotOuterCutOff) / (spotCutOff - spotOuterCutOff), 0.0f, 1.0f);
	if (intensity <= 0.0f)
		return vec3(0.0f);

	// atenuare cu distanta (constante pentru o raza de ~200 m)
	float att = 1.0f / (1.0f + 0.022f * dist + 0.0019f * dist * dist);

	return intensity * att * blinnPhong(normalEye, lightDirN, spotColor, texDiffuse, texSpecular);
}

// lumina punctiforma: lumineaza in toate directiile, slabeste cu patratul distantei
vec3 computePointLight(vec3 normalEye, vec3 lightPosEye, vec3 texDiffuse, vec3 texSpecular)
{
	vec3 toLight = lightPosEye - fPosEye.xyz;
	float dist = length(toLight);
	vec3 lightDirN = toLight / dist;

	// atenuare pentru o raza de ~13 m (tabelul de coeficienti din laboratorul 8)
	float att = 1.0f / (1.0f + 0.35f * dist + 0.44f * dist * dist);

	return att * blinnPhong(normalEye, lightDirN, pointLightColor, texDiffuse, texSpecular);
}

void main()
{
	vec3 normalEye = getNormal();
	vec3 texDiffuse = texture(diffuseTexture, fTexCoords).rgb;
	vec3 texSpecular = texture(specularTexture, fTexCoords).rgb;

	vec3 ambient = ambientStrength * lightColor * texDiffuse;

	// soarele/luna arunca umbre; spotul nu (ar avea nevoie de propriul shadow map)
	float shadow = computeShadow(normalEye);
	vec3 sun = (1.0f - shadow) * blinnPhong(normalEye, normalize(lightDir), lightColor, texDiffuse, texSpecular);

	vec3 spot = computeSpotLight(normalEye, texDiffuse, texSpecular);
		vec3 points = vec3(0.0f);
	for (int i = 0; i < numPointLights; i++)
		points += computePointLight(normalEye, pointLightPosEye[i], texDiffuse, texSpecular);
				vec3 color = min(ambient + sun + spot + points, vec3(1.0f));

	// ceata exponentiala patratica: cu cat fragmentul e mai departe de camera, cu atat e mai "inghitit"
	float dist = length(fPosEye.xyz);
	float fogFactor = clamp(exp(-pow(fogDensity * dist, 2.0f)), 0.0f, 1.0f);
	fColor = vec4(mix(fogColor, color, fogFactor), 1.0f);
}