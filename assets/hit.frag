uniform sampler2D picture;
uniform float time;  // seconds since the game scene started

// Tints the picture red every other tenth of a second, so a stunned person blinks 5 times a second.
void main() {
    vec4 pixel = texture2D(picture, gl_TexCoord[0].xy);
    if (mod(time * 10.0, 2.0) < 1.0) {
        pixel.rgb = pixel.rgb * 0.4 + vec3(0.6, 0.0, 0.0);
    }
    gl_FragColor = pixel;
}
