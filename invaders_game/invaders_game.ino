#include <TFT_eSPI.h>
#include <SPI.h>

#define JOY_X     34
#define JOY_Y     35
#define JOY_SW    32
#define BUZZER_PIN 25

TFT_eSPI tft = TFT_eSPI(); 
TFT_eSprite spr = TFT_eSprite(&tft); 

#define COLOR_BG        0x0842 
#define COLOR_PANEL_BG  0x18E5 
#define COLOR_BORDER    TFT_CYAN
#define COLOR_TEXT      TFT_YELLOW
#define COLOR_MUTED     TFT_SILVER
#define COLOR_PLAYER    TFT_GREEN
#define COLOR_LASER     TFT_YELLOW
#define COLOR_E_LASER   TFT_RED

#define HEADER_H 26

#define SIDEBAR_X 6
#define SIDEBAR_W 60

#define FIELD_X 72
#define FIELD_Y (HEADER_H + 6)
#define FIELD_W 162
#define FIELD_H (320 - FIELD_Y - 6)

struct Laser {
  int x;
  int y;
  bool active;
};

struct Alien {
  int x;
  int y;
  bool alive;
  uint16_t color;
  int type;
};

struct Particle {
  int x;
  int y;
  int vx;
  int vy;
  int life;
  uint16_t color;
};

int playerX = FIELD_X + 60;
#define PLAYER_Y (FIELD_Y + FIELD_H - 16)
#define PLAYER_W 16
#define PLAYER_H 8

#define MAX_P_LASERS 4
Laser pLasers[MAX_P_LASERS];

#define ALIEN_ROWS 5
#define ALIEN_COLS 5
#define TOTAL_ALIENS (ALIEN_ROWS * ALIEN_COLS)
Alien aliens[TOTAL_ALIENS];

const uint16_t ALIEN_ROW_COLORS[5] = { TFT_MAGENTA, TFT_CYAN, TFT_YELLOW, TFT_ORANGE, TFT_GREEN };

int alienDir = 1;
int alienStepTimer = 0;
int alienStepSpeed = 10; 
Laser eLaser = {0, 0, false};

#define NUM_STARS 16
struct Star { int x; int y; int speed; };
Star stars[NUM_STARS];

#define MAX_PARTICLES 8
Particle particles[MAX_PARTICLES];

long score = 0;
long highScore = 0;
int lives = 3;
int wave = 1;
unsigned long lastInputTime = 0;
bool gameOver = false;

void playSoundShoot()    { tone(BUZZER_PIN, 1200, 10); }
void playSoundHit()      { tone(BUZZER_PIN, 400, 25); delay(25); tone(BUZZER_PIN, 150, 30); }
void playSoundPlayerHit(){ tone(BUZZER_PIN, 150, 80); delay(85); tone(BUZZER_PIN, 90, 120); }
void playSoundGameOver() { tone(BUZZER_PIN, 200, 200); delay(210); tone(BUZZER_PIN, 130, 400); }

void initGame();
void initAliens();
void updateGame();
void renderGameScreen();
void handleInput();
void drawHeart(int x, int y, uint16_t color);
void drawAlien(int ax, int ay, int type, uint16_t color);
void triggerExplosion(int x, int y, uint16_t color);

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  tft.init();
  tft.setRotation(2);

  spr.setColorDepth(8);
  spr.createSprite(240, 320);

  randomSeed(analogRead(36));

  for (int i = 0; i < NUM_STARS; i++) {
    stars[i].x = random(FIELD_X, FIELD_X + FIELD_W);
    stars[i].y = random(FIELD_Y, FIELD_Y + FIELD_H);
    stars[i].speed = random(1, 3);
  }

  for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;

  initGame();
}

void loop() {
  if (gameOver) {
    if (digitalRead(JOY_SW) == LOW) {
      delay(200);
      initGame();
    }
    return;
  }

  handleInput();
  updateGame();
  renderGameScreen();
  delay(16); 
}

void initGame() {
  score = 0;
  lives = 3;
  wave = 1;
  playerX = FIELD_X + (FIELD_W / 2) - (PLAYER_W / 2);
  
  for (int i = 0; i < MAX_P_LASERS; i++) {
    pLasers[i].active = false;
  }
  
  eLaser.active = false;
  gameOver = false;

  initAliens();
}

void initAliens() {
  alienStepSpeed = max(2, 10 - (wave * 2));
  alienDir = 1;

  int idx = 0;
  for (int r = 0; r < ALIEN_ROWS; r++) {
    for (int c = 0; c < ALIEN_COLS; c++) {
      aliens[idx].x = FIELD_X + 6 + (c * 28);
      aliens[idx].y = FIELD_Y + 12 + (r * 18);
      aliens[idx].alive = true;
      aliens[idx].color = ALIEN_ROW_COLORS[r];
      aliens[idx].type = r % 3;
      idx++;
    }
  }
}

void triggerExplosion(int x, int y, uint16_t color) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    particles[i].x = x;
    particles[i].y = y;
    particles[i].vx = random(-3, 4);
    particles[i].vy = random(-3, 4);
    particles[i].life = random(6, 12);
    particles[i].color = color;
  }
}

