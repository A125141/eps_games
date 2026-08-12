#include <TFT_eSPI.h>
#include <SPI.h>

#define JOY_X     34
#define JOY_Y     35
#define JOY_SW    32
#define BUZZER_PIN 25

TFT_eSPI tft = TFT_eSPI(); 
TFT_eSprite spr = TFT_eSprite(&tft); 

#define GRID_W 10
#define GRID_H 20
#define BLOCK_SIZE 14

#define OFFSET_X 10
#define OFFSET_Y 20

#define COLOR_BG        0x0842
#define COLOR_PANEL_BG  0x18E5
#define COLOR_BORDER    TFT_CYAN
#define COLOR_TEXT      TFT_YELLOW
#define COLOR_MUTED     TFT_SILVER

const uint16_t PIECE_COLORS[8] = {
  COLOR_BG,
  TFT_CYAN,   
  0x221F,     
  TFT_ORANGE,  
  TFT_YELLOW, 
  TFT_GREEN,  
  TFT_MAGENTA, 
  TFT_RED      
};

const uint8_t TETROMINOES[7][4][4] = {
  {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, 
  {{2,0,0,0}, {2,2,2,0}, {0,0,0,0}, {0,0,0,0}}, 
  {{0,0,3,0}, {3,3,3,0}, {0,0,0,0}, {0,0,0,0}}, 
  {{0,4,4,0}, {0,4,4,0}, {0,0,0,0}, {0,0,0,0}}, 
  {{0,5,5,0}, {5,5,0,0}, {0,0,0,0}, {0,0,0,0}}, 
  {{0,6,0,0}, {6,6,6,0}, {0,0,0,0}, {0,0,0,0}}, 
  {{7,7,0,0}, {0,7,7,0}, {0,0,0,0}, {0,0,0,0}}  
};

uint8_t grid[GRID_H][GRID_W] = {0};
uint8_t currentPiece[4][4];
int pieceX, pieceY;
int currentType, nextType;

long score = 0;
long highScore = 0;
int linesClearedTotal = 0;
int level = 1;

unsigned long lastDropTime = 0;
unsigned long dropInterval = 800;
unsigned long lastInputTime = 0;
bool buttonPressed = false;
bool gameOver = false;

void playSoundMove()   { tone(BUZZER_PIN, 523, 15); }
void playSoundRotate() { tone(BUZZER_PIN, 784, 25); }
void playSoundDrop()   { tone(BUZZER_PIN, 220, 35); }
void playSoundClear()  { tone(BUZZER_PIN, 659, 60); delay(65); tone(BUZZER_PIN, 880, 100); }
void playSoundGameOver(){ tone(BUZZER_PIN, 200, 200); delay(210); tone(BUZZER_PIN, 130, 400); }

void initGame();
void spawnPiece();
void renderGameScreen();
void drawBlock(int x, int y, uint16_t color);
bool checkCollision(int px, int py, uint8_t piece[4][4]);


void rotatePiece(uint8_t piece[4][4]);
void lockPiece();
void clearLines();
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

  if (millis() - lastDropTime > dropInterval) {
    lastDropTime = millis();
    if (!checkCollision(pieceX, pieceY + 1, currentPiece)) {
      pieceY++;
      renderGameScreen();
    } else {
      lockPiece();
    }
  }
}

void initGame() {
  memset(grid, 0, sizeof(grid));
  score = 0;
  linesClearedTotal = 0;
  level = 1;
  dropInterval = 800;
  gameOver = false;

  nextType = random(0, 7);
  spawnPiece();
  renderGameScreen();
}

void spawnPiece() {
  currentType = nextType;
  nextType = random(0, 7);
  
  memcpy(currentPiece, TETROMINOES[currentType], sizeof(currentPiece));
  pieceX = 3;
  pieceY = 0;

  if (checkCollision(pieceX, pieceY, currentPiece)) {
    gameOver = true;
    playSoundGameOver();
  }
}

void drawBlock(int x, int y, uint16_t color) {
  int px = OFFSET_X + (x * BLOCK_SIZE);
  int py = OFFSET_Y + (y * BLOCK_SIZE);
  
  spr.fillRect(px, py, BLOCK_SIZE, BLOCK_SIZE, color);
  
  if (color != COLOR_BG) {
    spr.drawFastHLine(px, py, BLOCK_SIZE, TFT_WHITE);
    spr.drawFastVLine(px, py, BLOCK_SIZE, TFT_WHITE);
    spr.drawFastHLine(px, py + BLOCK_SIZE - 1, BLOCK_SIZE, TFT_BLACK);
    spr.drawFastVLine(px + BLOCK_SIZE - 1, py, BLOCK_SIZE, TFT_BLACK);
  }
}

