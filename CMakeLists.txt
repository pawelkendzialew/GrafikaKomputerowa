cmake_minimum_required(VERSION 3.15)
project(RoomProject LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
#  Ten projekt zaklada nastepujaca strukture katalogow po pobraniu bibliotek:
#
#  RoomProject/
#    libs/
#      glfw/        <- pobrane zrodla GLFW (https://www.glfw.org/download)
#      glad/        <- wygenerowane GLAD (https://glad.dav1d.de/) - include/ + src/glad.c
#      glm/         <- naglowkowa biblioteka GLM (https://github.com/g-truc/glm)
#      stb/         <- stb_image.h (https://github.com/nothings/stb)
#
#  Szczegolowa instrukcja pobrania i ustawienia znajduje sie w README.md
# ---------------------------------------------------------------------------

# --- GLFW (budujemy ze zrodel jako podkatalog) ---
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(libs/glfw)

# --- GLAD (prosty cel statyczny zbudowany z wygenerowanych plikow) ---
add_library(glad STATIC libs/glad/src/glad.c)
target_include_directories(glad PUBLIC libs/glad/include)

# --- GLM jest tylko naglowkowa (header-only) ---
add_library(glm_headers INTERFACE)
target_include_directories(glm_headers INTERFACE libs/glm)

# --- stb_image jest tylko naglowkowa ---
add_library(stb_headers INTERFACE)
target_include_directories(stb_headers INTERFACE libs/stb)

# --- Pliki zrodlowe naszego projektu ---
file(GLOB PROJECT_SOURCES
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)

# Implementacja stb_image (jeden plik .cpp definiujacy STB_IMAGE_IMPLEMENTATION).
# Jesli plik nie istnieje (uzytkownik jeszcze nie wykonal Kroku 1 z README),
# tworzymy go automatycznie, zeby budowanie projektu nie wymagalo recznej edycji.
set(STB_IMPL_FILE "${CMAKE_SOURCE_DIR}/libs/stb/stb_image_impl.cpp")
if(EXISTS "${CMAKE_SOURCE_DIR}/libs/stb/stb_image.h" AND NOT EXISTS "${STB_IMPL_FILE}")
    file(WRITE "${STB_IMPL_FILE}" "#define STB_IMAGE_IMPLEMENTATION\n#include \"stb_image.h\"\n")
endif()
if(EXISTS "${STB_IMPL_FILE}")
    list(APPEND PROJECT_SOURCES "${STB_IMPL_FILE}")
endif()

add_executable(RoomProject ${PROJECT_SOURCES})

target_include_directories(RoomProject PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(RoomProject PRIVATE
    glfw
    glad
    glm_headers
    stb_headers
)

if (WIN32)
    target_link_libraries(RoomProject PRIVATE opengl32)
endif()

if (UNIX AND NOT APPLE)
    target_link_libraries(RoomProject PRIVATE GL dl pthread X11)
endif()

# Kopiuj shadery i tekstury do katalogu z exe po kazdej kompilacji,
# zeby sciezki relatywne w main.cpp dzialaly tak samo w Visual Studio jak w terminalu.
add_custom_command(TARGET RoomProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:RoomProject>/shaders
)
add_custom_command(TARGET RoomProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/textures $<TARGET_FILE_DIR:RoomProject>/textures
)
