//
//  main.cpp
//  OpenGL Advances Lighting
//
//  Created by CGIS on 28/11/16.
//  Copyright � 2016 CGIS. All rights reserved.
//

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"
#include "Water.hpp"
#include "Rain.hpp"
#include "Seagulls.hpp"

#include <iostream>
#include <vector>
#include <string>

int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

bool isFullscreen = false;
int windowedX, windowedY, windowedW, windowedH;   // pozitia si marimea ferestrei de dinainte de full screen

const unsigned int SHADOW_WIDTH = 4096;
const unsigned int SHADOW_HEIGHT = 4096;

glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;
glm::mat4 projection;
GLuint projectionLoc;
glm::mat3 normalMatrix;
GLuint normalMatrixLoc;
glm::mat4 lightRotation;

glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;

gps::Camera myCamera(
	glm::vec3(0.0f, 5.0f, 25.0f),    // in spate, putin mai sus
	glm::vec3(0.0f, 10.0f, -37.0f),  // se uita spre far
	glm::vec3(0.0f, 1.0f, 0.0f));
float cameraSpeed = 8.0f;  // 2 m/s e prea incet pentru o scena de zeci de metri
float rotationSpeed = 60.0f; //grade pe secunda pentru q/e si j/l
float deltaTime = 0.0f; // cat a durat ultimul cadru, in secunde
float lastFrame = 0.0f;

int renderMode = 0; //0 = solid, 1 = wireframe, 2 = puncte


bool pressedKeys[1024];
GLfloat lightAngle;

gps::Model3D lighthouse;
gps::Model3D lamp;        // geamul lampii farului, desenat luminos
gps::Model3D screenQuad;
gps::Model3D land;
gps::Model3D pier;        // cheiul de lemn (kit Sketchfab, exportat in jurul originii)
// ---------------- casa de pe insula din larg ----------------
gps::Model3D islandHouse;     // casa + insulita

gps::Model3D huts[5];
struct HutPlacement {
	int model;
	glm::vec3 pos;
	float yaw;
};
std::vector<HutPlacement> hutRow = {
	{ 0, glm::vec3(-24.0f, 1.0f, 20.3f),  3.0f },
	{ 1, glm::vec3(-16.2f, 1.0f, 20.8f), -2.0f },
	{ 2, glm::vec3(-8.0f, 1.0f, 20.1f),  4.0f },
	{ 3, glm::vec3(0.2f, 1.0f, 20.6f), -3.0f },
	{ 4, glm::vec3(8.4f, 1.0f, 20.2f),  1.5f },
};

