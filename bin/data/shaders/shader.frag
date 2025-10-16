#version 150

in vec2 texCoordVarying;

out vec4 FragColor;

uniform sampler2DRect image;

void main()
{
    FragColor = texture(image, texCoordVarying);
    // FragColor = vec4(texCoordVarying/resolution, 1.0, 1.0);
    //FragColor = vec4(1.0, 1.0, 0.0, 1.0);
}
