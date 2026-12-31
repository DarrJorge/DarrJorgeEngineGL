#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_texture;
uniform vec4 u_color;

void main()
{
    // Unlit: the texture (a white 1x1 one for solid sprites) tinted by the sprite colour, alpha included.
    FragColor = texture(u_texture, TexCoord) * u_color;
}