glm::mat4 hutMatrix(const HutPlacement& h) {
	glm::mat4 m = glm::translate(glm::mat4(1.0f), h.pos);
	return glm::rotate(m, glm::radians(h.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
}


gps::Model3D islandWindows;   // ferestrele - noaptea se aprind si palpaie
glm::mat4 islandMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(-35.0f, 0.2f, -120.0f));   // in larg, in stanga farului

bool flatMode = false;
gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;
gps::Shader glassShader;

glm::vec3 skyColor = glm::vec3(0.55f, 0.65f, 0.75f); // pana la skybox
glm::vec3 nightSkyColor = glm::vec3(0.02f, 0.03f, 0.07f);
bool nightMode = false;

// ceata: 0 = fara, 1 = pacla usoara, 2 = ceata densa (tasta F)
int fogLevel = 1;
const float fogDensities[3] = { 0.0f, 0.006f, 0.03f };


// lumina spot a farului
glm::vec3 lampPos = glm::vec3(0.05f, 21.4f, -37.1f);   // centrul camerei lampii (piesa Glass din lighthouse.obj)
float beamAngle = 0.0f;                                  // unghiul curent al fasciculului, in grade
float beamSpeed = 40.0f;                                 // grade pe secunda
glm::vec3 spotColor = glm::vec3(1.0f, 0.9f, 0.7f) * 4.0f;

// ---------------- felinare ----------------
gps::Model3D lampPole;     // stalpul de lemn (fix)
gps::Model3D lampLantern;  // felinarul care atarna (corp + maner) - se leagana
gps::Model3D lampGlow;     // sticla + flacara - desenate luminos

//nisip
gps::Model3D beach;
gps::Model3D road;            // drumul pavat far -> chei, ramura spre piata si piata (generate procedural)


// zoom: unghiul de vedere al proiectiei, schimbat cu rotita mouse-ului
float fov = 45.0f;

// ---------------- turul de prezentare ----------------
struct TourKey {
	glm::vec3 position;   // unde sta camera
	glm::vec3 target;     // spre ce se uita
};
// traseul ocoleste farul, stalpii si felinarele (verificat pe segmente)
std::vector<TourKey> tourKeys = {
	{ glm::vec3(0.0f,  6.0f,  45.0f), glm::vec3(0.0f,  8.0f, -37.0f) },  // intrarea: tot portul, farul in fundal
	{ glm::vec3(22.0f,  6.0f,  24.0f), glm::vec3(33.0f,  1.0f,  10.0f) },  // spre chei
	{ glm::vec3(44.0f,  5.0f,   2.0f), glm::vec3(30.0f,  2.0f,  10.0f) },  // de pe apa, cheiul din lateral
	{ glm::vec3(18.0f,  7.0f, -24.0f), glm::vec3(0.0f, 12.0f, -37.0f) },  // pe malul de nord, spre far
	{ glm::vec3(18.0f, 12.0f, -52.0f), glm::vec3(0.0f, 15.0f, -37.0f) },  // pe langa far, dinspre mare
	{ glm::vec3(-40.0f, 35.0f,  20.0f), glm::vec3(0.0f,  0.0f,  -5.0f) }   // sus: vedere peste tot portul
};
bool tourActive = false;
float tourTime = 0.0f;                  // secunde de la pornirea turului
const float tourSegmentDuration = 5.0f; // cat dureaza drumul intre doua puncte-cheie

// Catmull-Rom: curba care trece prin p1 (la t = 0) si p2 (la t = 1);
// p0 si p3 (vecinii) dau directia de intrare/iesire, deci trecerea prin puncte e lina
glm::vec3 catmullRom(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float t) {
	float t2 = t * t;
	float t3 = t2 * t;
	return 0.5f * ((2.0f * p1)
		+ (-p0 + p2) * t
		+ (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
		+ (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

void updateTour(float dt) {
	if (!tourActive)
		return;

	int n = (int)tourKeys.size();
	tourTime += dt;
	float total = tourSegmentDuration * n;
	if (tourTime >= total)
		tourTime -= total;                                   // turul se reia in bucla

	int i = (int)(tourTime / tourSegmentDuration);           // segmentul curent: de la punctul i la i+1
	float t = (tourTime - i * tourSegmentDuration) / tourSegmentDuration;   // 0..1 in segment

	const TourKey& k0 = tourKeys[(i - 1 + n) % n];
	const TourKey& k1 = tourKeys[i];
	const TourKey& k2 = tourKeys[(i + 1) % n];
	const TourKey& k3 = tourKeys[(i + 2) % n];

	glm::vec3 position = catmullRom(k0.position, k1.position, k2.position, k3.position, t);
	glm::vec3 target = catmullRom(k0.target, k1.target, k2.target, k3.target, t);
	myCamera.setLookAt(position, target);
}

// un felinar din scena: unde sta baza stalpului, cum e rotit si un decalaj de faza,
// ca sa nu se legene toate exact in acelasi ritm
struct Lamppost {
	glm::vec3 base;   // baza stalpului (coordonate lume)
	float rotY;       // rotatia in jurul verticalei, in grade (in model bratul e pe +X)
	float phase;      // decalajul legănării, in radiani
};

std::vector<Lamppost> lampposts = {
	// cheiul
	{ glm::vec3(29.6f, 1.75f,   7.4f),   0.0f, 0.0f },   // pe platforma cheiului
	{ glm::vec3(37.2f, 0.57f,  11.0f),   0.0f, 1.3f },   // capatul pasarelei
	// latura de est (spre chei), bratul spre mare = +X
	{ glm::vec3(28.5f, 1.0f,   18.0f),   0.0f, 2.1f },
	{ glm::vec3(28.5f, 1.0f,  -10.0f),   0.0f, 3.4f },
	{ glm::vec3(28.5f, 1.0f,  -22.0f),   0.0f, 0.4f },
	// latura de nord (spre far), bratul spre -Z
	{ glm::vec3(-8.0f, 1.0f,  -28.5f),  90.0f, 0.7f },
	{ glm::vec3( 8.0f, 1.0f,  -28.5f),  90.0f, 2.8f },
	{ glm::vec3(-20.0f, 1.0f, -28.5f),  90.0f, 1.9f },
	// latura de vest, bratul spre -X
	{ glm::vec3(-28.5f, 1.0f, -10.0f), 180.0f, 1.1f },
	{ glm::vec3(-28.5f, 1.0f,  10.0f), 180.0f, 2.5f },
	// taverna de pirati: doua la intrare, cu bratul spre terasa, si doua pe marginea terasei
	{ glm::vec3(-26.6f, 1.0f, -23.4f), 180.0f, 0.9f },
	{ glm::vec3(-26.6f, 1.0f, -12.6f), 180.0f, 2.2f },
	{ glm::vec3(-29.4f, 1.0f, -22.0f),   0.0f, 1.4f },
	{ glm::vec3(-29.4f, 1.0f, -14.0f),   0.0f, 3.1f },
	// latura de sud: felinarele de aici le pune addHutLanterns(), cate doua la usa fiecarei casute
};

// cate un felinar de fiecare parte a usii, la fiecare casuta din hutRow;
// pozitiile se calculeaza din matricea casutei, deci felinarele o urmeaza daca muti casuta
void addHutLanterns() {
	for (size_t i = 0; i < hutRow.size(); i++) {
		const HutPlacement& h = hutRow[i];
		glm::mat4 m = hutMatrix(h);
		// in modelul casutei usa e la mijlocul fetei dinspre +Z (fata e la z = 5.3)
		glm::vec3 left  = glm::vec3(m * glm::vec4(-2.0f, 0.0f, 6.5f, 1.0f));
		glm::vec3 right = glm::vec3(m * glm::vec4( 2.0f, 0.0f, 6.5f, 1.0f));
		// bratele spre usa: stalpul din stanga cu bratul pe +X, cel din dreapta pe -X
		lampposts.push_back({ left,  h.yaw,          0.7f * i });
		lampposts.push_back({ right, h.yaw + 180.0f, 0.7f * i + 1.9f });
	}
}

// puncte masurate din lantern.obj si glow.obj
const glm::vec3 lanternPivot = glm::vec3(0.813f, 3.0f, 0.0f);    // carligul de care atarna
const glm::vec3 glowCenter = glm::vec3(0.812f, 2.728f, 0.0f);  // centrul sticlei = sursa de lumina

glm::vec3 windDir = glm::vec3(1.0f, 0.0f, 0.0f);  // directia vantului (orizontala)
float windStrength = 0.0f;                         // 0 = calm; il seteaza updateWind() (tasta V, mai tare cand ploua)

const int MAX_POINT_LIGHTS = 24;   // la fel ca in shadere (10 pe margini + 2 la fiecare casuta)
glm::vec3 lanternColor = glm::vec3(1.0f, 0.7f, 0.4f) * 4.0f;  // portocaliu cald

// pozitia si orientarea stalpului in lume
glm::mat4 lamppostMatrix(const Lamppost& l) {
	glm::mat4 m = glm::translate(glm::mat4(1.0f), l.base);
	return glm::rotate(m, glm::radians(l.rotY), glm::vec3(0.0f, 1.0f, 0.0f));
}

// legănarea felinarului in jurul carligului (in coordonatele modelului)
glm::mat4 lanternSwing(const Lamppost& l) {
	float t = (float)glfwGetTime();
	// doua oscilatii suprapuse (una lenta si ampla, una rapida si mica) -> arata ca rafale, nu ca un metronom
	float angle = windStrength * (8.0f * sin(1.8f * t + l.phase) + 3.0f * sin(4.3f * t + 2.0f * l.phase));

	// vantul bate pe windDir -> felinarul se roteste in jurul axei orizontale perpendiculare pe vant;
	// axa e in coordonate lume, asa ca o aducem in coordonatele stalpului (care poate fi rotit)
	glm::vec3 axisWorld = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), windDir));
	glm::mat4 postRotation = glm::rotate(glm::mat4(1.0f), glm::radians(l.rotY), glm::vec3(0.0f, 1.0f, 0.0f));
	glm::vec3 axisLocal = glm::vec3(glm::inverse(postRotation) * glm::vec4(axisWorld, 0.0f));

	// rotatie in jurul carligului: mutam carligul in origine, rotim, il punem inapoi
	glm::mat4 m = glm::translate(glm::mat4(1.0f), lanternPivot);
	m = glm::rotate(m, glm::radians(angle), axisLocal);
	return glm::translate(m, -lanternPivot);
}

// unde e acum lumina felinarului (se misca odata cu el)
glm::vec3 lanternLightPos(const Lamppost& l) {
	return glm::vec3(lamppostMatrix(l) * lanternSwing(l) * glm::vec4(glowCenter, 1.0f));
}

// ---------------- barca ----------------
gps::Model3D boat;           // carena, puntea, metalul, plasticul
gps::Model3D boatWheel;      // carma (se va roti)
gps::Model3D boatThrottle;   // maneta de viteza (se va inclina)
gps::Model3D boatGlass;      // geamurile - desenate semi-transparent
gps::Model3D boatLightGreen; // luminile de navigatie
gps::Model3D boatLightRed;

float boatScale = 1.5f;                               // modelul are 4.6 m; o barca de pescari reala ~7 m
glm::vec3 boatPos = glm::vec3(34.5f, 0.8f, 7.35f);   // langa pasarela cheiului (partea de sud)
float boatYaw = 90.0f;                                // prova (+Z in model) spre larg (+X)

// piese masurate din fisierele barcii (coordonatele modelului)
const glm::vec3 wheelCenter = glm::vec3(0.0f, -0.083f, 0.98f);    // carma se roteste in jurul axei Z
const glm::vec3 throttlePivot = glm::vec3(-0.32f, 0.058f, 0.93f);   // mijlocul manetei: basculeaza pe loc, in jurul axei X
float wheelAngle = 0.0f;      // grade (A/D in cabina, la pasul urmator)
float throttleAngle = 0.0f;   // grade (W/S in cabina, la pasul urmator)


// inaltimea apei intr-un punct: ACEEASI formula ca in water.vert
float waveHeight(float x, float z, float t) {
	struct Wave { glm::vec2 dir; float amp, wavelength, speed; };
	static const Wave waves[3] = {
		{ glm::normalize(glm::vec2(1.0f,  0.3f)), 0.15f, 12.0f, 1.5f },
		{ glm::normalize(glm::vec2(-0.4f,  1.0f)), 0.08f,  6.0f, 1.2f },
		{ glm::normalize(glm::vec2(0.7f, -0.8f)), 0.05f,  3.0f, 0.9f }
	};
	float h = 0.0f;
	for (const Wave& w : waves) {
		float k = 2.0f * 3.14159265f / w.wavelength;
		h += w.amp * sin(k * (glm::dot(w.dir, glm::vec2(x, z)) - w.speed * t));
	}
	return h;
}

// rotatie in jurul unui punct (pivot), pe o axa data
glm::mat4 rotateAround(const glm::vec3& pivot, float degrees, const glm::vec3& axis) {
	glm::mat4 m = glm::translate(glm::mat4(1.0f), pivot);
	m = glm::rotate(m, glm::radians(degrees), axis);
	return glm::translate(m, -pivot);
}

// matricea barcii: pozitia + legănarea pe valuri (inaltime, tangaj, ruliu)
glm::mat4 boatMatrix() {
	float t = (float)glfwGetTime();
	float yaw = glm::radians(boatYaw);
	glm::vec3 forward = glm::vec3(sin(yaw), 0.0f, cos(yaw));    // unde e prova (+Z din model)
	glm::vec3 side = glm::vec3(cos(yaw), 0.0f, -sin(yaw));      // unde e +X din model
	const float halfLength = 2.0f * boatScale, halfWidth = 0.8f * boatScale;   // cresc odata cu barca

	// inaltimea apei la prova, la pupa si pe cele doua laterale
	glm::vec3 bow = boatPos + forward * halfLength, stern = boatPos - forward * halfLength;
	glm::vec3 right = boatPos + side * halfWidth, left = boatPos - side * halfWidth;
	float hBow = waveHeight(bow.x, bow.z, t), hStern = waveHeight(stern.x, stern.z, t);
	float hRight = waveHeight(right.x, right.z, t), hLeft = waveHeight(left.x, left.z, t);

	float heave = (hBow + hStern + hRight + hLeft) / 4.0f;               // cat urca barca
	float pitch = atan2(hBow - hStern, 2.0f * halfLength);               // prova sus/jos
	float roll = atan2(hRight - hLeft, 2.0f * halfWidth);                // inclinare laterala

	glm::mat4 m = glm::translate(glm::mat4(1.0f), boatPos + glm::vec3(0.0f, heave, 0.0f));
	m = glm::rotate(m, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	m = glm::rotate(m, -pitch, glm::vec3(1.0f, 0.0f, 0.0f));   // minus: rotatia pozitiva in jurul X coboara prova
	m = glm::rotate(m, roll, glm::vec3(0.0f, 0.0f, 1.0f));
	m = glm::scale(m, glm::vec3(boatScale));
	return m;
}

// ---------------- piata din centru: doua case de pescar fata in fata ----------------
// "Fishermanhouse" (CC-BY-4.0); casa B e oglindita si are lemnul gri-albastrui, ca sa nu para o clona.
// In model: usa e pe +Z, prispa pe +X (la B, pe -X), girueta (pestele) e un obiect separat.
gps::Model3D fisherHouseModel[2];
gps::Model3D fisherVaneModel[2];
struct FisherHouse {
	int model;          // 0 = A, 1 = B (oglindita)
	glm::vec3 pos;      // centrul bazei, pe platforma
	float yaw;          // grade
};
std::vector<FisherHouse> fisherHouses = {
	{ 0, glm::vec3(-13.0f, 1.0f, -4.0f),  90.0f },   // usa spre est, spre piata; prispa spre nord
	{ 1, glm::vec3(  5.0f, 1.0f, -4.0f), -90.0f }    // fata in fata cu prima; prispa tot spre nord
};
// axa verticala a giruetei, in modelul casei (la B e oglindita)
const glm::vec3 vanePivot[2] = { glm::vec3(-0.939f, 0.0f, 1.916f), glm::vec3(0.939f, 0.0f, 1.916f) };

glm::mat4 fisherHouseMatrix(const FisherHouse& h) {
	glm::mat4 m = glm::translate(glm::mat4(1.0f), h.pos);
	return glm::rotate(m, glm::radians(h.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
}

// girueta se intoarce cu pestele in vant; cand bate vantul tremura in rafale,
// iar fara vant ramane unde a lasat-o ultima rafala (unghiul se apropie lin de tinta)
float vaneAngle[2] = { 0.0f, 0.0f };
void updateVanes(float dt) {
	float t = (float)glfwGetTime();
	float windYaw = glm::degrees(atan2(windDir.x, windDir.z));
	for (size_t i = 0; i < fisherHouses.size(); i++) {
		if (windStrength <= 0.0f)
			continue;
		float target = windYaw - fisherHouses[i].yaw
			+ windStrength * 8.0f * sin(t * 2.3f + 1.7f * i) + windStrength * 3.0f * sin(t * 7.1f + i);
		float diff = fmod(target - vaneAngle[i] + 540.0f, 360.0f) - 180.0f;   // drumul cel mai scurt
		vaneAngle[i] += diff * glm::min(1.0f, dt * 2.0f * windStrength);
	}
}

glm::mat4 vaneMatrix(size_t i) {
	const FisherHouse& h = fisherHouses[i];
	glm::mat4 m = fisherHouseMatrix(h) * glm::translate(glm::mat4(1.0f), vanePivot[h.model]);
	return glm::rotate(m, glm::radians(vaneAngle[i]), glm::vec3(0.0f, 1.0f, 0.0f));
}

// ---------------- decor: taraba de peste, pescarul de pe chei, plaja, barci si geamanduri ----------------
// fiecare model se incarca o singura data (objects/props/), apoi se deseneaza de cate ori apare in lista props
enum PropModel {
	P_TABLE, P_CUTTING_BOARD, P_CRATE_FULL, P_CRATE_STACK, P_BARREL_WOOD, P_BARREL_OIL, P_LIFEBUOY,
	P_INFLATABLE, P_ROWBOAT, P_CHAIR, P_BUCKET, P_TACKLEBOX, P_BOTTLE,
	P_BUOY_RED, P_BUOY_GREEN, P_BUOY_MINI_RED, P_BUOY_MINI_ORANGE, P_BOAT_FISHING, P_BOAT_GREEK, P_BIG_SHIP,
	P_ANCHOR, P_ROPE_COIL, P_CHAIN_SPOOL, P_FISHING_ROD,
	P_PALM_A, P_PALM_B, P_PALM_C, P_BUSH_A, P_BUSH_B, P_PIRATE_SHIP,
	P_TAVERN, P_PIRATE_BARREL, P_SWORD_CRATE, P_SAIL_BOAT,
	P_COUNT
};
const char* propFiles[P_COUNT] = {
	"table", "cutting_board", "crate_full", "crate_stack", "barrel_wood", "barrel_oil", "lifebuoy",
	"inflatable", "fp_rowboat", "fp_chair", "fp_bucket", "fp_tacklebox", "fp_bottle",
	"buoy_red", "buoy_green", "buoy_mini_red", "buoy_mini_orange", "boat_fishing", "boat_greek", "big_ship",
	"anchor", "rope_coil", "chain_spool", "fishing_rod",
	"palm_a", "palm_b", "palm_c", "bush_a", "bush_b", "pirate_ship",
	"tavern", "pirate_barrel", "sword_crate", "sail_boat"
};
// jumatate din latime (x), inaltimea, jumatate din lungime (z), in metri, masurate din modele;
// folosite pentru coliziuni si, la obiectele care plutesc, pentru punctele in care se masoara valul
const glm::vec3 propHalfSize[P_COUNT] = {
	{0.90f, 0.90f, 0.40f}, {0.25f, 0.15f, 0.22f}, {0.26f, 0.40f, 0.40f}, {0.56f, 1.02f, 0.75f},
	{0.48f, 0.98f, 0.48f}, {0.34f, 0.91f, 0.34f}, {0.38f, 0.20f, 0.36f},
	{0.94f, 0.57f, 2.07f}, {1.73f, 0.89f, 0.67f}, {0.33f, 0.76f, 0.32f}, {0.12f, 0.45f, 0.13f},
	{0.29f, 0.60f, 0.37f}, {0.03f, 0.19f, 0.03f},
	{0.74f, 2.80f, 0.74f}, {0.74f, 2.80f, 0.74f}, {0.32f, 0.60f, 0.32f}, {0.32f, 0.60f, 0.32f},
	{1.86f, 2.33f, 3.30f}, {1.46f, 1.80f, 3.50f}, {6.90f, 18.0f, 32.7f},
	{0.56f, 0.20f, 0.77f}, {0.42f, 0.24f, 0.40f}, {0.21f, 1.00f, 0.50f}, {0.17f, 2.41f, 0.10f},
	// copacii: doar trunchiul e obstacol; tufele (0.25) nu opresc camera; y = inaltimea, folosita la leganare
	{0.40f, 10.33f, 0.40f}, {0.40f, 8.24f, 0.40f}, {0.30f, 5.84f, 0.30f}, {0.25f, 0.82f, 0.25f}, {0.25f, 1.25f, 0.25f},
	{8.50f, 15.9f, 15.5f},
	// taverna: 0.25 = fara cutie generala (s-ar intra prin ea); peretii ei au coliziuni separate, vezi initColliders
	{0.25f, 6.45f, 0.25f}, {0.49f, 1.00f, 0.50f}, {0.42f, 1.08f, 0.42f}, {1.98f, 5.59f, 3.10f}
};
gps::Model3D propModels[P_COUNT];

struct Prop {
	PropModel model;
	glm::vec3 pos;      // pe uscat: baza obiectului; pe apa: centrul, la nivelul marii
	float yaw;          // rotatia in jurul verticalei (grade)
	float tilt;         // inclinare (grade): ridica capatul +X al modelului (barca trasa pe panta plajei)
	bool floats;        // pluteste: se leagana pe valuri, ca barca principala
	float speed;        // m/s inainte (doar vaporul din larg); 0 = sta pe loc
};

std::vector<Prop> props = {
	// langa intrarea pe chei (taraba de peste e acum sub prispa casei din piata, vezi addMarketStall)
	{ P_BARREL_OIL,      glm::vec3(27.0f,  1.0f,  14.2f),   0.0f,  0.0f, false, 0.0f },
	{ P_LIFEBUOY,        glm::vec3(27.0f,  1.91f, 14.2f),  30.0f,  0.0f, false, 0.0f },   // colacul, pe butoi
	// pescarul de la capatul cheiului: scaunul cu fata spre larg
	{ P_CHAIR,           glm::vec3(36.4f,  0.57f,  9.6f),  90.0f,  0.0f, false, 0.0f },
	{ P_TACKLEBOX,       glm::vec3(35.6f,  0.57f, 10.5f),  15.0f,  0.0f, false, 0.0f },
	{ P_BUCKET,          glm::vec3(36.9f,  0.57f, 10.5f),   0.0f,  0.0f, false, 0.0f },
	{ P_BOTTLE,          glm::vec3(36.0f,  0.57f,  9.2f),   0.0f,  0.0f, false, 0.0f },
	// plaja: barca trasa pe nisip (motorul spre apa) si o barca pneumatica pe plaja de vest
	{ P_ROWBOAT,         glm::vec3(-6.0f,  0.68f, 34.0f), -90.0f, -9.4f, false, 0.0f },
	{ P_INFLATABLE,      glm::vec3(-35.0f, 0.40f,  4.0f),   8.0f,  6.4f, false, 0.0f },
	// pe apa: o barca legata de partea de sud a cheiului, una ancorata in larg,
	// geamandurile care marcheaza intrarea in port si cateva baloane de acostare
	{ P_BOAT_GREEK,      glm::vec3(34.0f,  0.0f,  15.2f),  90.0f,  0.0f, true,  0.0f },
	{ P_BOAT_FISHING,    glm::vec3(55.0f,  0.0f, -14.0f),  35.0f,  0.0f, true,  0.0f },
	{ P_BUOY_RED,        glm::vec3(60.0f,  0.0f,   3.0f),   0.0f,  0.0f, true,  0.0f },
	{ P_BUOY_GREEN,      glm::vec3(60.0f,  0.0f,  19.0f),   0.0f,  0.0f, true,  0.0f },
	{ P_BUOY_MINI_RED,   glm::vec3(40.5f,  0.0f,  13.6f),   0.0f,  0.0f, true,  0.0f },
	{ P_BUOY_MINI_ORANGE,glm::vec3(41.5f,  0.0f,   6.0f),   0.0f,  0.0f, true,  0.0f },
	{ P_BUOY_MINI_ORANGE,glm::vec3(44.0f,  0.0f,  15.5f),   0.0f,  0.0f, true,  0.0f },
	// palmieri si tufe: in jurul pietei, de-a lungul drumurilor si pe plaja (se leagana in vant, vezi swayFactor)
	{ P_PALM_A,          glm::vec3(-7.0f,  1.0f,  -8.9f),  20.0f,  0.0f, false, 0.0f },
	{ P_PALM_B,          glm::vec3(-1.0f,  1.0f, -10.0f), 140.0f,  0.0f, false, 0.0f },
	{ P_PALM_C,          glm::vec3(-10.5f, 1.0f,   3.5f),  75.0f,  0.0f, false, 0.0f },
	{ P_PALM_A,          glm::vec3(2.6f,   1.0f,   4.2f), 200.0f,  0.0f, false, 0.0f },
	{ P_PALM_B,          glm::vec3(13.5f,  1.0f,  -7.5f), 310.0f,  0.0f, false, 0.0f },
	{ P_PALM_C,          glm::vec3(23.8f,  1.0f, -13.0f), 160.0f,  0.0f, false, 0.0f },
	{ P_PALM_A,          glm::vec3(9.0f,   1.0f, -20.5f),  95.0f,  0.0f, false, 0.0f },
	{ P_PALM_B,          glm::vec3(16.0f,  1.0f,  22.0f),  30.0f,  0.0f, false, 0.0f },
	{ P_PALM_A,          glm::vec3(-18.0f, 0.8f,  33.5f), 250.0f,  0.0f, false, 0.0f },   // plaja
	{ P_PALM_C,          glm::vec3(4.0f,   0.72f, 34.0f),  10.0f,  0.0f, false, 0.0f },
	{ P_PALM_B,          glm::vec3(18.0f,  0.67f, 33.0f), 120.0f,  0.0f, false, 0.0f },
	{ P_PALM_B,          glm::vec3(-34.5f, 0.6f, -14.0f), 280.0f,  0.0f, false, 0.0f },
	{ P_PALM_A,          glm::vec3(-35.0f, 0.34f, 16.0f),  45.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(-8.6f,  1.0f,  -8.9f),  30.0f,  0.0f, false, 0.0f },
	{ P_BUSH_B,          glm::vec3(-0.2f,  1.0f,  -9.2f),   0.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(-11.2f, 1.0f,   4.4f), 110.0f,  0.0f, false, 0.0f },
	{ P_BUSH_B,          glm::vec3(14.3f,  1.0f,  -6.5f),  60.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(24.5f,  1.0f, -12.0f), 200.0f,  0.0f, false, 0.0f },
	{ P_BUSH_B,          glm::vec3(16.8f,  1.0f,  23.0f),  90.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(4.0f,   1.0f, -26.5f), 160.0f,  0.0f, false, 0.0f },   // la inceputul drumului
	{ P_BUSH_B,          glm::vec3(-3.0f,  1.0f, -27.0f), 300.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(-17.0f, 0.9f,  32.8f),  15.0f,  0.0f, false, 0.0f },   // plaja
	{ P_BUSH_B,          glm::vec3(5.0f,   0.8f,  33.2f), 240.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(19.0f,  0.82f, 32.5f),  70.0f,  0.0f, false, 0.0f },
	{ P_BUSH_A,          glm::vec3(-34.0f, 0.76f, -13.0f), 300.0f, 0.0f, false, 0.0f },
	// taverna de pirati din coltul de nord-vest: deschisa spre vest, spre plaja si spre apus
	{ P_TAVERN,          glm::vec3(-21.5f, 1.0f, -18.0f), -90.0f,  0.0f, false, 0.0f },
	// terasa din fata ei: doua mese si un butoi pe post de masa inalta
	{ P_TABLE,           glm::vec3(-28.3f, 1.0f, -20.6f),  90.0f,  0.0f, false, 0.0f },
	{ P_TABLE,           glm::vec3(-28.3f, 1.0f, -15.4f),  92.0f,  0.0f, false, 0.0f },
	{ P_PIRATE_BARREL,   glm::vec3(-28.8f, 1.0f, -18.0f),  30.0f,  0.0f, false, 0.0f },
	{ P_BARREL_WOOD,     glm::vec3(-25.6f, 1.0f, -24.2f),   0.0f,  0.0f, false, 0.0f },   // langa intrare
	{ P_PIRATE_BARREL,   glm::vec3(-15.8f, 1.0f, -14.0f), 200.0f,  0.0f, false, 0.0f },
	{ P_SWORD_CRATE,     glm::vec3(-29.2f, 1.0f, -24.2f),  15.0f,  0.0f, false, 0.0f },
	{ P_CRATE_STACK,     glm::vec3(-15.6f, 1.0f, -21.5f),  10.0f,  0.0f, false, 0.0f },   // in spatele tavernei
	{ P_SAIL_BOAT,       glm::vec3(-35.0f, 0.22f, -19.0f),  0.0f,  8.0f, false, 0.0f },   // barca cu panza, trasa pe plaja
	// corabia ancorata in larg, la vest (plutesc si ea pe valuri)
	{ P_PIRATE_SHIP,     glm::vec3(-80.0f, 0.0f, -25.0f),  25.0f,  0.0f, true,  0.0f },
	// vaporul din larg: traverseaza orizontul incet, in bucla (pos = mijlocul traseului)
	{ P_BIG_SHIP,        glm::vec3(0.0f,   0.0f, -175.0f), 90.0f,  0.0f, true,  3.0f }
};
const float SHIP_ROUTE = 440.0f;   // lungimea traseului vaporului (marea are 400 m)

// matrice pentru un obiect care pluteste: inaltimea si inclinarea dupa valuri, masurate la capete
// (fata/spate pe +Z din model, laturile pe +X), la fel ca la barca principala
glm::mat4 floatingMatrix(const glm::vec3& pos, float yawDeg, float halfLength, float halfWidth, float t) {
	float yaw = glm::radians(yawDeg);
	glm::vec3 forward = glm::vec3(sin(yaw), 0.0f, cos(yaw));
	glm::vec3 side = glm::vec3(cos(yaw), 0.0f, -sin(yaw));
	glm::vec3 bow = pos + forward * halfLength, stern = pos - forward * halfLength;
	glm::vec3 right = pos + side * halfWidth, left = pos - side * halfWidth;
	float hBow = waveHeight(bow.x, bow.z, t), hStern = waveHeight(stern.x, stern.z, t);
	float hRight = waveHeight(right.x, right.z, t), hLeft = waveHeight(left.x, left.z, t);

	float heave = (hBow + hStern + hRight + hLeft) / 4.0f;
	float pitch = atan2(hBow - hStern, 2.0f * halfLength);
	float roll = atan2(hRight - hLeft, 2.0f * halfWidth);

	glm::mat4 m = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, heave, 0.0f));
	m = glm::rotate(m, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	m = glm::rotate(m, -pitch, glm::vec3(1.0f, 0.0f, 0.0f));
	return glm::rotate(m, roll, glm::vec3(0.0f, 0.0f, 1.0f));
}

// pozitia curenta: vaporul inainteaza pe directia lui si o ia de la capat la marginea marii
glm::vec3 propPosition(const Prop& p, float t) {
	if (p.speed <= 0.0f)
		return p.pos;
	float yaw = glm::radians(p.yaw);
	glm::vec3 forward = glm::vec3(sin(yaw), 0.0f, cos(yaw));
	float s = fmod(p.speed * t, SHIP_ROUTE) - SHIP_ROUTE / 2.0f;
	return p.pos + forward * s;
}

// cat de tare se leagana in vant: palmierii de tot, tufele mai putin, restul deloc
float swayFactor(PropModel m) {
	if (m == P_PALM_A || m == P_PALM_B || m == P_PALM_C)
		return 1.0f;
	if (m == P_BUSH_A || m == P_BUSH_B)
		return 0.35f;
	return 0.0f;
}

glm::mat4 propMatrix(const Prop& p, float t) {
	glm::vec3 pos = propPosition(p, t);
	const glm::vec3& hs = propHalfSize[p.model];
	if (p.floats)
		return floatingMatrix(pos, p.yaw, hs.z, hs.x, t);
	glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
	m = glm::rotate(m, glm::radians(p.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
	return glm::rotate(m, glm::radians(p.tilt), glm::vec3(0.0f, 0.0f, 1.0f));
}


// taraba de peste sub prispa casei A. Pozitiile sunt in sistemul tarabei: x de-a lungul prispei,
// +z spre piata (dinspre perete spre stalpi); addMarketStall() le muta sub prispa, oriunde ar fi casa
struct StallItem { PropModel model; glm::vec3 pos; float yaw; float tilt; };   // tilt lipsa = 0
const std::vector<StallItem> stallItems = {
	{ P_CRATE_STACK,   glm::vec3(-2.1f,  0.0f,  0.1f),   0.0f },
	{ P_TABLE,         glm::vec3(-0.3f,  0.0f,  0.0f),   0.0f },
	{ P_CUTTING_BOARD, glm::vec3(-0.85f, 0.9f,  0.05f), 15.0f },   // pe masa
	{ P_CRATE_FULL,    glm::vec3( 0.15f, 0.9f,  0.0f),  90.0f },   // pe masa
	{ P_CRATE_FULL,    glm::vec3( 1.35f, 0.0f, -0.4f),   4.0f },
	{ P_CRATE_FULL,    glm::vec3( 1.35f, 0.0f,  0.45f), -3.0f },
	{ P_CRATE_FULL,    glm::vec3( 1.35f, 0.4f,  0.05f), 88.0f },   // peste celelalte doua
	{ P_BARREL_WOOD,   glm::vec3( 2.2f,  0.0f, -0.4f),   0.0f },
	{ P_BUCKET,        glm::vec3( 0.9f,  0.0f,  0.8f),   0.0f }
};

// atelierul de barci sub prispa casei B (acelasi sistem: x de-a lungul prispei, +z spre piata, peretele la z = -1.05)
const std::vector<StallItem> workshopItems = {
	{ P_TABLE,        glm::vec3( 0.3f,  0.0f, -0.35f),   0.0f },          // bancul de lucru, langa perete
	{ P_TACKLEBOX,    glm::vec3(-0.2f,  0.9f, -0.35f),  20.0f },          // pe banc
	{ P_ROPE_COIL,    glm::vec3( 0.75f, 0.9f, -0.4f),    0.0f },          // pe banc
	{ P_LIFEBUOY,     glm::vec3( 1.0f,  1.6f, -1.03f),  90.0f, 90.0f },   // colacul, vertical pe perete, deasupra bancului
	{ P_ANCHOR,       glm::vec3(-1.0f,  0.0f,  0.55f),  35.0f },          // ancora, pe jos
	{ P_CHAIN_SPOOL,  glm::vec3(-2.2f,  0.0f, -0.4f),   90.0f },          // tamburul cu lant
	{ P_FISHING_ROD,  glm::vec3( 2.45f, 0.0f, -0.75f), -90.0f, 7.0f },    // undite sprijinite de perete
	{ P_FISHING_ROD,  glm::vec3( 2.15f, 0.0f, -0.8f),  -95.0f, 6.0f },
	{ P_BARREL_OIL,   glm::vec3( 1.4f,  0.0f,  0.6f),    0.0f }           // combustibil pentru barci
};

const glm::vec3 porchCenterA = glm::vec3(2.36f, 0.0f, -0.66f);    // centrul prispei, in modelul casei A
const glm::vec3 porchCenterB = glm::vec3(-2.36f, 0.0f, -0.66f);   // la B (oglindita) prispa e pe -X

// muta obiectele unei prispe din sistemul ei in lume, prin matricea casei; frameYaw intoarce
// sistemul prispei ca +z sa iasa din perete (A: +90, B oglindita: -90)
void addPorchItems(const FisherHouse& h, const std::vector<StallItem>& items, const glm::vec3& porchCenter, float frameYaw) {
	glm::mat4 frame = fisherHouseMatrix(h) * glm::translate(glm::mat4(1.0f), porchCenter)
		* glm::rotate(glm::mat4(1.0f), glm::radians(frameYaw), glm::vec3(0.0f, 1.0f, 0.0f));
	for (const StallItem& s : items) {
		glm::vec3 world = glm::vec3(frame * glm::vec4(s.pos, 1.0f));
		props.push_back({ s.model, world, h.yaw + frameYaw + s.yaw, s.tilt, false, 0.0f });
	}
}

void addMarketStall() {
	addPorchItems(fisherHouses[0], stallItems, porchCenterA, 90.0f);       // taraba de peste
	addPorchItems(fisherHouses[1], workshopItems, porchCenterB, -90.0f);   // atelierul de barci
}

// ---------------- coliziuni ----------------
struct AABB {                 // cutie aliniata cu axele: colturile minim si maxim
	glm::vec3 min;
	glm::vec3 max;
};
std::vector<AABB> colliders;
const float cameraRadius = 0.3f;     // camera = o sfera de 30 cm
const float seaLevelLimit = 0.6f;    // camera nu coboara in apa (peste crestele valurilor)
bool collisionsEnabled = true;       // tasta C

void initColliders() {
	colliders.clear();
	colliders.push_back({ glm::vec3(-30.0f, -2.0f, -30.0f), glm::vec3(30.0f,  1.0f,  30.0f) });  // malul
	colliders.push_back({ glm::vec3(-21.6f, -1.1f, -46.4f), glm::vec3(14.0f,  3.45f, -29.1f) }); // stanca farului
	colliders.push_back({ glm::vec3(-4.3f,  -0.4f, -41.4f), glm::vec3(4.4f,  4.7f, -32.8f) });  // baza farului
	colliders.push_back({ glm::vec3(-2.2f,   4.0f, -39.3f), glm::vec3(2.2f, 24.0f, -35.0f) });  // turnul
	// cate o cutie subtire pe fiecare stalp de felinar, generata din lista felinarelor
	for (const Lamppost& l : lampposts)
		colliders.push_back({ l.base + glm::vec3(-0.25f, 0.0f, -0.25f), l.base + glm::vec3(0.25f, 3.6f, 0.25f) });
	colliders.push_back({ glm::vec3(31.0f, -1.0f, 5.9f), glm::vec3(38.0f, 1.9f, 8.8f) });   // barca
	colliders.push_back({ glm::vec3(-46.4f, -0.1f, -124.8f), glm::vec3(-24.0f, 20.4f, -105.7f) });   // casa din larg
	colliders.push_back({ glm::vec3(-30.0f, -2.0f,  30.0f), glm::vec3(30.0f, 1.2f,  38.0f) });  // plaja de sud
	colliders.push_back({ glm::vec3(-38.0f, -2.0f, -30.0f), glm::vec3(-30.0f, 1.2f,  30.0f) });  // plaja de vest
	for (const HutPlacement& h : hutRow)
		colliders.push_back({ h.pos + glm::vec3(-3.0f, -0.5f, -5.4f), h.pos + glm::vec3(3.0f, 6.2f, 5.4f) });
	// decorul: doar obiectele care stau pe loc si sunt destul de mari cat sa te impiedici de ele;
	// cutie patrata cu latura cea mai mare, ca sa ramana corecta oricum ar fi rotit obiectul
	for (const Prop& p : props) {
		const glm::vec3& hs = propHalfSize[p.model];
		float r = glm::max(hs.x, hs.z);
		if (p.speed > 0.0f || r < 0.3f)
			continue;
		float bottom = p.floats ? -1.5f : -0.5f;
		colliders.push_back({ p.pos + glm::vec3(-r, bottom, -r), p.pos + glm::vec3(r, hs.y, r) });
	}
	// casele din piata: doar peretii (prispa si grinda de sus raman libere); colturile peretilor
	// trec prin matricea casei, iar cutia e cea care le cuprinde pe toate
	for (const FisherHouse& h : fisherHouses) {
		float x0 = h.model == 0 ? -3.18f : -1.31f, x1 = h.model == 0 ? 1.31f : 3.18f;
		glm::mat4 m = fisherHouseMatrix(h);
		glm::vec3 lo(1e9f), hi(-1e9f);
		for (float x : { x0, x1 })
			for (float z : { -2.96f, 1.63f }) {
				glm::vec3 c = glm::vec3(m * glm::vec4(x, 0.0f, z, 1.0f));
				lo = glm::min(lo, c); hi = glm::max(hi, c);
			}
		colliders.push_back({ glm::vec3(lo.x, h.pos.y - 0.5f, lo.z), glm::vec3(hi.x, h.pos.y + 6.0f, hi.z) });
	}
	// taverna: peretele din spate si cei doi laterali (in model: fata deschisa e pe +Z), ca sa se poata intra
	const glm::vec2 tavernWalls[3][2] = {
		{ glm::vec2(-4.75f, -4.67f), glm::vec2(4.75f, -3.8f) },    // spate
		{ glm::vec2(-4.75f, -4.67f), glm::vec2(-4.2f, 4.67f) },    // laterale
		{ glm::vec2(4.2f, -4.67f),   glm::vec2(4.75f, 4.67f) }
	};
	for (const Prop& p : props) {
		if (p.model != P_TAVERN)
			continue;
		glm::mat4 m = glm::translate(glm::mat4(1.0f), p.pos) * glm::rotate(glm::mat4(1.0f), glm::radians(p.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
		for (const auto& w : tavernWalls) {
			glm::vec3 lo(1e9f), hi(-1e9f);
			for (float x : { w[0].x, w[1].x })
				for (float z : { w[0].y, w[1].y }) {
					glm::vec3 c = glm::vec3(m * glm::vec4(x, 0.0f, z, 1.0f));
					lo = glm::min(lo, c); hi = glm::max(hi, c);
				}
			colliders.push_back({ glm::vec3(lo.x, p.pos.y - 0.5f, lo.z), glm::vec3(hi.x, p.pos.y + 6.0f, hi.z) });
		}
	}
}

// sfera contra cutie: cel mai apropiat punct al cutiei de centrul sferei e mai aproape decat raza?
bool sphereHitsBox(const glm::vec3& center, float radius, const AABB& box) {
	glm::vec3 closest = glm::clamp(center, box.min, box.max);
	glm::vec3 d = center - closest;
	return glm::dot(d, d) < radius * radius;
}

bool collides(const glm::vec3& p) {
	if (!collisionsEnabled)
		return false;
	if (p.y < seaLevelLimit)
		return true;
	for (const AABB& box : colliders)
		if (sphereHitsBox(p, cameraRadius, box))
			return true;
	return false;
}

// muta camera; daca noua pozitie intra intr-un obiect, aluneca pe langa el (fiecare axa testata separat)
void moveCameraWithCollision(gps::MOVE_DIRECTION direction, float distance) {
	glm::vec3 oldPos = myCamera.getPosition();
	myCamera.move(direction, distance);
	glm::vec3 wanted = myCamera.getPosition();

	// drum liber - sau camera era deja intr-un obiect (ex. dupa ce ai trecut cu C oprit) si o lasam sa iasa
	if (!collides(wanted) || collides(oldPos))
		return;

	glm::vec3 p = oldPos;
	for (int axis = 0; axis < 3; axis++) {
		glm::vec3 test = p;
		test[axis] = wanted[axis];
		if (!collides(test))
			p = test;
	}
	myCamera.setPosition(p);
}


glm::vec3 currentSky() {
	return nightMode ? nightSkyColor : skyColor;
}

gps::Water sea;
gps::Shader waterShader;
gps::Rain rain;
gps::Shader rainShader;
gps::Seagulls seagulls;
bool rainActive = false;   // tasta R: ploaia
bool windActive = false;   // tasta V: vantul (leagana felinarele si inclina ploaia)

// cat de tare bate vantul: 0 fara vant; cu vant, mai tare daca e si ploaie (furtuna)
void updateWind() {
	if (!windActive)
		windStrength = 0.0f;
	else
		windStrength = rainActive ? 2.5f : 1.0f;
}
gps::Shader skyShader;

GLuint shadowMapFBO;
GLuint depthMapTexture;

// a doua harta de umbre, doar pentru insula din larg (prea departe pentru prima)
GLuint islandShadowFBO;
GLuint islandDepthTexture;
const unsigned int ISLAND_SHADOW_SIZE = 2048;

bool showDepthMap;

// globale
bool firstMouse = true;
double lastX = 400.0, lastY = 300.0;
float mouseSensitivity = 0.1f;

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
	
	if (tourActive) {
		firstMouse = true;
		return;
	}
	if (firstMouse) {            // fara asta camera "sare" la primul eveniment
		lastX = xpos; lastY = ypos;
		firstMouse = false;
	}
	float xoffset = (float)(xpos - lastX) * mouseSensitivity;
	float yoffset = (float)(lastY - ypos) * mouseSensitivity; // inversat: y creste in jos pe ecran
	lastX = xpos; lastY = ypos;

	myCamera.rotate(yoffset, xoffset); // atentie la ordine: rotate(pitch, yaw)
}

// rotita mouse-ului: zoom (scalarea imaginii) prin schimbarea unghiului de vedere
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
	fov -= (float)yoffset * 2.0f;
	fov = glm::clamp(fov, 15.0f, 75.0f);
	projection = glm::perspective(glm::radians(fov), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
}

GLenum glCheckError_(const char *file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
	
	//marimea reala in pixeli(pe ecrane HiDPI difera de width/height)
	glfwGetFramebufferSize(window, &retina_width, &retina_height);

	//la minimizare inaltimea e 0 -> impartire la zero in aspect ratio
	if (retina_width == 0 || retina_height == 0)
		return;

	//matricea de proiectie, cu noul raport latime/inaltime
	projection = glm::perspective(glm::radians(fov),
		(float)retina_width / (float)retina_height, 0.1f, 1000.0f);

	//scena principala
	myCustomShader.useShaderProgram();
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
	
	//cubul luminii
	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"),
		1, GL_FALSE, glm::value_ptr(projection));
}

// ---------------- interactiunea cu barca ----------------
enum PlayerState { WALKING, IN_CABIN };
PlayerState playerState = WALKING;
float holdETime = 0.0f;              // cat timp a fost tinut E langa usa
const float HOLD_TO_ENTER = 1.0f;    // secunde de tinut apasat ca sa intri
bool waitForERelease = false;        // dupa intrare, E trebuie eliberat inainte sa te poata scoate
std::string currentTitle;

// puncte in coordonatele modelului barcii (masurate din fisiere, inainte de scalare)
const glm::vec3 doorPoint = glm::vec3(0.0f, 0.0f, 0.2f);     // usa din spatele cabinei
const glm::vec3 driverEye = glm::vec3(0.0f, 0.5f, 0.45f);    // ochii carmaciului, in spatele carmei
const glm::vec3 exitPoint = glm::vec3(0.0f, 0.5f, -0.6f);    // pe puntea din spate, in fata usii
const float DOOR_RADIUS = 2.5f;                              // metri (in lume)

// un punct al barcii -> unde e acum in lume (cu tot cu legănarea)
glm::vec3 boatToWorld(const glm::vec3& p) {
	return glm::vec3(boatMatrix() * glm::vec4(p, 1.0f));
}

// titlul ferestrei = mesajele pentru jucator (schimbat doar cand textul e altul)
void setTitle(const std::string& text) {
	if (text != currentTitle) {
		currentTitle = text;
		glfwSetWindowTitle(glWindow, text.c_str());
	}
}

void enterCabin() {
	playerState = IN_CABIN;
	tourActive = false;
	waitForERelease = true;
	glm::vec3 eye = boatToWorld(driverEye);
	glm::vec3 ahead = boatToWorld(driverEye + glm::vec3(0.0f, -0.15f, 1.0f));   // spre prova, putin in jos, spre carma
	myCamera.setLookAt(eye, ahead);
	firstMouse = true;
}

void exitCabin() {
	playerState = WALKING;
	holdETime = 0.0f;
	myCamera.setLookAt(boatToWorld(exitPoint), boatToWorld(doorPoint + glm::vec3(0.0f, 0.4f, 0.0f)));
	firstMouse = true;
}

// apelata la fiecare cadru
void updateBoatInteraction() {
	if (playerState == IN_CABIN) {
		// camera sta la locul carmaciului si se leagana odata cu barca; directia o da mouse-ul
		myCamera.setPosition(boatToWorld(driverEye));

		// A/D: carma; W/S: maneta (fiecare cu limitele ei)
		if (pressedKeys[GLFW_KEY_A]) wheelAngle -= 120.0f * deltaTime;
		if (pressedKeys[GLFW_KEY_D]) wheelAngle += 120.0f * deltaTime;
		if (pressedKeys[GLFW_KEY_W]) throttleAngle += 40.0f * deltaTime;
		if (pressedKeys[GLFW_KEY_S]) throttleAngle -= 40.0f * deltaTime;
		wheelAngle = glm::clamp(wheelAngle, -270.0f, 270.0f);
		throttleAngle = glm::clamp(throttleAngle, -30.0f, 30.0f);

		setTitle("In cabina:   A/D carma   W/S maneta   E iesi");
		return;
	}

	float dist = glm::distance(myCamera.getPosition(), boatToWorld(doorPoint));
	if (dist < DOOR_RADIUS && !tourActive) {
		if (pressedKeys[GLFW_KEY_E]) {
			holdETime += deltaTime;
			int percent = (int)(100.0f * holdETime / HOLD_TO_ENTER);
			if (percent > 100) percent = 100;
			setTitle("Intri in cabina... " + std::to_string(percent) + "%");
			if (holdETime >= HOLD_TO_ENTER)
				enterCabin();
		}
		else {
			holdETime = 0.0f;
			setTitle("Tine apasat E pentru a intra in cabina");
		}
	}
	else {
		holdETime = 0.0f;
		setTitle("Port cu far - Susman Bogdan");
	}
}

// F11: comuta intre fereastra si tot ecranul
void toggleFullscreen() {
	if (!isFullscreen) {
		// tinem minte fereastra, ca sa revenim exact la ea
		glfwGetWindowPos(glWindow, &windowedX, &windowedY);
		glfwGetWindowSize(glWindow, &windowedW, &windowedH);
		GLFWmonitor* monitor = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(monitor);
		glfwSetWindowMonitor(glWindow, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
	}
	else {
		glfwSetWindowMonitor(glWindow, NULL, windowedX, windowedY, windowedW, windowedH, 0);
	}
	isFullscreen = !isFullscreen;
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_F11 && action == GLFW_PRESS)
		toggleFullscreen();
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
	if (key == GLFW_KEY_P && action == GLFW_PRESS && playerState == WALKING) {
		tourActive = !tourActive;
		tourTime = 0.0f;
		firstMouse = true;
	}
	// E scurt in cabina = iesire (dar nu chiar apasarea cu care ai intrat)
	if (key == GLFW_KEY_E && action == GLFW_RELEASE)
		waitForERelease = false;
	if (key == GLFW_KEY_E && action == GLFW_PRESS && playerState == IN_CABIN && !waitForERelease)
		exitCabin();
	if (key == GLFW_KEY_R && action == GLFW_PRESS) {
		rainActive = !rainActive;
		updateWind();
	}
	if (key == GLFW_KEY_V && action == GLFW_PRESS) {
		windActive = !windActive;
		updateWind();
	}
	if (key == GLFW_KEY_G && action == GLFW_PRESS)   // generare la cerere: un stol de 3
		for (int i = 0; i < 3; i++)
			seagulls.spawn();
	if (key == GLFW_KEY_C && action == GLFW_PRESS)
		collisionsEnabled = !collisionsEnabled;
	if (key == GLFW_KEY_M && action == GLFW_PRESS)
		showDepthMap = !showDepthMap;
	if (key == GLFW_KEY_1 && action == GLFW_PRESS) renderMode = 0;
	if (key == GLFW_KEY_2 && action == GLFW_PRESS) renderMode = 1;
	if (key == GLFW_KEY_3 && action == GLFW_PRESS) renderMode = 2;
	if (key == GLFW_KEY_4 && action == GLFW_PRESS) flatMode = !flatMode;
	if (key == GLFW_KEY_N && action == GLFW_PRESS) {
		nightMode = !nightMode;
		glm::vec3 sky = currentSky();
		glClearColor(sky.r, sky.g, sky.b, 1.0f);
	}
	if (key == GLFW_KEY_F && action == GLFW_PRESS)
		fogLevel = (fogLevel + 1) % 3;

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			pressedKeys[key] = true;
		else if (action == GLFW_RELEASE)
			pressedKeys[key] = false;
	}
}

void processMovement()
{
	updateBoatInteraction();
	if (playerState == IN_CABIN)
		return;   // in cabina, W/A/S/D comanda barca, nu camera

	// orice miscare manuala opreste turul si da controlul inapoi
	if (tourActive && (pressedKeys[GLFW_KEY_W] || pressedKeys[GLFW_KEY_A] ||
		pressedKeys[GLFW_KEY_S] || pressedKeys[GLFW_KEY_D])) {
		tourActive = false;
		firstMouse = true;
	}
	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= rotationSpeed * deltaTime;
	}

	if (pressedKeys[GLFW_KEY_L]) {
		lightAngle += rotationSpeed * deltaTime;
	}

	if (pressedKeys[GLFW_KEY_W]) {
		moveCameraWithCollision(gps::MOVE_FORWARD, cameraSpeed * deltaTime);
	}

	if (pressedKeys[GLFW_KEY_S]) {
		moveCameraWithCollision(gps::MOVE_BACKWARD, cameraSpeed * deltaTime);
	}

	if (pressedKeys[GLFW_KEY_A]) {
		moveCameraWithCollision(gps::MOVE_LEFT, cameraSpeed * deltaTime);
	}

	if (pressedKeys[GLFW_KEY_D]) {
		moveCameraWithCollision(gps::MOVE_RIGHT, cameraSpeed * deltaTime);
	}
}

bool initOpenGLWindow()
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: could not start GLFW3\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    
    //window scaling for HiDPI displays
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    //for sRBG framebuffer
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

    //for antialising
    glfwWindowHint(GLFW_SAMPLES, 4);

	glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "Port cu far - Susman Bogdan", NULL, NULL);
	if (!glWindow) {
		fprintf(stderr, "ERROR: could not open window with GLFW3\n");
		glfwTerminate();
		return false;
	}

	glfwSetWindowSizeCallback(glWindow, windowResizeCallback);
	glfwSetKeyCallback(glWindow, keyboardCallback);
	glfwSetCursorPosCallback(glWindow, mouseCallback);
	glfwSetScrollCallback(glWindow, scrollCallback);
	glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	glfwMakeContextCurrent(glWindow);

	glfwSwapInterval(1);

#if not defined (__APPLE__)
    // start GLEW extension handler
    glewExperimental = GL_TRUE;
    glewInit();
#endif

	// get version info
	const GLubyte* renderer = glGetString(GL_RENDERER); // get renderer string
	const GLubyte* version = glGetString(GL_VERSION); // version as a string
	printf("Renderer: %s\n", renderer);
	printf("OpenGL version supported %s\n", version);

	//for RETINA display
	glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

	return true;
}

void initOpenGLState()
{
	glClearColor(skyColor.r, skyColor.g, skyColor.b, 1.0f);
	glViewport(0, 0, retina_width, retina_height);

	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_FRAMEBUFFER_SRGB);
}

void initObjects() {
	sea.init(400.0f, 200);
	lighthouse.LoadModel("objects/lighthouse/lighthouse.obj");
	lamp.LoadModel("objects/lamp/lamp.obj");
	screenQuad.LoadModel("objects/quad/quad.obj");
	land.LoadModel("objects/land/land.obj");
	pier.LoadModel("objects/pier/pier.obj");
	lampPole.LoadModel("objects/lamppost/pole.obj");
	lampLantern.LoadModel("objects/lamppost/lantern.obj");
	lampGlow.LoadModel("objects/lamppost/glow.obj");
	rain.init(4000, 40.0f, 25.0f);
	seagulls.init();
	for (int i = 0; i < 4; i++)   // primii pescarusi; restul apar pe parcurs
		seagulls.spawn();
	boat.LoadModel("objects/boat/boat.obj");
	boatWheel.LoadModel("objects/boat/wheel.obj");
	boatThrottle.LoadModel("objects/boat/throttle.obj");
	boatGlass.LoadModel("objects/boat/glass.obj");
	boatLightGreen.LoadModel("objects/boat/light_green.obj");
	boatLightRed.LoadModel("objects/boat/light_red.obj");
	islandHouse.LoadModel("objects/island_house/house.obj");
	islandWindows.LoadModel("objects/island_house/house_windows.obj");
	beach.LoadModel("objects/beach/beach.obj");
	road.LoadModel("objects/road/road.obj");
	for (int i = 0; i < 5; i++)
		huts[i].LoadModel("objects/huts/hut" + std::to_string(i + 1) + ".obj");
	for (int i = 0; i < P_COUNT; i++)
		propModels[i].LoadModel(std::string("objects/props/") + propFiles[i] + ".obj");
	fisherHouseModel[0].LoadModel("objects/fisherhouse/house_a.obj");
	fisherHouseModel[1].LoadModel("objects/fisherhouse/house_b.obj");
	fisherVaneModel[0].LoadModel("objects/fisherhouse/vane_a.obj");
	fisherVaneModel[1].LoadModel("objects/fisherhouse/vane_b.obj");
}

void initShaders() {
	myCustomShader.loadShader("shaders/shaderStart.vert", "shaders/shaderStart.frag");
	myCustomShader.useShaderProgram();
	lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
	lightShader.useShaderProgram();
	screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
	screenQuadShader.useShaderProgram();
	depthMapShader.loadShader("shaders/shadow.vert", "shaders/shadow.frag");
	depthMapShader.useShaderProgram();
	waterShader.loadShader("shaders/water.vert", "shaders/water.frag");
	skyShader.loadShader("shaders/sky.vert", "shaders/sky.frag");
	rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
	glassShader.loadShader("shaders/glass.vert", "shaders/glass.frag");
}

void initUniforms() {
	myCustomShader.useShaderProgram();

	model = glm::mat4(1.0f);
	modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	
	normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
	glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	
	projection = glm::perspective(glm::radians(fov), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
	projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	//set the light direction (direction towards the light)
	lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");	
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

	//set light color
	lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
	lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

// creeaza un framebuffer cu o textura de adancime (shadow map) de size x size
void createShadowMap(GLuint& fbo, GLuint& depthTex, unsigned int size) {
	glGenFramebuffers(1, &fbo);
	glGenTextures(1, &depthTex);
	glBindTexture(GL_TEXTURE_2D, depthTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, size, size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	// filtrare liniara + comparatie de adancime facuta de placa video (PCF hardware)
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	// atasam textura la FBO; nu desenam culori, doar adancime
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void initFBO() {
	createShadowMap(shadowMapFBO, depthMapTexture, SHADOW_WIDTH);                 // portul
	createShadowMap(islandShadowFBO, islandDepthTexture, ISLAND_SHADOW_SIZE);     // insula din larg
}

glm::mat4 computeLightSpaceTrMatrix() {
	// zona pe care trebuie sa o acopere umbrele (mal + far), in coordonate OpenGL:
	// malul: x -30..30, z -30..30; farul: z pana la -46, inaltime pana la ~24 m
	const glm::vec3 sceneCenter = glm::vec3(0.0f, 10.0f, -8.0f);
	const float sceneRadius = 55.0f;

	// directia spre lumina (soare), rotita cu J/L; w = 0 pentru ca e o directie, nu un punct
	glm::vec3 dirToLight = glm::normalize(glm::vec3(lightRotation * glm::vec4(lightDir, 0.0f)));

	// "camera luminii" sta la 80 m de centrul scenei, pe directia soarelui, si se uita spre centru
	glm::vec3 lightPos = sceneCenter + dirToLight * 80.0f;
	glm::mat4 lightView = glm::lookAt(lightPos, sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f));

	// proiectie ortografica (razele soarelui sunt paralele), cat sa cuprinda toata scena
	const float near_plane = 1.0f, far_plane = 160.0f;
	glm::mat4 lightProjection = glm::ortho(-sceneRadius, sceneRadius, -sceneRadius, sceneRadius,
		near_plane, far_plane);

	return lightProjection * lightView;
}

// a doua harta de umbre: doar zona insulei din larg (casa gotica + umbra ei pe apa)
glm::mat4 computeIslandLightSpaceTrMatrix() {
	const glm::vec3 islandCenter = glm::vec3(-35.0f, 10.0f, -115.0f);
	const float islandRadius = 28.0f;
	glm::vec3 dirToLight = glm::normalize(glm::vec3(lightRotation * glm::vec4(lightDir, 0.0f)));
	glm::vec3 lightPos = islandCenter + dirToLight * 60.0f;
	glm::mat4 lightView = glm::lookAt(lightPos, islandCenter, glm::vec3(0.0f, 1.0f, 0.0f));
	glm::mat4 lightProjection = glm::ortho(-islandRadius, islandRadius, -islandRadius, islandRadius, 1.0f, 120.0f);
	return lightProjection * lightView;
}

// trimite matricea model (si normal matrix, daca nu e pass-ul de umbre) si deseneaza obiectul
void drawModel(gps::Model3D& object, const glm::mat4& modelMatrix, gps::Shader& shader, bool depthPass) {
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));

	// in pass-ul de umbre nu exista lumina, deci nici normal matrix
	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * modelMatrix));
		glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"),
			1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	object.Draw(shader);
}

