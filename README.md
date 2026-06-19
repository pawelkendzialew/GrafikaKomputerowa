# Pokoj z oknem — projekt z grafiki komputerowej (OpenGL)

Symulacja wnetrza pokoju z oknem, przez ktore wpada swiatlo sloneczne, oraz lampa
jako drugie zrodlo swiatla. W pokoju znajduja sie trzy niezalezne animowane obiekty:
wentylator sufitowy, zaslony i obracajacy sie globus na biurku. Sterowanie kamera
i parametrami swiatel odbywa sie z klawiatury i myszy.

## Wymagania

- Windows 10/11
- Visual Studio 2022 (z komponentem "Desktop development with C++")
- CMake (Visual Studio 2022 ma go wbudowanego, nie trzeba instalowac osobno)
- Polaczenie z internetem (jednorazowo, do pobrania 4 bibliotek opisanych nizej)

## Krok 1 — pobranie wymaganych bibliotek

Ten projekt korzysta z czterech standardowych, darmowych bibliotek C++ do OpenGL.
Nie sa one dolaczone do archiwum (zajmuja duzo miejsca i normalnie sciaga sie je
samemu) — trzeba je pobrac i wrzucic do folderu `libs/`, zgodnie z ponizszym:

```
RoomProject/
  libs/
    glfw/     <- tutaj zawartosc repo GLFW
    glad/     <- tutaj wygenerowane GLAD (include/ + src/glad.c)
    glm/      <- tutaj zawartosc repo GLM
    stb/      <- tutaj plik stb_image.h
```

### 1. GLFW (okno, klawiatura, mysz)
1. Wejdz na https://github.com/glfw/glfw
2. Kliknij zielony przycisk "Code" -> "Download ZIP"
3. Rozpakuj i skopiuj CALA zawartosc rozpakowanego folderu (ten z plikiem CMakeLists.txt
   w środku) do `RoomProject/libs/glfw/`

   Czyli powinno istnieć: `RoomProject/libs/glfw/CMakeLists.txt`

### 2. GLAD (loader funkcji OpenGL)
1. Wejdz na https://glad.dav1d.de/
2. Ustaw: Language = C/C++, Specification = OpenGL, API gl = Version 3.3,
   Profile = Core, zostaw resztę domyślną
3. Kliknij "GENERATE" na dole strony
4. Pobierz wygenerowany plik `glad.zip` i rozpakuj
5. Skopiuj folder `include/` oraz plik `src/glad.c` do `RoomProject/libs/glad/`

   Czyli powinno istnieć:
   `RoomProject/libs/glad/include/glad/glad.h`
   `RoomProject/libs/glad/include/KHR/khrplatform.h`
   `RoomProject/libs/glad/src/glad.c`

### 3. GLM (matematyka — wektory, macierze)
1. Wejdz na https://github.com/g-truc/glm
2. "Code" -> "Download ZIP", rozpakuj
3. Skopiuj folder `glm` (ten ZAGNIEZDZONY, ze srodka rozpakowanego archiwum —
   ten, ktory zawiera pliki .hpp) do `RoomProject/libs/glm/`

   Czyli powinno istnieć: `RoomProject/libs/glm/glm/glm.hpp`
   (tak, "glm" wystapi dwa razy w sciezce — to jest poprawne)

### 4. stb_image.h (wczytywanie tekstur)
1. Wejdz na https://github.com/nothings/stb/blob/master/stb_image.h
2. Kliknij "Raw", potem Ctrl+S aby zapisac plik
3. Zapisz go jako `RoomProject/libs/stb/stb_image.h`

   To wystarczy — `CMakeLists.txt` automatycznie wygeneruje potrzebny plik
   `stb_image_impl.cpp` przy pierwszej konfiguracji projektu (CMake configure).
   Nie trzeba nic robic recznie.

## Krok 2 — otwarcie projektu w Visual Studio

1. Otworz Visual Studio 2022
2. "Open a local folder" -> wskaz folder `RoomProject`
3. Visual Studio automatycznie wykryje `CMakeLists.txt` i skonfiguruje projekt
   (zobaczysz to w oknie Output — "CMake generation started...")
4. Z górnego menu wybierz konfiguracje `x64-Debug` (lub `x64-Release`)
5. W panelu "Solution Explorer" -> przejdz do widoku "CMake Targets View",
   kliknij prawym na `RoomProject.exe` -> "Set as Startup Item"
6. Wcisnij `Ctrl+F5` (uruchom bez debugowania) lub `F5` (z debugowaniem)

