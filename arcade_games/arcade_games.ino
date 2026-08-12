#include <TFT_eSPI.h>
#include <SPI.h>

#define JOY_X     34
#define JOY_Y     35
#define JOY_SW    32
#define BUZZER_PIN 25

TFT_eSPI tft = TFT_eSPI(); 
TFT_eSprite spr = TFT_eSprite(&tft); 

enum AppState {
  STATE_MENU,
  STATE_TETRIS,
  STATE_FLAPPY,
  STATE_BREAKOUT,
  STATE_SPACE_INVADERS,
  STATE_SNAKE
};

AppState currentState = STATE_MENU;
int selectedGame = 0;
const int TOTAL_GAMES = 5;
const char* GAME_NAMES[TOTAL_GAMES] = {
  "TETRIS",
  "FLAPPY BIRD",
  "BREAKOUT",
  "SPACE RAIDERS",
  "SNAKE"
};

unsigned long menuLastInput = 0;
unsigned long buttonPressStart = 0;
bool menuNeedsRedraw = true;

void playSoundSelect() { tone(BUZZER_PIN, 523, 20); }
void playSoundStart()  { tone(BUZZER_PIN, 1046, 80); delay(85); tone(BUZZER_PIN, 1318, 120); }

void checkExitToMenu() {
  if (digitalRead(JOY_SW) == LOW) {
    if (buttonPressStart == 0) {
      buttonPressStart = millis();
    } else if (millis() - buttonPressStart > 1500) { 
      tone(BUZZER_PIN, 440, 100);
      delay(110);
      tone(BUZZER_PIN, 330, 150);
      
      currentState = STATE_MENU;
      menuNeedsRedraw = true;
      buttonPressStart = 0;

      while (digitalRead(JOY_SW) == LOW) {
        delay(10);
      }
      menuLastInput = millis() + 300; 
    }
  } else {
    buttonPressStart = 0;
  }
}

bool handleGameOverState() {
  checkExitToMenu();
  if (currentState == STATE_MENU) return false; 

  if (digitalRead(JOY_SW) == LOW) {

    unsigned long pressTime = millis();
    while (digitalRead(JOY_SW) == LOW) {
      checkExitToMenu();
      if (currentState == STATE_MENU) return false;
      delay(10);
    }

    if (millis() - pressTime < 1500) {
      delay(100);
      return true; 
    }
  }
  return false;
}

void drawMenuScreen();
void handleMenuInput();
void drawGameIcon(int gameIdx, int x, int y, bool isSelected);

void tetris_setup();
void tetris_loop();

void flappy_setup();
void flappy_loop();

void breakout_setup();
void breakout_loop();

void space_setup();
void space_loop();

void snake_setup();
void snake_loop();

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  tft.init();
  tft.setRotation(2); 

  spr.setColorDepth(8);
  spr.createSprite(240, 320);

  randomSeed(analogRead(36));
}

void loop() {
  switch (currentState) {
    case STATE_MENU:
      handleMenuInput();
      if (menuNeedsRedraw) {
        drawMenuScreen();
        menuNeedsRedraw = false;
      }
      delay(20);
      break;

    case STATE_TETRIS:
      checkExitToMenu();
      tetris_loop();
      break;

    case STATE_FLAPPY:
      checkExitToMenu();
      flappy_loop();
      break;

    case STATE_BREAKOUT:
      checkExitToMenu();
      breakout_loop();
      break;

    case STATE_SPACE_INVADERS:
      checkExitToMenu();
      space_loop();
      break;

    case STATE_SNAKE:
      checkExitToMenu();
      snake_loop();
      break;
  }
}