void drawObjects(gps::Shader shader, bool depthPass) {

	shader.useShaderProgram();

	// obiectele exportate din Blender sunt deja la pozitia lor in lume -> matricea identitate
	drawModel(land, glm::mat4(1.0f), shader, depthPass);
	drawModel(beach, glm::mat4(1.0f), shader, depthPass);   // primeste si arunca umbre
	drawModel(road, glm::mat4(1.0f), shader, depthPass);    // cu 1-2 cm peste platforma, ca sa nu clipeasca
	for (const HutPlacement& h : hutRow)
		drawModel(huts[h.model], hutMatrix(h), shader, depthPass);   // primesc si arunca umbre

	// decorul; vaporul din larg e mereu in afara hartilor de umbre, deci nu intra in pass-ul de umbre.
	// Copacii si tufele se leagana in vant: shaderul (scena si umbre) ii deformeaza dupa swayAmount
	float propTime = (float)glfwGetTime();
	GLuint sp = shader.shaderProgram;
	glUniform3fv(glGetUniformLocation(sp, "swayDir"), 1, glm::value_ptr(windDir));
	glUniform1f(glGetUniformLocation(sp, "swayTime"), propTime);
	for (const Prop& p : props) {
		if (depthPass && p.speed > 0.0f)
			continue;
		float sway = swayFactor(p.model);
		if (sway > 0.0f) {
			// adiere usoara si fara vant; cu vant (V) mult mai tare, iar cu furtuna (V + R) cel mai tare
			glUniform1f(glGetUniformLocation(sp, "swayAmount"), sway * (0.12f + 0.45f * windStrength));
			glUniform1f(glGetUniformLocation(sp, "swayHeight"), propHalfSize[p.model].y);
		}
		drawModel(propModels[p.model], propMatrix(p, propTime), shader, depthPass);
		if (sway > 0.0f)
			glUniform1f(glGetUniformLocation(sp, "swayAmount"), 0.0f);   // restul obiectelor stau pe loc
	}

	// piata: casele de pescar si giruetele lor
	for (size_t i = 0; i < fisherHouses.size(); i++) {
		const FisherHouse& h = fisherHouses[i];
		drawModel(fisherHouseModel[h.model], fisherHouseMatrix(h), shader, depthPass);
		drawModel(fisherVaneModel[h.model], vaneMatrix(i), shader, depthPass);
	}
	drawModel(lighthouse, glm::mat4(1.0f), shader, depthPass);

	// cheiul: platforma (x -2.2..1.9 in model) sta pe marginea malului (x = 30), pasarela iese in mare spre +X;
	// coborat 0.3 m ca stalpii sa intre in apa si la golul valurilor (pasarela ramane la ~0.1 m peste apa)
	drawModel(pier, glm::translate(glm::mat4(1.0f), glm::vec3(28.1f, 0.15f, 10.0f)), shader, depthPass);
	
	// felinarele: stalpul fix + felinarul legănat in jurul carligului (transformare ierarhica:
// matricea felinarului = matricea stalpului * legănarea)
	for (const Lamppost& l : lampposts) {
		glm::mat4 postM = lamppostMatrix(l);
		drawModel(lampPole, postM, shader, depthPass);
		drawModel(lampLantern, postM * lanternSwing(l), shader, depthPass);
	}
	//barca: leganata de valuri; carma si maneta sunt copii ale barcii (transformare ierarhica)
	glm::mat4 boatM = boatMatrix();
	drawModel(boat, boatM, shader, depthPass);
	drawModel(boatWheel, boatM * rotateAround(wheelCenter, wheelAngle, glm::vec3(0.0f, 0.0f, 1.0f)), shader, depthPass);
	drawModel(boatThrottle, boatM * rotateAround(throttlePivot, throttleAngle, glm::vec3(1.0f, 0.0f, 0.0f)), shader, depthPass);

	// casa din larg: doar in imaginea finala, nu si in pass-ul de umbre
// (e in afara zonei acoperite de shadow map, iar asa nu desenam degeaba 65k triunghiuri)
	if (!depthPass)
		drawModel(islandHouse, islandMatrix, shader, depthPass);
}

