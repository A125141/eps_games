#include <TFT_eSPI.h>
#include <SPI.h>

#define JOY_X     34
#define JOY_Y     35
#define JOY_SW    32
#define BUZZER_PIN 25

TFT_eSPI tft = TFT_eSPI(); 
TFT_eSprite spr = TFT_eSprite(&tft); 

#define BLOCK_SIZE 12 
#define GRID_W 18    
#define GRID_H 22    

#define OFFSET_X 12   
#define OFFSET_Y 48   

#define COLOR_BG        0x0842
#define COLOR_PANEL_BG  0x18E5
#define COLOR_BORDER    TFT_CYAN
#define COLOR_TEXT      TFT_YELLOW
#define COLOR_MUTED     TFT_SILVER
#define COLOR_SNAKE_HEAD TFT_GREEN
#define COLOR_SNAKE_BODY 0x03E0 
#define COLOR_FOOD       TFT_RED

#define DIR_UP    0
#define DIR_RIGHT 1
#define DIR_DOWN  2
#define DIR_LEFT  3

struct Point {
  int x;
  int y;
};

#define MAX_SNAKE_LEN (GRID_W * GRID_H)
Point snake[MAX_SNAKE_LEN];
int snakeLen = 3;
int dir = DIR_RIGHT;
int nextDir = DIR_RIGHT;

Point food;

long score = 0;
long highScore = 0;
int speed = 180; 
unsigned long lastMoveTime = 0;
unsigned long lastInputTime = 0;
bool gameOver = false;

void playSoundEat()     { tone(BUZZER_PIN, 880, 40); delay(45); tone(BUZZER_PIN, 1760, 60); }
void playSoundMove()    { tone(BUZZER_PIN, 300, 10); }
void playSoundGameOver(){ tone(BUZZER_PIN, 200, 200); delay(210); tone(BUZZER_PIN, 130, 400); }

void initGame();
void spawnFood();
void updateSnake();
void renderGameScreen();
void handleInput();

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

  if (millis() - lastMoveTime > speed) {
    lastMoveTime = millis();
    updateSnake();
    renderGameScreen();
  }
}

void initGame() {
  score = 0;
  speed = 180;
  dir = DIR_RIGHT;
  nextDir = DIR_RIGHT;
  snakeLen = 4;
  gameOver = false;

  int startX = GRID_W / 2;
  int startY = GRID_H / 2;
  for (int i = 0; i < snakeLen; i++) {
    snake[i].x = startX - i;
    snake[i].y = startY;
  }

  spawnFood();
  renderGameScreen();
}

void spawnFood() {
  bool valid = false;
  while (!valid) {
    food.x = random(0, GRID_W);
    food.y = random(0, GRID_H);

    valid = true;
    for (int i = 0; i < snakeLen; i++) {
      if (snake[i].x == food.x && snake[i].y == food.y) {
        valid = false;
        break;
      }
    }
  }
}

void updateSnake() {
  dir = nextDir;

  Point newHead = snake[0];
  if (dir == DIR_UP)    newHead.y--;
  if (dir == DIR_DOWN)  newHead.y++;
  if (dir == DIR_LEFT)  newHead.x--;
  if (dir == DIR_RIGHT) newHead.x++;

  if (newHead.x < 0 || newHead.x >= GRID_W || newHead.y < 0 || newHead.y >= GRID_H) {
    gameOver = true;
    playSoundGameOver();
    return;
  }

  for (int i = 0; i < snakeLen; i++) {
    if (snake[i].x == newHead.x && snake[i].y == newHead.y) {
      gameOver = true;
      playSoundGameOver();
      return;
    }
  }

  for (int i = snakeLen; i > 0; i--) {
    snake[i] = snake[i - 1];
  }
  snake[0] = newHead;

  if (newHead.x == food.x && newHead.y == food.y) {
    playSoundEat();
    score += 10;
    if (score > highScore) {
      highScore = score;
    }

    if (snakeLen < MAX_SNAKE_LEN) {
      snakeLen++;
    }

    speed = max(50, 180 - (snakeLen * 2));
    spawnFood();
  }
}

