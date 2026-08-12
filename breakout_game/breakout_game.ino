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
#define COLOR_PADDLE    TFT_WHITE
#define COLOR_BALL      TFT_YELLOW

#define OFFSET_X 10
#define SCOREBOARD_Y 6

#define FIELD_Y 82
#define FIELD_W 220  
#define FIELD_H 228  

#define PADDLE_W 38
#define PADDLE_H 6
int paddleX = 100;
#define PADDLE_Y (FIELD_Y + FIELD_H - 16)

float ballX = 120.0, ballY = 180.0;
float ballSpeedX = 3.5, ballSpeedY = -3.5;
#define BALL_RADIUS 3

#define BRICK_ROWS 3
#define BRICK_COLS 7
#define BRICK_W    28
#define BRICK_H    10
#define BRICK_GAP  2

struct Brick {
  int x;
  int y;
  bool active;
  uint16_t color;
  int points;
};

Brick bricks[BRICK_ROWS * BRICK_COLS];

const uint16_t ROW_COLORS[3] = { TFT_RED, TFT_ORANGE, TFT_GREEN };
const int ROW_POINTS[3] = { 30, 20, 10 };

long score = 0;
long highScore = 0;
int lives = 3;
int level = 1;
bool gameOver = false;

void playSoundBounce()  { tone(BUZZER_PIN, 600, 15); }
void playSoundBrick()   { tone(BUZZER_PIN, 1200, 25); }
void playSoundLevelUp() { tone(BUZZER_PIN, 800, 60); delay(65); tone(BUZZER_PIN, 1400, 100); }
void playSoundLoseLife(){ tone(BUZZER_PIN, 200, 100); delay(105); tone(BUZZER_PIN, 150, 150); }
void playSoundGameOver(){ tone(BUZZER_PIN, 200, 200); delay(210); tone(BUZZER_PIN, 130, 400); }

void initGame();
void initBricks();
void updateGame();
void renderGameScreen();
void handleInput();
void drawHeart(int x, int y, uint16_t color);

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  tft.init();
  tft.setRotation(2); 

  spr.setColorDepth(8);
  spr.createSprite(240, 320);

  randomSeed(analogRead(36));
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
  level = 1;
  gameOver = false;

  paddleX = OFFSET_X + (FIELD_W / 2) - (PADDLE_W / 2);
  ballX = paddleX + (PADDLE_W / 2);
  ballY = PADDLE_Y - 10;
  
  ballSpeedX = 3.5;
  ballSpeedY = -3.5;

  initBricks();
  renderGameScreen();
}

void initBricks() {
  int idx = 0;
  int startX = OFFSET_X + 6;
  int startY = FIELD_Y + 15;

  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) {
      bricks[idx].x = startX + c * (BRICK_W + BRICK_GAP);
      bricks[idx].y = startY + r * (BRICK_H + BRICK_GAP);
      bricks[idx].active = true;
      bricks[idx].color = ROW_COLORS[r];
      bricks[idx].points = ROW_POINTS[r];
      idx++;
    }
  }
}

void updateGame() {
  ballX += ballSpeedX;
  ballY += ballSpeedY;

  if (ballX - BALL_RADIUS <= OFFSET_X) {
    ballX = OFFSET_X + BALL_RADIUS;
    ballSpeedX *= -1;
    playSoundBounce();
  } else if (ballX + BALL_RADIUS >= OFFSET_X + FIELD_W) {
    ballX = OFFSET_X + FIELD_W - BALL_RADIUS;
    ballSpeedX *= -1;
    playSoundBounce();
  }

  if (ballY - BALL_RADIUS <= FIELD_Y) {
    ballY = FIELD_Y + BALL_RADIUS;
    ballSpeedY *= -1;
    playSoundBounce();
  }

  if (ballY + BALL_RADIUS >= PADDLE_Y && ballY - BALL_RADIUS <= PADDLE_Y + PADDLE_H) {
    if (ballX + BALL_RADIUS >= paddleX && ballX - BALL_RADIUS <= paddleX + PADDLE_W) {
      ballY = PADDLE_Y - BALL_RADIUS;
      ballSpeedY = -abs(ballSpeedY);

      float hitOffset = (ballX - (paddleX + PADDLE_W / 2.0)) / (PADDLE_W / 2.0);
      ballSpeedX = hitOffset * 4.2;

      playSoundBounce();
    }
  }

  int activeBricks = 0;
  for (int i = 0; i < BRICK_ROWS * BRICK_COLS; i++) {
    if (bricks[i].active) {
      activeBricks++;
      if (ballX + BALL_RADIUS >= bricks[i].x && ballX - BALL_RADIUS <= bricks[i].x + BRICK_W &&
          ballY + BALL_RADIUS >= bricks[i].y && ballY - BALL_RADIUS <= bricks[i].y + BRICK_H) {
        
        bricks[i].active = false;
        ballSpeedY *= -1;
        score += bricks[i].points * level;
        if (score > highScore) highScore = score;

        playSoundBrick();
        break;
      }
    }
  }

  if (activeBricks == 0) {
    level++;
    playSoundLevelUp();
    initBricks();

    float speedBoost = 1.0 + (level * 0.15);
    ballX = paddleX + (PADDLE_W / 2);
    ballY = PADDLE_Y - 10;
    ballSpeedX = (ballSpeedX > 0 ? 3.5 : -3.5) * speedBoost;
    ballSpeedY = -3.5 * speedBoost;
  }

  if (ballY - BALL_RADIUS >= FIELD_Y + FIELD_H) {
    lives--;
    playSoundLoseLife();

    if (lives <= 0) {
      gameOver = true;
      playSoundGameOver();
    } else {
      ballX = paddleX + (PADDLE_W / 2);
      ballY = PADDLE_Y - 10;
      ballSpeedX = 3.5;
      ballSpeedY = -3.5;
    }
  }
}