void updateGame() {
  for (int i = 0; i < NUM_STARS; i++) {
    stars[i].y += stars[i].speed;
    if (stars[i].y > FIELD_Y + FIELD_H) {
      stars[i].y = FIELD_Y;
      stars[i].x = random(FIELD_X, FIELD_X + FIELD_W);
    }
  }

  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life > 0) {
      particles[i].x += particles[i].vx;
      particles[i].y += particles[i].vy;
      particles[i].life--;
    }
  }

  for (int l = 0; l < MAX_P_LASERS; l++) {
    if (pLasers[l].active) {
      pLasers[l].y -= 9;
      if (pLasers[l].y < FIELD_Y) {
        pLasers[l].active = false;
        continue;
      }

      for (int i = 0; i < TOTAL_ALIENS; i++) {
        if (aliens[i].alive) {
          if (pLasers[l].x >= aliens[i].x && pLasers[l].x <= aliens[i].x + 12 &&
              pLasers[l].y >= aliens[i].y && pLasers[l].y <= aliens[i].y + 10) {
            aliens[i].alive = false;
            pLasers[l].active = false;
            score += (30 - (aliens[i].type * 5)) * wave;
            if (score > highScore) highScore = score;

            triggerExplosion(aliens[i].x + 5, aliens[i].y + 5, aliens[i].color);
            playSoundHit();
            break;
          }
        }
      }
    }
  }

  if (eLaser.active) {
    eLaser.y += 4;
    if (eLaser.y > FIELD_Y + FIELD_H) {
      eLaser.active = false;
    }

    if (eLaser.x >= playerX && eLaser.x <= playerX + PLAYER_W &&
        eLaser.y >= PLAYER_Y && eLaser.y <= PLAYER_Y + PLAYER_H) {
      eLaser.active = false;
      lives--;
      triggerExplosion(playerX + (PLAYER_W / 2), PLAYER_Y + 4, TFT_RED);
      playSoundPlayerHit();
      if (lives <= 0) {
        gameOver = true;
        playSoundGameOver();
      }
    }
  }

  alienStepTimer++;
  if (alienStepTimer >= alienStepSpeed) {
    alienStepTimer = 0;

    bool hitEdge = false;
    int livingCount = 0;

    for (int i = 0; i < TOTAL_ALIENS; i++) {
      if (aliens[i].alive) {
        livingCount++;
        if ((alienDir == 1 && aliens[i].x + 12 >= FIELD_X + FIELD_W - 3) ||
            (alienDir == -1 && aliens[i].x <= FIELD_X + 3)) {
          hitEdge = true;
        }
      }
    }

    if (livingCount == 0) {
      wave++;
      initAliens();
      return;
    }

    if (hitEdge) {
      alienDir *= -1;
      for (int i = 0; i < TOTAL_ALIENS; i++) {
        if (aliens[i].alive) {
          aliens[i].y += 7;
          if (aliens[i].y + 10 >= PLAYER_Y) {
            gameOver = true;
            playSoundGameOver();
            return;
          }
        }
      }
    } else {
      for (int i = 0; i < TOTAL_ALIENS; i++) {
        if (aliens[i].alive) {
          aliens[i].x += (alienDir * 3);
        }
      }
    }

    if (!eLaser.active && random(0, 100) < 40) {
      int shooter = random(0, TOTAL_ALIENS);
      if (aliens[shooter].alive) {
        eLaser.x = aliens[shooter].x + 5;
        eLaser.y = aliens[shooter].y + 8;
        eLaser.active = true;
      }
    }
  }
}

void drawHeart(int x, int y, uint16_t color) {
  spr.fillCircle(x + 2, y + 2, 2, color);
  spr.fillCircle(x + 6, y + 2, 2, color);
  spr.fillTriangle(x, y + 2, x + 8, y + 2, x + 4, y + 7, color);
}

void drawAlien(int ax, int ay, int type, uint16_t color) {
  if (type == 0) {
    spr.fillRoundRect(ax + 1, ay + 1, 8, 5, 1, color);
    spr.drawPixel(ax, ay, color);
    spr.drawPixel(ax + 9, ay, color);
    spr.drawFastVLine(ax, ay + 5, 3, color);
    spr.drawFastVLine(ax + 9, ay + 5, 3, color);
  } else if (type == 1) {
    spr.fillRoundRect(ax + 1, ay + 1, 8, 6, 1, color);
    spr.drawPixel(ax + 2, ay + 2, TFT_BLACK);
    spr.drawPixel(ax + 7, ay + 2, TFT_BLACK);
  } else {
    spr.fillCircle(ax + 5, ay + 3, 3, color);
    spr.drawFastVLine(ax + 2, ay + 4, 3, color);
    spr.drawFastVLine(ax + 5, ay + 4, 3, color);
    spr.drawFastVLine(ax + 8, ay + 4, 3, color);
  }
}

