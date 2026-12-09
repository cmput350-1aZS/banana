uniform sampler2D picture;

// Draws the picture pale blue and half see-through, for the afterimages a dash leaves behind.
void main() {
    vec4 pixel = texture2D(picture, gl_TexCoord[0].xy);
    pixel.rgb = mix(pixel.rgb, vec3(0.55, 0.8, 1.0), 0.5);
    pixel.a *= 0.5;
    gl_FragColor = pixel;
}