void drawGameIcon(int gameIdx, int x, int y, bool isSelected) {
  uint16_t primaryColor = isSelected ? TFT_BLACK : TFT_YELLOW;

  switch (gameIdx) {
    case 0: 
      spr.fillRect(x + 4, y + 2, 12, 4, isSelected ? TFT_BLACK : TFT_MAGENTA);
      spr.fillRect(x + 8, y + 6, 4, 8, isSelected ? TFT_BLACK : TFT_MAGENTA);
      spr.drawRect(x + 4, y + 2, 12, 4, TFT_WHITE);
      spr.drawRect(x + 8, y + 6, 4, 8, TFT_WHITE);
      break;

    case 1: 
      spr.fillCircle(x + 10, y + 8, 6, isSelected ? TFT_BLACK : TFT_YELLOW);
      spr.fillRect(x + 13, y + 7, 5, 3, isSelected ? TFT_DARKGREY : TFT_ORANGE);
      spr.drawPixel(x + 11, y + 6, isSelected ? TFT_WHITE : TFT_BLACK);
      break;

    case 2: 
      spr.fillRect(x + 3, y + 12, 14, 3, isSelected ? TFT_BLACK : TFT_WHITE);
      spr.fillCircle(x + 10, y + 6, 2, isSelected ? TFT_DARKGREY : TFT_RED);
      break;

    case 3: 
      spr.fillRect(x + 5, y + 4, 10, 6, primaryColor);
      spr.drawPixel(x + 4, y + 3, primaryColor);
      spr.drawPixel(x + 15, y + 3, primaryColor);
      spr.fillRect(x + 4, y + 10, 3, 3, primaryColor);
      spr.fillRect(x + 13, y + 10, 3, 3, primaryColor);
      break;

    case 4: 
      spr.fillRect(x + 3, y + 4, 6, 6, isSelected ? TFT_BLACK : TFT_GREEN);
      spr.fillRect(x + 9, y + 8, 6, 6, isSelected ? TFT_BLACK : 0x03E0);
      spr.fillCircle(x + 15, y + 4, 2, isSelected ? TFT_DARKGREY : TFT_RED);
      break;
  }
}

void drawMenuScreen() {
  spr.fillSprite(0x0842);

  spr.drawRoundRect(8, 6, 224, 78, 8, TFT_CYAN);
  spr.fillRoundRect(10, 8, 220, 74, 6, 0x18E5);
  spr.drawRoundRect(12, 10, 216, 70, 4, TFT_MAGENTA);

  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(0x000F); 
  spr.setTextSize(2);
  spr.drawString("RETRO", 122, 28);
  spr.setTextColor(TFT_CYAN);
  spr.drawString("RETRO", 120, 26);

  spr.setTextSize(3);
  spr.setTextColor(TFT_BLACK); 
  spr.drawString("ARCADE", 123, 56);
  spr.setTextColor(TFT_YELLOW);
  spr.drawString("ARCADE", 120, 53);

  spr.fillCircle(20, 20, 3, TFT_RED);
  spr.fillCircle(220, 20, 3, TFT_GREEN);
  spr.fillCircle(20, 70, 3, TFT_YELLOW);
  spr.fillCircle(220, 70, 3, TFT_CYAN);

  for (int i = 0; i < TOTAL_GAMES; i++) {
    int cardY = 96 + (i * 38);
    
    if (i == selectedGame) {
      spr.fillRoundRect(10, cardY, 220, 33, 5, TFT_CYAN);
      spr.drawRoundRect(10, cardY, 220, 33, 5, TFT_WHITE);
      
      spr.fillTriangle(16, cardY + 10, 16, cardY + 22, 22, cardY + 16, TFT_BLACK);
      
      drawGameIcon(i, 26, cardY + 8, true);
      spr.setTextColor(TFT_BLACK);
      spr.setTextDatum(ML_DATUM);
      spr.setTextSize(1); 
      spr.drawString(GAME_NAMES[i], 55, cardY + 17);

    } else {
      spr.drawRoundRect(10, cardY, 220, 33, 4, 0x31A6);
      spr.fillRoundRect(12, cardY + 2, 216, 29, 3, 0x18E5);
      
      drawGameIcon(i, 20, cardY + 8, false);
      spr.setTextColor(TFT_WHITE);
      spr.setTextDatum(ML_DATUM);
      spr.setTextSize(1);
      spr.drawString(GAME_NAMES[i], 50, cardY + 17);
    }
  }

  spr.drawFastHLine(10, 294, 220, TFT_CYAN);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_SILVER);
  spr.setTextSize(1);
  spr.drawString("HOLD SW: EXIT TO MENU", 120, 308);

  spr.pushSprite(0, 0);
  spr.setTextDatum(TL_DATUM); 
}

