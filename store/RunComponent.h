#pragma once

// How long a run lasts until the store closes, in s.
const float kRunSeconds = 300.0f;
// Lives at the start of a run.
const int kStartLives = 3;

// One run's score, closing-time clock and lives. Only the player has one.
struct RunComponent {
    int score = 0;
    float timeLeft = kRunSeconds;
    int lives = kStartLives;
};
