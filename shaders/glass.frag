#version 330 core
out vec4 FragColor;

uniform vec3 glassColor;
uniform float glassAlpha;

void main() {
    FragColor = vec4(glassColor, glassAlpha);
}