void handleMenuInput() {
  if (millis() < menuLastInput) return;

  int yVal = analogRead(JOY_Y);
  bool btnPressed = (digitalRead(JOY_SW) == LOW);

  if (yVal < 1000) { 
    selectedGame--;
    if (selectedGame < 0) selectedGame = TOTAL_GAMES - 1;
    playSoundSelect();
    menuNeedsRedraw = true;
    menuLastInput = millis() + 180;
  } else if (yVal > 3000) { 
    selectedGame++;
    if (selectedGame >= TOTAL_GAMES) selectedGame = 0;
    playSoundSelect();
    menuNeedsRedraw = true;
    menuLastInput = millis() + 180;
  }

  if (btnPressed) {
    playSoundStart();
    
    while (digitalRead(JOY_SW) == LOW) {
      delay(10);
    }
    delay(100);

    switch (selectedGame) {
      case 0:
        currentState = STATE_TETRIS;
        tetris_setup();
        break;
      case 1:
        currentState = STATE_FLAPPY;
        flappy_setup();
        break;
      case 2:
        currentState = STATE_BREAKOUT;
        breakout_setup();
        break;
      case 3:
        currentState = STATE_SPACE_INVADERS;
        space_setup();
        break;
      case 4:
        currentState = STATE_SNAKE;
        snake_setup();
        break;
    }
    menuLastInput = millis() + 180;
  }
}

// ============================================================================
// GAME 1: TETRIS
// ============================================================================
namespace TetrisGame {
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
    COLOR_BG, TFT_CYAN, 0x221F, TFT_ORANGE, TFT_YELLOW, TFT_GREEN, TFT_MAGENTA, TFT_RED      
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
      renderGameScreen();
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

