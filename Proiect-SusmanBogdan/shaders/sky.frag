#version 410 core

in vec2 fNdc;
out vec4 fColor;

uniform mat4 invViewProj;    // inversa (proiectie * view fara translatie)
uniform vec3 sunDirWorld;    // directia spre soare / luna, in lume
uniform vec3 horizonColor;   // = culoarea cetii si a fundalului
uniform vec3 zenithColor;
uniform int night;           // 1 = noapte
uniform float skyFog;        // 0..1: cat de acoperit e cerul de ceata

// numar pseudo-aleator stabil pentru o celula (aceeasi celula -> acelasi numar)
float hash(vec3 p)
{
	p = fract(p * 0.3183099 + 0.1);
	p *= 17.0;
	return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

void main()
{
	// directia in care priveste camera prin acest pixel
	vec4 p = invViewProj * vec4(fNdc, 1.0, 1.0);
	vec3 dir = normalize(p.xyz / p.w);

	// gradient orizont -> zenit (radacina face trecerea mai lata langa orizont, ca in realitate)
	float h = max(dir.y, 0.0);
	vec3 sky = mix(horizonColor, zenithColor, pow(h, 0.5));

	float cosToSun = dot(dir, normalize(sunDirWorld));

	if (night == 0) {
		sky += vec3(1.0, 0.9, 0.7) * pow(max(cosToSun, 0.0), 256.0) * 0.6;    // haloul soarelui
		sky += vec3(1.0, 0.95, 0.85) * smoothstep(0.9995, 0.9998, cosToSun); // discul
	} else {
				// luna: disc putin mai mare, cu un halo rece in jur (lumina imprastiata in atmosfera)
		sky += vec3(0.85, 0.9, 1.0) * smoothstep(0.9988, 0.9992, cosToSun);
		sky += vec3(0.3, 0.35, 0.5) * pow(max(cosToSun, 0.0), 64.0) * 0.4;
		// stele: impartim cerul in celule mici; ~0.4% din celule au o stea; mai rare spre orizont
		vec3 cell = floor(dir * 300.0);
		float star = step(0.996, hash(cell)) * smoothstep(0.0, 0.2, dir.y);
		sky += vec3(star) * 0.9;
	}

	// sub orizont continuam cu culoarea orizontului (acolo e marea, oricum acoperita de ceata)
	if (dir.y < 0.0)
		sky = horizonColor;

	// ceata densa acopera si cerul
	sky = mix(sky, horizonColor, skyFog);

	fColor = vec4(sky, 1.0);
}