Jesli wszystko sie skompiluje, zobaczysz konsole z lista sterowania, a potem
otworzy sie okno z pokojem (poczatkowo tekstury beda szare, dopóki nie wgrasz
plikow do `textures/` — patrz `textures/PRZECZYTAJ_TEKSTURY.txt`).

## Krok 3 — wgranie tekstur

Wrzuc 7 plikow obrazow (jpg/png) do folderu `RoomProject/textures/` o nazwach:
`floor.jpg`, `wall.jpg`, `ceiling.jpg`, `wood.jpg`, `fabric.jpg`, `metal.jpg`, `globe.jpg`.

Szczegoly w `textures/PRZECZYTAJ_TEKSTURY.txt`. Po przebudowaniu projektu
(Ctrl+Shift+B) tekstury skopiuja sie automatycznie do folderu z .exe.

## Sterowanie w programie

```
W A S D       - poruszanie kamera (chodzenie po pokoju)
Q / E         - kamera w dol / w gore
mysz          - rozglad (kamera FPS, patrzenie w boki/gora/dol)
strzalki      - kierunek swiatla slonecznego
[ / ]         - intensywnosc slonca: zmniejsz / zwieksz
I J K L       - przesuwanie lampy w plaszczyznie pokoju
U / H         - wysokosc lampy: w gore / w dol
1 / 2         - intensywnosc lampy: zmniejsz / zwieksz
3 / 4 / 5     - kolor lampy: cieply / chlodny / neutralny
C             - rozsun / zasun zaslony
SPACJA        - pauza / wznowienie animacji (wentylator, globus)
ESC           - wyjscie z programu
```

## Struktura projektu

```
RoomProject/
  CMakeLists.txt          - konfiguracja budowania
  README.md                - ten plik
  src/
    main.cpp                - petla glowna, scena, input, animacje
  include/
    Shader.h                - kompilacja/uzywanie shaderow GLSL
    Camera.h                 - kamera FPS
    Mesh.h                    - kontener VAO/VBO/EBO
    Geometry.h                 - generatory bryl (box, walec, kula, plaszczyzna, sciana z otworem)
    Texture.h                   - wczytywanie tekstur (stb_image)
    Light.h                       - struktury DirectionalLight / PointLight
  shaders/
    phong.vert / phong.frag        - oswietlenie Phong (2 zrodla) + tekstura
    glass.vert / glass.frag         - przezroczysta szyba okienna
  textures/
    PRZECZYTAJ_TEKSTURY.txt          - instrukcja jakie pliki wgrac
  libs/                                - TU wrzucasz pobrane biblioteki (patrz Krok 1)
```

## Opis zalozen projektowych (do raportu/dokumentacji)

1. **Animowany model 3D — minimum 3 niezalezne obiekty:**
   - Wentylator sufitowy: trzy lopatki rotujace wokol osi Y w czasie rzeczywistym.
   - Zaslony: dwa panele przesuwajace sie na boki (reakcja na klawisz C) plus
     drobna animacja "powiewu" (sinusoidalne przesuniecie w osi X).
   - Globus na biurku: rotacja wokol osi nachylonej 23.5 stopnia (jak Ziemia),
     niezalezna od pozostalych animacji.

2. **Bryly z tekstura + dwa zrodla swiatla:**
   - Geometria budowana z prymitywow (plaszczyzny, prostopadloscianu, walca, kuli)
     z poprawnie wyliczonymi normalnymi i wspolrzednymi UV.
   - Model oswietlenia Phong (ambient + diffuse + specular) liczony w fragment
     shaderze dla dwoch zrodel jednoczesnie:
     a) `DirectionalLight` — swiatlo sloneczne wpadajace przez okno, bez zanikania
        z odlegloscia (jak prawdziwe slonce).
     b) `PointLight` — lampa stojaca wewnatrz pokoju, z fizycznym tłumieniem
        (constant/linear/quadratic attenuation).

3. **Interakcja z uzytkownikiem:**
   - Pelna kamera FPS (WASD + mysz) do swobodnego oglądania sceny.
   - Klawiatura zmienia w czasie rzeczywistym: kierunek i intensywnosc slonca,
     pozycje (XYZ)/intensywnosc/kolor lampy, stan zaslon, oraz pozwala
     zapauzowac/wznowic animacje.

## Mozliwe rozszerzenia (jesli bedzie potrzeba rozwiniecia projektu)

- Cienie (shadow mapping) od lampy i/lub slonca.
- Mapy normalnych (normal mapping) dla bardziej realistycznych tekstur.
- Wiecej mebli / detali wnetrza.
- Prosty system "dnia i nocy" — automatyczna animacja kierunku slonca w czasie.