void renderGameScreen() {
  spr.fillSprite(COLOR_BG);

  int fieldW = GRID_W * BLOCK_SIZE;
  int fieldH = GRID_H * BLOCK_SIZE;
  spr.drawRoundRect(OFFSET_X - 3, OFFSET_Y - 3, fieldW + 6, fieldH + 6, 4, COLOR_BORDER);

  for (int y = 0; y < GRID_H; y++) {
    for (int x = 0; x < GRID_W; x++) {
      if (grid[y][x] != 0) {
        drawBlock(x, y, PIECE_COLORS[grid[y][x]]);
      } else {
        int gx = OFFSET_X + (x * BLOCK_SIZE) + (BLOCK_SIZE / 2);
        int gy = OFFSET_Y + (y * BLOCK_SIZE) + (BLOCK_SIZE / 2);
        spr.drawPixel(gx, gy, 0x18C3);
      }
    }
  }

  for (int py = 0; py < 4; py++) {
    for (int px = 0; px < 4; px++) {
      if (currentPiece[py][px] != 0) {
        int gx = pieceX + px;
        int gy = pieceY + py;
        if (gy >= 0) {
          drawBlock(gx, gy, PIECE_COLORS[currentPiece[py][px]]);
        }
      }
    }
  }

  int sideX = OFFSET_X + fieldW + 10;

  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(2);
  spr.setCursor(sideX + 2, OFFSET_Y);
  spr.print("TETRIS");

  spr.fillRoundRect(sideX, OFFSET_Y + 22, 72, 38, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(sideX, OFFSET_Y + 22, 72, 38, 4, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(sideX + 5, OFFSET_Y + 26);
  spr.print("SCORE");
  spr.setTextColor(COLOR_TEXT);
  spr.setTextSize(2);
  spr.setCursor(sideX + 5, OFFSET_Y + 41);
  spr.print(score);

  spr.fillRoundRect(sideX, OFFSET_Y + 65, 72, 38, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(sideX, OFFSET_Y + 65, 72, 38, 4, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(sideX + 5, OFFSET_Y + 69);
  spr.print("HIGH");
  spr.setTextColor(TFT_MAGENTA);
  spr.setTextSize(2);
  spr.setCursor(sideX + 5, OFFSET_Y + 84);
  spr.print(highScore);

  spr.fillRoundRect(sideX, OFFSET_Y + 108, 72, 38, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(sideX, OFFSET_Y + 108, 72, 38, 4, COLOR_MUTED);
  spr.setTextColor(COLOR_MUTED);
  spr.setTextSize(1);
  spr.setCursor(sideX + 5, OFFSET_Y + 112);
  spr.print("LEVEL");
  spr.setTextColor(TFT_GREEN);
  spr.setTextSize(2);
  spr.setCursor(sideX + 5, OFFSET_Y + 127);
  spr.print(level);

  spr.fillRoundRect(sideX, OFFSET_Y + 151, 72, 60, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(sideX, OFFSET_Y + 151, 72, 60, 4, COLOR_BORDER);
  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(1);
  spr.setCursor(sideX + 5, OFFSET_Y + 155);
  spr.print("NEXT");

  for (int py = 0; py < 4; py++) {
    for (int px = 0; px < 4; px++) {
      if (TETROMINOES[nextType][py][px] != 0) {
        int nx = sideX + 12 + (px * 10);
        int ny = OFFSET_Y + 168 + (py * 10);
        spr.fillRect(nx, ny, 9, 9, PIECE_COLORS[nextType + 1]);
        spr.drawRect(nx, ny, 9, 9, TFT_BLACK);
      }
    }
  }

  spr.fillRoundRect(sideX, OFFSET_Y + 216, 72, 62, 4, COLOR_PANEL_BG);
  spr.drawRoundRect(sideX, OFFSET_Y + 216, 72, 62, 4, COLOR_MUTED);
  spr.setTextColor(COLOR_BORDER);
  spr.setTextSize(1);
  spr.setCursor(sideX + 5, OFFSET_Y + 221);
  spr.print("CONTROLS");

  spr.setTextColor(COLOR_MUTED);
  spr.setCursor(sideX + 5, OFFSET_Y + 235);
  spr.print("< > Move");
  spr.setCursor(sideX + 5, OFFSET_Y + 247);
  spr.print(" v  Drop");
  spr.setCursor(sideX + 5, OFFSET_Y + 259);
  spr.print("(O) Turn");

  if (gameOver) {
    spr.fillRoundRect(OFFSET_X + 10, OFFSET_Y + 90, 120, 70, 6, TFT_BLACK);
    spr.drawRoundRect(OFFSET_X + 10, OFFSET_Y + 90, 120, 70, 6, TFT_RED);
    
    spr.setTextColor(TFT_RED);
    spr.setTextSize(2);
    spr.setCursor(OFFSET_X + 16, OFFSET_Y + 102);
    spr.print("GAME OVER");

    spr.setTextColor(TFT_WHITE);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 20, OFFSET_Y + 135);
    spr.print("Click to Retry");
  }

  spr.pushSprite(0, 0);
}

bool checkCollision(int px, int py, uint8_t piece[4][4]) {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (piece[r][c] != 0) {
        int targetX = px + c;
        int targetY = py + r;

        if (targetX < 0 || targetX >= GRID_W || targetY >= GRID_H) return true;
        if (targetY >= 0 && grid[targetY][targetX] != 0) return true;
      }
    }
  }
  return false;
}

void rotatePiece(uint8_t piece[4][4]) {
  uint8_t temp[4][4];
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      temp[c][3 - r] = piece[r][c];
    }
  }
  memcpy(piece, temp, sizeof(temp));
}

void lockPiece() {
  playSoundDrop();
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (currentPiece[r][c] != 0) {
        int gy = pieceY + r;
        int gx = pieceX + c;
        if (gy >= 0) {
          grid[gy][gx] = currentPiece[r][c];
        }
      }
    }
  }
  clearLines();
  spawnPiece();
}

