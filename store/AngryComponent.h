#pragma once

// Marks a shopper as angry after a banana hits them: while they have this component they are drawn
// with the red "angry" shader. AngrySystem counts it down and removes it (and the red) at 0.
struct AngryComponent {
    float secondsLeft;
};
