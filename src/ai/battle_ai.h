#pragma once
// VS III elapsed time counts simulated frames, including neither pause
// nor lobby waits. The AI random stream is independent of camera draws.
void battle_ai_seed(unsigned seed);
unsigned battle_ai_random(void);
unsigned battle_ai_seconds(void);
