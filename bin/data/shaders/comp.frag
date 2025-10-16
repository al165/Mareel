#version 150

in vec2 texCoordVarying;

out vec4 FragColor;

uniform sampler2DRect image;
uniform sampler2DRect reaction;
uniform ivec2 imageResolution;
uniform ivec2 reactionResolution;
uniform float level;

void main(){
	vec4 r = texture(reaction, reactionResolution*texCoordVarying/imageResolution);
	vec2 dir = vec2(r.g, r.b);
	FragColor = texture(image, texCoordVarying + dir * level);

	// FragColor = texture(reaction, texCoordVarying);
}