void renderGameScreen() {
  spr.fillSprite(COLOR_BG);

  spr.setTextDatum(TC_DATUM);
  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(2);
  spr.drawString("SPACE RAIDERS", 120, 5);
  spr.drawFastHLine(0, HEADER_H, 240, COLOR_BORDER);

  spr.setTextDatum(TL_DATUM);

  spr.fillRoundRect(SIDEBAR_X, FIELD_Y, SIDEBAR_W, FIELD_H, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(SIDEBAR_X, FIELD_Y, SIDEBAR_W, FIELD_H, 4, COLOR_BORDER);

  int cardY = FIELD_Y + 4;
  int cardH = (FIELD_H - 20) / 4;

  spr.fillRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_BG);
  spr.drawRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(SIDEBAR_X + 7, cardY + 6);
  spr.print("SCORE");
  spr.setTextColor(COLOR_TEXT);
  spr.setTextSize(2);
  spr.setCursor(SIDEBAR_X + 7, cardY + 28);
  spr.print(score);

  cardY += cardH + 4;
  spr.setTextSize(1);
  spr.fillRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_BG);
  spr.drawRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(SIDEBAR_X + 7, cardY + 6);
  spr.print("HIGH");
  spr.setTextColor(TFT_MAGENTA);
  spr.setTextSize(2);
  spr.setCursor(SIDEBAR_X + 7, cardY + 28);
  spr.print(highScore);

  cardY += cardH + 4;
  spr.setTextSize(1);
  spr.fillRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_BG);
  spr.drawRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, cardH, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(SIDEBAR_X + 7, cardY + 6);
  spr.print("WAVE");
  spr.setTextColor(TFT_GREEN);
  spr.setTextSize(2);
  spr.setCursor(SIDEBAR_X + 7, cardY + 28);
  spr.print(wave);

  cardY += cardH + 4;
  int lastCardH = (FIELD_Y + FIELD_H - 4) - cardY;
  spr.setTextSize(1);
  spr.fillRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, lastCardH, 3, COLOR_BG);
  spr.drawRoundRect(SIDEBAR_X + 3, cardY, SIDEBAR_W - 6, lastCardH, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_BORDER);
  spr.setCursor(SIDEBAR_X + 7, cardY + 6);
  spr.print("LIVES");

  for (int i = 0; i < lives; i++) {
    drawHeart(SIDEBAR_X + 8 + (i * 12), cardY + 30, TFT_RED);
  }

  spr.drawRoundRect(FIELD_X, FIELD_Y, FIELD_W, FIELD_H, 4, COLOR_BORDER);

  for (int i = 0; i < NUM_STARS; i++) {
    spr.drawPixel(stars[i].x, stars[i].y, 0x31A6);
  }

  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (particles[i].life > 0) {
      spr.drawPixel(particles[i].x, particles[i].y, particles[i].color);
    }
  }

  for (int i = 0; i < TOTAL_ALIENS; i++) {
    if (aliens[i].alive) {
      drawAlien(aliens[i].x, aliens[i].y, aliens[i].type, aliens[i].color);
    }
  }

  spr.fillRoundRect(playerX, PLAYER_Y + 4, PLAYER_W, 6, 2, COLOR_PLAYER);
  spr.fillRect(playerX + 6, PLAYER_Y, 4, 4, COLOR_PLAYER); 

  for (int i = 0; i < MAX_P_LASERS; i++) {
    if (pLasers[i].active) {
      spr.fillRect(pLasers[i].x - 1, pLasers[i].y, 2, 6, COLOR_LASER);
    }
  }

  if (eLaser.active) {
    spr.fillRect(eLaser.x - 1, eLaser.y, 2, 6, COLOR_E_LASER);
  }

  if (gameOver) {
    spr.fillRoundRect(FIELD_X + 10, FIELD_Y + 100, 140, 65, 6, TFT_BLACK);
    spr.drawRoundRect(FIELD_X + 10, FIELD_Y + 100, 140, 65, 6, TFT_RED);
    
    spr.setTextDatum(TC_DATUM);
    spr.setTextColor(TFT_RED);
    spr.setTextSize(2);
    spr.drawString("GAME OVER", FIELD_X + 70, FIELD_Y + 112);

    spr.setTextColor(TFT_WHITE);
    spr.setTextSize(1);
    spr.drawString("Click to Retry", FIELD_X + 70, FIELD_Y + 140);
    spr.setTextDatum(TL_DATUM);
  }

  spr.pushSprite(0, 0);
}

void handleInput() {
  int xVal = analogRead(JOY_X);
  bool btnPressed = (digitalRead(JOY_SW) == LOW);

  if (xVal < 1200) {
    playerX = max(FIELD_X + 2, playerX - 4);
  } else if (xVal > 2800) {
    playerX = min(FIELD_X + FIELD_W - PLAYER_W - 2, playerX + 4);
  }

  if (btnPressed && (millis() - lastInputTime > 110)) {
    for (int i = 0; i < MAX_P_LASERS; i++) {
      if (!pLasers[i].active) {
        pLasers[i].x = playerX + (PLAYER_W / 2);
        pLasers[i].y = PLAYER_Y - 2;
        pLasers[i].active = true;
        playSoundShoot();
        lastInputTime = millis();
        break; 
      }
    }
  }
}