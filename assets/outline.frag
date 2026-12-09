uniform sampler2D picture;
uniform vec2 texel;  // the size of one atlas pixel in texture coordinates (1 / atlas size)
uniform float time;  // seconds since the game scene started

// Banana pixels stay as they are. A see-through pixel that touches the banana on its left,
// right, top or bottom turns white, which draws a 1-pixel outline around the banana.
// The outline fades between faint and solid once a second.
// The picture needs a see-through border, or the outline has no room where the banana touches it.
void main() {
    vec2 at = gl_TexCoord[0].xy;
    vec4 pixel = texture2D(picture, at);
    float touching = texture2D(picture, at + vec2(texel.x, 0.0)).a +
                     texture2D(picture, at - vec2(texel.x, 0.0)).a +
                     texture2D(picture, at + vec2(0.0, texel.y)).a +
                     texture2D(picture, at - vec2(0.0, texel.y)).a;
    if (pixel.a < 0.5 && touching > 0.0) {
        pixel = vec4(1.0, 1.0, 1.0, 0.65 + 0.35 * sin(time * 6.2832));
    }
    gl_FragColor = pixel;
}