void renderGameScreen() {
  spr.fillSprite(COLOR_BG);

  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(2);
  spr.setCursor(OFFSET_X, 4);
  spr.print("SNAKE");

  spr.fillRoundRect(110, 3, 118, 18, 3, COLOR_PANEL_BG);
  spr.drawRoundRect(110, 3, 118, 18, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(114, 8);
  spr.print("SCORE:");
  spr.setTextColor(COLOR_TEXT);
  spr.print(score);

  spr.fillRoundRect(110, 24, 118, 18, 3, COLOR_PANEL_BG);
  spr.drawRoundRect(110, 24, 118, 18, 3, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(114, 29);
  spr.print("HIGH :");
  spr.setTextColor(TFT_MAGENTA);
  spr.print(highScore);

  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(OFFSET_X, 28);
  spr.print("LEN:");
  spr.setTextColor(TFT_GREEN);
  spr.print(snakeLen);

  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(OFFSET_X + 55, 28);
  spr.print("SPD:");
  spr.setTextColor(TFT_YELLOW);
  spr.print(200 - speed);

  spr.drawFastHLine(0, 44, 240, COLOR_BORDER);

  int fieldW = GRID_W * BLOCK_SIZE; 
  int fieldH = GRID_H * BLOCK_SIZE; 
  spr.drawRoundRect(OFFSET_X - 2, OFFSET_Y - 2, fieldW + 4, fieldH + 4, 3, COLOR_BORDER);

  for (int y = 0; y < GRID_H; y++) {
    for (int x = 0; x < GRID_W; x++) {
      int gx = OFFSET_X + (x * BLOCK_SIZE) + (BLOCK_SIZE / 2);
      int gy = OFFSET_Y + (y * BLOCK_SIZE) + (BLOCK_SIZE / 2);
      spr.drawPixel(gx, gy, 0x18C3);
    }
  }

  int foodPx = OFFSET_X + (food.x * BLOCK_SIZE);
  int foodPy = OFFSET_Y + (food.y * BLOCK_SIZE);
  spr.fillRoundRect(foodPx + 1, foodPy + 1, BLOCK_SIZE - 2, BLOCK_SIZE - 2, 3, COLOR_FOOD);

  for (int i = 0; i < snakeLen; i++) {
    int px = OFFSET_X + (snake[i].x * BLOCK_SIZE);
    int py = OFFSET_Y + (snake[i].y * BLOCK_SIZE);

    if (i == 0) {
      spr.fillRoundRect(px, py, BLOCK_SIZE, BLOCK_SIZE, 2, COLOR_SNAKE_HEAD);
      spr.drawRoundRect(px, py, BLOCK_SIZE, BLOCK_SIZE, 2, TFT_WHITE);
    } else {
      spr.fillRect(px + 1, py + 1, BLOCK_SIZE - 2, BLOCK_SIZE - 2, COLOR_SNAKE_BODY);
    }
  }

  if (gameOver) {
    spr.fillRoundRect(OFFSET_X + 38, OFFSET_Y + 95, 140, 70, 6, TFT_BLACK);
    spr.drawRoundRect(OFFSET_X + 38, OFFSET_Y + 95, 140, 70, 6, TFT_RED);
    
    spr.setTextColor(TFT_RED);
    spr.setTextSize(2);
    spr.setCursor(OFFSET_X + 48, OFFSET_Y + 108);
    spr.print("GAME OVER");

    spr.setTextColor(TFT_WHITE);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 48, OFFSET_Y + 138);
    spr.print("Click to Retry");
  }

  spr.pushSprite(0, 0);
}

void handleInput() {
  if (millis() - lastInputTime < 60) return;

  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);

  if (xVal < 1000 && dir != DIR_RIGHT) {
    nextDir = DIR_LEFT;
    playSoundMove();
    lastInputTime = millis();
  } 
  else if (xVal > 3000 && dir != DIR_LEFT) {
    nextDir = DIR_RIGHT;
    playSoundMove();
    lastInputTime = millis();
  }

  if (yVal < 1000 && dir != DIR_DOWN) {
    nextDir = DIR_UP;
    playSoundMove();
    lastInputTime = millis();
  } 
  else if (yVal > 3000 && dir != DIR_UP) {
    nextDir = DIR_DOWN;
    playSoundMove();
    lastInputTime = millis();
  }
}