// trimite toate luminile (soare/luna + spotul farului) catre un shader; totul in eye space
void sendLightUniforms(GLuint prog) {
	glm::vec3 sunColor = nightMode ? glm::vec3(0.25f, 0.3f, 0.45f) : lightColor;  // noaptea: luna, rece si slaba
	glUniform3fv(glGetUniformLocation(prog, "lightDir"), 1,
		glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));
	glUniform3fv(glGetUniformLocation(prog, "lightColor"), 1, glm::value_ptr(sunColor));

	// fasciculul se roteste orizontal si e inclinat putin in jos, ca sa atinga apa si malul
	glm::vec3 beamDir = glm::normalize(glm::vec3(cos(glm::radians(beamAngle)), -0.3f, sin(glm::radians(beamAngle))));
	glm::vec3 spotPosEye = glm::vec3(view * glm::vec4(lampPos, 1.0f));
	glm::vec3 spotDirEye = glm::mat3(view) * beamDir;
	glm::vec3 beamColor = nightMode ? spotColor : glm::vec3(0.0f);  // farul lumineaza doar noaptea

	glUniform3fv(glGetUniformLocation(prog, "spotPosEye"), 1, glm::value_ptr(spotPosEye));
	glUniform3fv(glGetUniformLocation(prog, "spotDirEye"), 1, glm::value_ptr(spotDirEye));
	glUniform3fv(glGetUniformLocation(prog, "spotColor"), 1, glm::value_ptr(beamColor));
	glUniform1f(glGetUniformLocation(prog, "spotCutOff"), glm::cos(glm::radians(10.0f)));
	glUniform1f(glGetUniformLocation(prog, "spotOuterCutOff"), glm::cos(glm::radians(15.0f)));

	// felinarele - aprinse doar noaptea; pozitia luminii urmeaza felinarul care se leagana
	int n = (int)lampposts.size();
	if (n > MAX_POINT_LIGHTS) n = MAX_POINT_LIGHTS;
	glUniform1i(glGetUniformLocation(prog, "numPointLights"), nightMode ? n : 0);
	for (int i = 0; i < n; i++) {
		glm::vec3 posEye = glm::vec3(view * glm::vec4(lanternLightPos(lampposts[i]), 1.0f));
		std::string name = "pointLightPosEye[" + std::to_string(i) + "]";
		glUniform3fv(glGetUniformLocation(prog, name.c_str()), 1, glm::value_ptr(posEye));
	}
	glUniform3fv(glGetUniformLocation(prog, "pointLightColor"), 1, glm::value_ptr(lanternColor));

	// ceata are culoarea cerului -> obiectele departate se "topesc" in orizont
	glUniform1f(glGetUniformLocation(prog, "fogDensity"), fogDensities[fogLevel]);
	glUniform3fv(glGetUniformLocation(prog, "fogColor"), 1, glm::value_ptr(currentSky()));
}

