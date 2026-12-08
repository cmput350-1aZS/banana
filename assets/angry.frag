uniform sampler2D picture;

void main() {
    vec4 pixel = texture2D(picture, gl_TexCoord[0].xy);
    pixel.g = pixel.g * 0.4;
    pixel.b = pixel.b * 0.4;
    pixel.r = pixel.r * 0.4 + 0.6;
    gl_FragColor = pixel;
}