    if (!gameOver) {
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
    bool hitTop = false;
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (currentPiece[r][c] != 0) {
          int gy = pieceY + r;
          int gx = pieceX + c;
          if (gy <= 0) {
            hitTop = true;
          }
          if (gy >= 0 && gy < GRID_H) {
            grid[gy][gx] = currentPiece[r][c];
          }
        }
      }
    }

    if (hitTop) {
      gameOver = true;
      playSoundGameOver();
      renderGameScreen();
      return;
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
      dropInterval = max((long)100, (long)(800 - (level - 1) * 70));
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

  void loop() {
    if (gameOver) {
      if (handleGameOverState()) {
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
}

void tetris_setup() { TetrisGame::initGame(); }
void tetris_loop()  { TetrisGame::loop(); }

// ============================================================================
// GAME 2: FLAPPY BIRD
// ============================================================================
namespace FlappyGame {
  #define COLOR_BG        0x0842 
  #define COLOR_PANEL_BG  0x18E5 
  #define COLOR_BORDER    TFT_CYAN
  #define COLOR_TEXT      TFT_YELLOW
  #define COLOR_MUTED     TFT_SILVER
  #define COLOR_BIRD      TFT_YELLOW
  #define COLOR_PIPE      TFT_GREEN
  #define COLOR_GROUND    0x7BEF

  #define OFFSET_X 10
  #define OFFSET_Y 10
  #define FIELD_W  220  
  #define FIELD_H  225  

  #define DASHBOARD_Y 242

  #define BIRD_X (OFFSET_X + 45)
  float birdY = 120.0;
  float birdVelocity = 0.0;
  const float gravity = 0.35;
  const float flapStrength = -5.2;

  #define PIPE_WIDTH 28
  #define PIPE_GAP   68
  struct Pipe {
    int x;
    int gapY;
    bool scored;
  };

  Pipe obsPipe1, obsPipe2;
  int pipeSpeed = 2;

  long score = 0;
  long highScore = 0;
  unsigned long lastInputTime = 0;
  bool gameOver = false;
  bool btnStatePrev = HIGH;

  void playSoundFlap()    { tone(BUZZER_PIN, 900, 20); }
  void playSoundScore()   { tone(BUZZER_PIN, 1200, 30); delay(35); tone(BUZZER_PIN, 1600, 50); }
  void playSoundGameOver(){ tone(BUZZER_PIN, 200, 200); delay(210); tone(BUZZER_PIN, 130, 400); }

  void initGame();
  void updateGame();
  void renderGameScreen();
  void handleInput();

  void initGame() {
    score = 0;
    birdY = OFFSET_Y + (FIELD_H / 2);
    birdVelocity = 0.0;
    gameOver = false;

    obsPipe1.x = OFFSET_X + FIELD_W + 10;
    obsPipe1.gapY = random(OFFSET_Y + 25, OFFSET_Y + FIELD_H - PIPE_GAP - 25);
    obsPipe1.scored = false;

    obsPipe2.x = obsPipe1.x + (FIELD_W / 2) + (PIPE_WIDTH / 2);
    obsPipe2.gapY = random(OFFSET_Y + 25, OFFSET_Y + FIELD_H - PIPE_GAP - 25);
    obsPipe2.scored = false;

    renderGameScreen();
  }

  void updateGame() {
    birdVelocity += gravity;
    birdY += birdVelocity;

    obsPipe1.x -= pipeSpeed;
    obsPipe2.x -= pipeSpeed;

    if (obsPipe1.x + PIPE_WIDTH < OFFSET_X) {
      obsPipe1.x = OFFSET_X + FIELD_W;
      obsPipe1.gapY = random(OFFSET_Y + 25, OFFSET_Y + FIELD_H - PIPE_GAP - 25);
      obsPipe1.scored = false;
    }

    if (obsPipe2.x + PIPE_WIDTH < OFFSET_X) {
      obsPipe2.x = OFFSET_X + FIELD_W;
      obsPipe2.gapY = random(OFFSET_Y + 25, OFFSET_Y + FIELD_H - PIPE_GAP - 25);
      obsPipe2.scored = false;
    }

    if (!obsPipe1.scored && obsPipe1.x + PIPE_WIDTH < BIRD_X) {
      score++;
      if (score > highScore) highScore = score;
      obsPipe1.scored = true;
      playSoundScore();
    }
    if (!obsPipe2.scored && obsPipe2.x + PIPE_WIDTH < BIRD_X) {
      score++;
      if (score > highScore) highScore = score;
      obsPipe2.scored = true;
      playSoundScore();
    }

    if (birdY - 6 <= OFFSET_Y || birdY + 6 >= OFFSET_Y + FIELD_H - 10) {
      gameOver = true;
      playSoundGameOver();
      return;
    }

    auto checkPipeHit = [](Pipe p) {
      if (BIRD_X + 6 >= p.x && BIRD_X - 6 <= p.x + PIPE_WIDTH) {
        if (birdY - 6 <= p.gapY || birdY + 6 >= p.gapY + PIPE_GAP) {
          return true;
        }
      }
      return false;
    };

    if (checkPipeHit(obsPipe1) || checkPipeHit(obsPipe2)) {
      gameOver = true;
      playSoundGameOver();
    }
  }

  void renderGameScreen() {
    spr.fillSprite(COLOR_BG);

    spr.drawRoundRect(OFFSET_X - 2, OFFSET_Y - 2, FIELD_W + 4, FIELD_H + 4, 4, COLOR_BORDER);

    for (int py = OFFSET_Y + 12; py < OFFSET_Y + FIELD_H - 10; py += 18) {
      for (int px = OFFSET_X + 12; px < OFFSET_X + FIELD_W; px += 18) {
        spr.drawPixel(px, py, 0x18C3);
      }
    }

    spr.fillRect(OFFSET_X, OFFSET_Y + FIELD_H - 10, FIELD_W, 10, COLOR_GROUND);

    auto drawPipe = [](Pipe p) {
      if (p.x + PIPE_WIDTH >= OFFSET_X && p.x <= OFFSET_X + FIELD_W) {
        int visibleX = max(OFFSET_X, p.x);
        int visibleW = min(p.x + PIPE_WIDTH, OFFSET_X + FIELD_W) - visibleX;

        if (visibleW > 0) {
          spr.fillRect(visibleX, OFFSET_Y, visibleW, p.gapY - OFFSET_Y, COLOR_PIPE);
          spr.drawRect(visibleX, OFFSET_Y, visibleW, p.gapY - OFFSET_Y, TFT_BLACK);
          spr.fillRect(visibleX - 1, p.gapY - 6, visibleW + 2, 6, COLOR_PIPE);
          spr.drawRect(visibleX - 1, p.gapY - 6, visibleW + 2, 6, TFT_BLACK);

          int bottomPipeY = p.gapY + PIPE_GAP;
          int bottomPipeH = (OFFSET_Y + FIELD_H - 10) - bottomPipeY;
          spr.fillRect(visibleX, bottomPipeY, visibleW, bottomPipeH, COLOR_PIPE);
          spr.drawRect(visibleX, bottomPipeY, visibleW, bottomPipeH, TFT_BLACK);
          spr.fillRect(visibleX - 1, bottomPipeY, visibleW + 2, 6, COLOR_PIPE);
          spr.drawRect(visibleX - 1, bottomPipeY, visibleW + 2, 6, TFT_BLACK);
        }
      }
    };

    drawPipe(obsPipe1);
    drawPipe(obsPipe2);

    int bx = BIRD_X;
    int by = (int)birdY;
    spr.fillCircle(bx, by, 7, COLOR_BIRD);            
    spr.drawCircle(bx, by, 7, TFT_BLACK);
    spr.fillCircle(bx + 3, by - 2, 2, TFT_WHITE);     
    spr.drawPixel(bx + 4, by - 2, TFT_BLACK);         
    spr.fillTriangle(bx + 5, by, bx + 10, by + 2, bx + 5, by + 4, TFT_ORANGE);
    spr.fillRoundRect(bx - 5, by + 1, 5, 3, 1, TFT_WHITE);

    spr.fillRoundRect(OFFSET_X - 2, DASHBOARD_Y, FIELD_W + 4, 70, 4, COLOR_PANEL_BG);
    spr.drawRoundRect(OFFSET_X - 2, DASHBOARD_Y, FIELD_W + 4, 70, 4, COLOR_BORDER);

    spr.fillRoundRect(OFFSET_X + 6, DASHBOARD_Y + 8, 65, 52, 3, COLOR_BG);
    spr.drawRoundRect(OFFSET_X + 6, DASHBOARD_Y + 8, 65, 52, 3, COLOR_MUTED);
    spr.setTextColor(COLOR_MUTED);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 12, DASHBOARD_Y + 14);
    spr.print("SCORE");
    spr.setTextColor(COLOR_TEXT);
    spr.setTextSize(2);
    spr.setCursor(OFFSET_X + 12, DASHBOARD_Y + 32);
    spr.print(score);

    spr.fillRoundRect(OFFSET_X + 78, DASHBOARD_Y + 8, 65, 52, 3, COLOR_BG);
    spr.drawRoundRect(OFFSET_X + 78, DASHBOARD_Y + 8, 65, 52, 3, COLOR_MUTED);
    spr.setTextColor(COLOR_MUTED);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 84, DASHBOARD_Y + 14);
    spr.print("HIGH");
    spr.setTextColor(TFT_MAGENTA);
    spr.setTextSize(2);
    spr.setCursor(OFFSET_X + 84, DASHBOARD_Y + 32);
    spr.print(highScore);

    spr.fillRoundRect(OFFSET_X + 150, DASHBOARD_Y + 8, 64, 52, 3, COLOR_BG);
    spr.drawRoundRect(OFFSET_X + 150, DASHBOARD_Y + 8, 64, 52, 3, COLOR_MUTED);
    spr.setTextColor(COLOR_BORDER);
    spr.setTextSize(1);
    spr.setCursor(OFFSET_X + 155, DASHBOARD_Y + 14);
    spr.print("ALTITUDE");

    int gaugeMaxW = 52;
    int gaugeX = OFFSET_X + 156;
    int gaugeY = DASHBOARD_Y + 34;

    spr.drawRect(gaugeX, gaugeY, gaugeMaxW, 12, COLOR_MUTED);

    int fillW = map((int)birdY, OFFSET_Y + FIELD_H, OFFSET_Y, 0, gaugeMaxW - 2);
    fillW = constrain(fillW, 0, gaugeMaxW - 2);

    spr.fillRect(gaugeX + 1, gaugeY + 1, fillW, 10, TFT_GREEN);

    if (gameOver) {
      spr.fillRoundRect(OFFSET_X + 40, OFFSET_Y + 75, 140, 65, 6, TFT_BLACK);
      spr.drawRoundRect(OFFSET_X + 40, OFFSET_Y + 75, 140, 65, 6, TFT_RED);
      
      spr.setTextColor(TFT_RED);
      spr.setTextSize(2);
      spr.setCursor(OFFSET_X + 48, OFFSET_Y + 87);
      spr.print("GAME OVER");

      spr.setTextColor(TFT_WHITE);
      spr.setTextSize(1);
      spr.setCursor(OFFSET_X + 52, OFFSET_Y + 115);
      spr.print("Click to Retry");
    }

    spr.pushSprite(0, 0);
  }

  void handleInput() {
    bool btnCurrent = (digitalRead(JOY_SW) == LOW);
    int yVal = analogRead(JOY_Y);

    if ((btnCurrent && !btnStatePrev) || (yVal < 1000 && millis() - lastInputTime > 120)) {
      birdVelocity = flapStrength;
      playSoundFlap();
      lastInputTime = millis();
    }

    btnStatePrev = btnCurrent;
  }

  void loop() {
    if (gameOver) {
      if (handleGameOverState()) {
        initGame();
      }
      return;
    }

    handleInput();
    updateGame();
    renderGameScreen();
    delay(18); 
  }
}

void flappy_setup() { FlappyGame::initGame(); }
void flappy_loop()  { FlappyGame::loop(); }

// ============================================================================
// GAME 3: BREAKOUT ARCADE
// ============================================================================
namespace BreakoutGame {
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

  void loop() {
    if (gameOver) {
      if (handleGameOverState()) {
        initGame();
      }
      return;
    }

    handleInput();
    updateGame();
    renderGameScreen();
    delay(16); 
  }
}

void breakout_setup() { BreakoutGame::initGame(); }
void breakout_loop()  { BreakoutGame::loop(); }

// ============================================================================
// GAME 4: SPACE RAIDERS
// ============================================================================
namespace SpaceGame {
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

    for (int i = 0; i < NUM_STARS; i++) {
      stars[i].x = random(FIELD_X, FIELD_X + FIELD_W);
      stars[i].y = random(FIELD_Y, FIELD_Y + FIELD_H);
      stars[i].speed = random(1, 3);
    }

    for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;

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

  void loop() {
    if (gameOver) {
      if (handleGameOverState()) {
        initGame();
      }
      return;
    }

    handleInput();
    updateGame();
    renderGameScreen();
    delay(16); 
  }
}

void space_setup() { SpaceGame::initGame(); }
void space_loop()  { SpaceGame::loop(); }

// ============================================================================
// GAME 5: SNAKE
// ============================================================================
namespace SnakeGame {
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
      renderGameScreen();
      return;
    }

    for (int i = 0; i < snakeLen; i++) {
      if (snake[i].x == newHead.x && snake[i].y == newHead.y) {
        gameOver = true;
        playSoundGameOver();
        renderGameScreen();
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

  void loop() {
    if (gameOver) {
      if (handleGameOverState()) {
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
}

void snake_setup() { SnakeGame::initGame(); }
void snake_loop()  { SnakeGame::loop(); }