void drawHeart(int x, int y, uint16_t color) {
  spr.fillCircle(x + 2, y + 2, 2, color);
  spr.fillCircle(x + 6, y + 2, 2, color);
  spr.fillTriangle(x, y + 2, x + 8, y + 2, x + 4, y + 7, color);
}

void renderGameScreen() {
  spr.fillSprite(COLOR_BG);

  spr.fillRoundRect(OFFSET_X - 2, SCOREBOARD_Y, FIELD_W + 4, 70, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(OFFSET_X - 2, SCOREBOARD_Y, FIELD_W + 4, 70, 4, COLOR_BORDER);

  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(1);
  spr.setCursor(OFFSET_X + 6, SCOREBOARD_Y + 6);
  spr.print("BREAKOUT ARCADE");

  spr.fillRoundRect(OFFSET_X + 4, SCOREBOARD_Y + 20, 52, 44, 3, COLOR_BG);
  spr.drawRoundRect(OFFSET_X + 4, SCOREBOARD_Y + 20, 52, 44, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(OFFSET_X + 8, SCOREBOARD_Y + 24);
  spr.print("SCORE");
  spr.setTextColor(COLOR_TEXT);
  spr.setTextSize(2);
  spr.setCursor(OFFSET_X + 8, SCOREBOARD_Y + 40);
  spr.print(score);

  spr.setTextSize(1);
  spr.fillRoundRect(OFFSET_X + 59, SCOREBOARD_Y + 20, 52, 44, 3, COLOR_BG);
  spr.drawRoundRect(OFFSET_X + 59, SCOREBOARD_Y + 20, 52, 44, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(OFFSET_X + 63, SCOREBOARD_Y + 24);
  spr.print("HIGH");
  spr.setTextColor(TFT_MAGENTA);
  spr.setTextSize(2);
  spr.setCursor(OFFSET_X + 63, SCOREBOARD_Y + 40);
  spr.print(highScore);

  spr.setTextSize(1);
  spr.fillRoundRect(OFFSET_X + 114, SCOREBOARD_Y + 20, 46, 44, 3, COLOR_BG);
  spr.drawRoundRect(OFFSET_X + 114, SCOREBOARD_Y + 20, 46, 44, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(OFFSET_X + 118, SCOREBOARD_Y + 24);
  spr.print("LVL");
  spr.setTextColor(TFT_GREEN);
  spr.setTextSize(2);
  spr.setCursor(OFFSET_X + 118, SCOREBOARD_Y + 40);
  spr.print(level);

  spr.setTextSize(1);
  spr.fillRoundRect(OFFSET_X + 163, SCOREBOARD_Y + 20, 53, 44, 3, COLOR_BG);
  spr.drawRoundRect(OFFSET_X + 163, SCOREBOARD_Y + 20, 53, 44, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_BORDER);
  spr.setCursor(OFFSET_X + 167, SCOREBOARD_Y + 24);
  spr.print("LIVES");

  int heartStartX = OFFSET_X + 166;
  int heartY = SCOREBOARD_Y + 42;
  for (int i = 0; i < lives; i++) {
    drawHeart(heartStartX + (i * 14), heartY, TFT_RED);
  }

  spr.drawRoundRect(OFFSET_X - 2, FIELD_Y - 2, FIELD_W + 4, FIELD_H + 4, 4, COLOR_BORDER);

  for (int py = FIELD_Y + 12; py < FIELD_Y + FIELD_H - 10; py += 18) {
    for (int px = OFFSET_X + 12; px < OFFSET_X + FIELD_W; px += 18) {
      spr.drawPixel(px, py, 0x18C3);
    }
  }

  for (int i = 0; i < BRICK_ROWS * BRICK_COLS; i++) {
    if (bricks[i].active) {
      spr.fillRoundRect(bricks[i].x, bricks[i].y, BRICK_W, BRICK_H, 2, bricks[i].color);
      spr.drawRoundRect(bricks[i].x, bricks[i].y, BRICK_W, BRICK_H, 2, TFT_WHITE);
    }
  }

  spr.fillRoundRect(paddleX, PADDLE_Y, PADDLE_W, PADDLE_H, 2, COLOR_PADDLE);
  spr.drawRoundRect(paddleX, PADDLE_Y, PADDLE_W, PADDLE_H, 2, COLOR_BORDER);

  spr.fillCircle((int)ballX, (int)ballY, BALL_RADIUS, COLOR_BALL);

  if (gameOver) {
    spr.fillRoundRect(OFFSET_X + 40, FIELD_Y + 75, 140, 65, 6, TFT_BLACK);
    spr.drawRoundRect(OFFSET_X + 40, FIELD_Y + 75, 140, 65, 6, TFT_RED);
    
    spr.setTextColor(TFT_RED);
    spr.setTextSize(2);
    spr.setCursor(OFFSET_X + 48, FIELD_Y + 87);
    spr.print("GAME OVER");

    spr.setTextColor(TFT_WHITE);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 52, FIELD_Y + 115);
    spr.print("Click to Retry");
  }

  spr.pushSprite(0, 0);
}

void handleInput() {
  int xVal = analogRead(JOY_X);

  if (xVal < 1200) {
    paddleX = max(OFFSET_X + 2, paddleX - 5);
  } else if (xVal > 2800) {
    paddleX = min(OFFSET_X + FIELD_W - PADDLE_W - 2, paddleX + 5);
  }
}