#pragma once

// How long one run lasts, in seconds (5:00 until the store closes).
const float kRunSeconds = 300.0f;
// Lives at the start of a run; the HUD shows one heart per life.
const int kStartLives = 3;

// One run's score, closing-time clock and lives. Only the player has one. RunClockSystem counts
// timeLeft down; the HUD shows score and time, and slips add to score. CatchSystem takes a life
// each time an employee catches the player; 0 lives is game over.
struct RunComponent {
    int score = 0;
    float timeLeft = kRunSeconds;
    int lives = kStartLives;
};