void clearLines() {
  int linesCleared = 0;
  for (int y = GRID_H - 1; y >= 0; y--) {
    bool fullLine = true;
    for (int x = 0; x < GRID_W; x++) {
      if (grid[y][x] == 0) {
        fullLine = false;
        break;
      }
    }

    if (fullLine) {
      linesCleared++;
      for (int moveY = y; moveY > 0; moveY--) {
        for (int x = 0; x < GRID_W; x++) {
          grid[moveY][x] = grid[moveY - 1][x];
        }
      }
      for (int x = 0; x < GRID_W; x++) {
        grid[0][x] = 0;
      }
      y++;
    }
  }

  if (linesCleared > 0) {
    playSoundClear();
    linesClearedTotal += linesCleared;
    score += linesCleared * 100 * level;
    
    if (score > highScore) {
      highScore = score;
    }

    level = (linesClearedTotal / 10) + 1;
    dropInterval = max(100, 800 - (level - 1) * 70);
  }
}

void handleInput() {
  if (millis() - lastInputTime < 110) return;

  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);
  bool currentBtn = (digitalRead(JOY_SW) == LOW);

  if (xVal < 1000) {
    if (!checkCollision(pieceX - 1, pieceY, currentPiece)) {
      pieceX--;
      playSoundMove();
      renderGameScreen();
      lastInputTime = millis();
    }
  } else if (xVal > 3000) {
    if (!checkCollision(pieceX + 1, pieceY, currentPiece)) {
      pieceX++;
      playSoundMove();
      renderGameScreen();
      lastInputTime = millis();
    }
  }

  if (yVal > 3000) {
    if (!checkCollision(pieceX, pieceY + 1, currentPiece)) {
      pieceY++;
      score += 1;
      
      if (score > highScore) {
        highScore = score;
      }

      renderGameScreen();
      lastInputTime = millis();
    }
  }

  if (currentBtn && !buttonPressed) {
    uint8_t temp[4][4];
    memcpy(temp, currentPiece, sizeof(temp));
    rotatePiece(temp);
    
    if (!checkCollision(pieceX, pieceY, temp)) {
      memcpy(currentPiece, temp, sizeof(temp));
      playSoundRotate();
      renderGameScreen();
    }
    lastInputTime = millis();
  }
  
  buttonPressed = currentBtn;
}