// cerul procedural: un dreptunghi pe tot ecranul, desenat inaintea scenei, fara depth test
void drawSky() {
	skyShader.useShaderProgram();
	GLuint sp = skyShader.shaderProgram;

	// doar rotatia camerei (fara translatie) -> cerul pare la infinit, nu se apropie cand mergi
	glm::mat4 camView = myCamera.getViewMatrix();
	glm::mat4 viewNoTranslation = glm::mat4(glm::mat3(camView));
	glm::mat4 invViewProj = glm::inverse(projection * viewNoTranslation);
	glUniformMatrix4fv(glGetUniformLocation(sp, "invViewProj"), 1, GL_FALSE, glm::value_ptr(invViewProj));

	// soarele/luna sta pe cer exact in directia din care vine lumina (J/L il misca)
	glm::mat4 rot = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	glm::vec3 sunDir = glm::normalize(glm::vec3(rot * glm::vec4(lightDir, 0.0f)));
	glUniform3fv(glGetUniformLocation(sp, "sunDirWorld"), 1, glm::value_ptr(sunDir));

	glm::vec3 zenith = nightMode ? glm::vec3(0.0f, 0.0f, 0.02f) : glm::vec3(0.25f, 0.45f, 0.75f);
	glUniform3fv(glGetUniformLocation(sp, "horizonColor"), 1, glm::value_ptr(currentSky()));
	glUniform3fv(glGetUniformLocation(sp, "zenithColor"), 1, glm::value_ptr(zenith));
	glUniform1i(glGetUniformLocation(sp, "night"), nightMode ? 1 : 0);
	glUniform1f(glGetUniformLocation(sp, "skyFog"), fogLevel == 2 ? 0.85f : 0.0f);

	glDisable(GL_DEPTH_TEST);
	screenQuad.Draw(skyShader);
	glEnable(GL_DEPTH_TEST);
}

