# Port cu far

Scenă 3D în OpenGL: un port pescăresc pe o insulă, cu far, piață, tavernă de pirați, plajă, bărci și apă animată. Am făcut-o ca proiect la Prelucrare Grafică, UTCN (2026).

![Port cu far](screenshot.png)

## Ce face

- **Iluminare:** Blinn-Phong cu lumină direcțională (soarele), spot (farul) și până la 24 de lumini punctiforme (felinarele).
- **Umbre:** shadow mapping cu două hărți, una pentru port (4096) și una pentru insula din larg (2048), plus PCF 5×5.
- **Apă:** trei unde sinusoidale, normale calculate din gradient și reflexie Fresnel (aproximarea Schlick). Bărcile și geamandurile plutesc pe valuri.
- **Mediu:** cer procedural, ceață exponențială, ploaie din 4000 de particule, vânt.
- **Vegetație:** palmierii și tufele se leagănă în vânt; calculul e în vertex shader.
- **Animație:** stoluri de pescăruși, giruetă, felinare care se balansează.
- **Cameră:** tur automat al scenei pe o curbă Catmull-Rom.
- **Coliziuni:** sferă contra AABB, cu alunecare pe axe.
- **Moduri de afișare:** solid, wireframe, puncte și flat shading.

## Taste

| Tastă | Acțiune |
| --- | --- |
| W A S D + mouse | mișcare cameră |
| Scroll | zoom |
| P | tur de prezentare |
| N | zi / noapte |
| F | ceață |
| R | ploaie |
| V | vânt |
| G | stol nou de pescăruși |
| C | coliziuni on/off |
| E | intră / ieși din cabina bărcii |
| J / L | mută soarele |
| 1 / 2 / 3 | solid / wireframe / puncte |
| 4 | flat shading |
| M | afișează shadow map |
| F11 | fullscreen |
| ESC | ieșire |

## Rulare

Ia `Proiect-SusmanBogdan.exe` de la **Releases** și pune-l în folderul `Proiect-SusmanBogdan/`, lângă `shaders/` și `objects/`. Programul caută aceste foldere relativ la locul de unde pornește, așa că nu-l muta în altă parte.

## Compilare

- Visual Studio 2022, configurația **Release | x64**.
- Bibliotecile folosite: GLFW, GLEW (statică, `glew32s`), GLM, tinyobjloader și stb_image.
- În `Proiect-SusmanBogdan.vcxproj`, căile către `include` și `lib` sunt cele de pe calculatorul meu (`OpenGL_dev_libs`). Schimbă-le cu ale tale înainte de build.

## Modele 3D

Modelele vin de pe Sketchfab și le-am convertit și adaptat pentru proiect. Plaja, drumul pavat, masa tarabei și texturile lor sunt generate procedural, cu scripturi proprii.

| Model | Autor | Licență |
| --- | --- | --- |
| LightHouse | DoobiDooba | CC BY 4.0 |
| Wooden Pier_22_MB | Mehdi Shahsavan | CC BY 4.0 |
| Lantern_lamppost_Lamp_24_MB | Mehdi Shahsavan | CC BY 4.0 |
| Fisher boat | Batuhan13 | CC BY 4.0 |
| The house lost at sea | Michel Donze | CC BY-NC 4.0 |
| Hut - Barracks Package / Low Poly | Renend Studio | CC BY 4.0 |
| Fishermanhouse | muhriddinqurboonov3646 | CC BY 4.0 |
| Pirate Tavern | WillBrapLane | CC BY 4.0 |
| Stylized Pirate Island Pack | CG Lads | CC BY 4.0 |
| DAE - 5 Props - Fishing Set | AntijnvanderGun | CC BY 4.0 |
| Cutting board with Fish | m4ty1k4 | CC BY 4.0 |
| Full Low Poly Sea & Ships Pack | Muyaya Concept | CC BY 4.0 |
| Low Poly Plastic Crates | Pixel_Monster | CC BY 4.0 |
| [LOW POLY] Fish Crate | Lil Boneng | CC BY 4.0 |
| Toon Low-Poly Anchor | Dakotes | CC BY 4.0 |
| Coiled Rope 2, Coiled Chain on Spool, Low-Poly Fishing Rod | TepidGames | CC BY 4.0 |
| Mossy Brick (textură) | Poly Haven | CC0 |

## Autor

Susman Bogdan, Calculatoare, UTCN