void renderScene() {

	// depth maps creation pass
	//TODO - Send the light-space transformation matrix to the depth map creation shader and
	//		 render the scene in the depth map
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));

	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
		1,
		GL_FALSE,
		glm::value_ptr(computeLightSpaceTrMatrix()));

	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);

	drawObjects(depthMapShader, true);

	// a doua harta: doar casa din larg
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE,
		glm::value_ptr(computeIslandLightSpaceTrMatrix()));
	glViewport(0, 0, ISLAND_SHADOW_SIZE, ISLAND_SHADOW_SIZE);
	glBindFramebuffer(GL_FRAMEBUFFER, islandShadowFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawModel(islandHouse, islandMatrix, depthMapShader, true);
	

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	

	// render depth map on screen - toggled with the M key

	if (showDepthMap) {
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT);

		screenQuadShader.useShaderProgram();

		//bind the depth map
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);

		glDisable(GL_DEPTH_TEST);
		screenQuad.Draw(screenQuadShader);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);   // inapoi pentru umbre
		glEnable(GL_DEPTH_TEST);
	}
	else {

		// final scene rendering pass (with shadows)

		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		drawSky();
		// un singur shader pentru scena; flat/smooth se alege printr-un uniform
		myCustomShader.useShaderProgram();
		GLuint prog = myCustomShader.shaderProgram;
		glUniform1i(glGetUniformLocation(prog, "flatShading"), flatMode ? 1 : 0);

		view = myCamera.getViewMatrix();
		glUniformMatrix4fv(glGetUniformLocation(prog, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(prog, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
		sendLightUniforms(prog);

		//bind the shadow map
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(prog, "shadowMap"), 3);

		glUniformMatrix4fv(glGetUniformLocation(prog, "lightSpaceTrMatrix"), 1, GL_FALSE,
			glm::value_ptr(computeLightSpaceTrMatrix()));

		// a doua harta de umbre (insula din larg), pe unitatea 4
		glActiveTexture(GL_TEXTURE4);
		glBindTexture(GL_TEXTURE_2D, islandDepthTexture);
		glUniform1i(glGetUniformLocation(prog, "shadowMapIsland"), 4);
		glUniformMatrix4fv(glGetUniformLocation(prog, "lightSpaceTrMatrixIsland"), 1, GL_FALSE,
			glm::value_ptr(computeIslandLightSpaceTrMatrix()));

		if (renderMode == 0) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		if (renderMode == 1) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		if (renderMode == 2) glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);

		drawObjects(myCustomShader, false);

		// marea - shader propriu, nu intra in pass-ul de umbre
		waterShader.useShaderProgram();
		GLuint wp = waterShader.shaderProgram;
		glm::mat4 seaModel = glm::mat4(1.0f);
		glUniformMatrix4fv(glGetUniformLocation(wp, "model"), 1, GL_FALSE, glm::value_ptr(seaModel));
		glUniformMatrix4fv(glGetUniformLocation(wp, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(wp, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glUniformMatrix3fv(glGetUniformLocation(wp, "normalMatrix"), 1, GL_FALSE,
			glm::value_ptr(glm::mat3(glm::inverseTranspose(view * seaModel))));
		sendLightUniforms(wp);
		glUniform3fv(glGetUniformLocation(wp, "skyColor"), 1, glm::value_ptr(currentSky()));
		glUniform1f(glGetUniformLocation(wp, "time"), (float)glfwGetTime());
		// apa primeste si ea umbre, din ambele harti (texturile sunt deja legate pe unitatile 3 si 4)
		glUniformMatrix4fv(glGetUniformLocation(wp, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));
		glUniformMatrix4fv(glGetUniformLocation(wp, "lightSpaceTrMatrixIsland"), 1, GL_FALSE, glm::value_ptr(computeIslandLightSpaceTrMatrix()));
		glUniform1i(glGetUniformLocation(wp, "shadowMap"), 3);
		glUniform1i(glGetUniformLocation(wp, "shadowMapIsland"), 4);
		sea.draw();

		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // inapoi la normal pentru restul
		// lampa farului: geamul desenat cu o culoare proprie (nu e afectat de lumini)
		lightShader.useShaderProgram();
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

		// lamp.obj = piesa Glass a farului, exportata la pozitia ei; o marim cu 2% in jurul
		// centrului ei ca sa acopere geamul original (altfel cele doua suprafete s-ar suprapune exact)
		glm::vec3 lampCenter = glm::vec3(0.05f, 21.46f, -37.11f);
		model = glm::translate(glm::mat4(1.0f), lampCenter);
		model = glm::scale(model, glm::vec3(1.02f));
		model = glm::translate(model, -lampCenter);
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

		glm::vec3 lighthouseGlowColor = nightMode ? glm::vec3(1.0f, 0.85f, 0.5f) : glm::vec3(0.55f, 0.6f, 0.6f);
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(lighthouseGlowColor));
		lamp.Draw(lightShader);

		// sticla + flacara felinarelor: aceeasi tehnica ca la lampa farului
		glm::vec3 lanternGlowColor = nightMode ? glm::vec3(1.0f, 0.65f, 0.3f) : glm::vec3(0.6f, 0.6f, 0.58f);
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(lanternGlowColor));
		for (const Lamppost& l : lampposts) {
			model = lamppostMatrix(l) * lanternSwing(l);
			glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
			lampGlow.Draw(lightShader);
		}
		// pescarusii: siluete cu culoare proprie (deschise ziua, inchise noaptea)
		glm::vec3 gullColor = nightMode ? glm::vec3(0.12f, 0.13f, 0.16f) : glm::vec3(0.85f, 0.86f, 0.88f);
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(gullColor));
		seagulls.draw(lightShader.shaderProgram);

		// luminile de navigatie ale barcii: verde si rosu, aprinse noaptea
		glm::mat4 boatM = boatMatrix();
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(boatM));
		glm::vec3 green = nightMode ? glm::vec3(0.1f, 1.0f, 0.2f) : glm::vec3(0.1f, 0.4f, 0.15f);
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(green));
		boatLightGreen.Draw(lightShader);
		glm::vec3 red = nightMode ? glm::vec3(1.0f, 0.1f, 0.05f) : glm::vec3(0.45f, 0.08f, 0.05f);
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(red));
		boatLightRed.Draw(lightShader);

		// ferestrele casei din larg: noaptea lumineaza cald si palpaie, ca de la o lumanare
		float tWin = (float)glfwGetTime();
		float flicker = 0.85f + 0.15f * sin(tWin * 13.0f) * sin(tWin * 7.3f);
		glm::vec3 windowColor = nightMode ? glm::vec3(1.0f, 0.6f, 0.25f) * flicker : glm::vec3(0.08f, 0.08f, 0.09f);
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(islandMatrix));
		glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "emissiveColor"), 1, glm::value_ptr(windowColor));
		islandWindows.Draw(lightShader);

		// geamurile cabinei: semi-transparente (se vede carma prin ele, si portul din cabina)
		glassShader.useShaderProgram();
		GLuint gp = glassShader.shaderProgram;
		glUniformMatrix4fv(glGetUniformLocation(gp, "model"), 1, GL_FALSE, glm::value_ptr(boatM));
		glUniformMatrix4fv(glGetUniformLocation(gp, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(gp, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glm::vec3 glassColor = nightMode ? glm::vec3(0.05f, 0.07f, 0.1f) : glm::vec3(0.6f, 0.7f, 0.75f);
		glUniform3fv(glGetUniformLocation(gp, "glassColor"), 1, glm::value_ptr(glassColor));
		glUniform1f(glGetUniformLocation(gp, "glassAlpha"), 0.25f);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glDisable(GL_CULL_FACE);   // geamul se vede din ambele parti
		boatGlass.Draw(glassShader);
		glEnable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);

		// ploaia: linii semi-transparente, desenate la final peste scena
		if (rainActive) {
			rainShader.useShaderProgram();
			GLuint rp = rainShader.shaderProgram;
			glUniformMatrix4fv(glGetUniformLocation(rp, "view"), 1, GL_FALSE, glm::value_ptr(view));
			glUniformMatrix4fv(glGetUniformLocation(rp, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
			glm::vec3 rainColor = nightMode ? glm::vec3(0.45f, 0.5f, 0.6f) : glm::vec3(0.75f, 0.8f, 0.85f);
			glUniform3fv(glGetUniformLocation(rp, "rainColor"), 1, glm::value_ptr(rainColor));
			glUniform1f(glGetUniformLocation(rp, "rainAlpha"), 0.35f);

			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // culoare noua * alpha + ce era * (1 - alpha)
			glDepthMask(GL_FALSE);    // picaturile nu scriu in depth buffer -> nu se ascund una pe alta
			rain.draw();
			glDepthMask(GL_TRUE);
			glDisable(GL_BLEND);
		}
	}
}

void cleanup() {
	sea.cleanup();
	rain.cleanup();
	seagulls.cleanup();
	glDeleteTextures(1,& depthMapTexture);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &shadowMapFBO);
	glDeleteTextures(1, &islandDepthTexture);
	glDeleteFramebuffers(1, &islandShadowFBO);
	glfwDestroyWindow(glWindow);
	//close GL context and any other GLFW resources
	glfwTerminate();
}

int main(int argc, const char * argv[]) {

	if (!initOpenGLWindow()) {
		glfwTerminate();
		return 1;
	}

	initOpenGLState();
	initObjects();
	initShaders();
	initUniforms();
	initFBO();
	addHutLanterns();   // inainte de coliziuni: si stalpii lor sunt obstacole
	addMarketStall();   // taraba de sub prispa intra in lista de decor
	initColliders();

	glCheckError();

	lastFrame = (float)glfwGetTime();

	while (!glfwWindowShouldClose(glWindow)) {
		float currentFrame = (float)glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		beamAngle += beamSpeed * deltaTime;   // animatia farului
		updateTour(deltaTime);   // turul de prezentare (daca e pornit)
		// vantul inclina ploaia: aceeasi directie si aceeasi intensitate ca la felinare
		seagulls.update(deltaTime);
		updateVanes(deltaTime);   // giruetele de pe casele din piata
		if (rainActive)
			rain.update(deltaTime, myCamera.getPosition(), windDir * (windStrength * 3.0f));
		processMovement();
		renderScene();		

		glfwPollEvents();
		glfwSwapBuffers(glWindow);
	}

	cleanup();

	return 0;
}
