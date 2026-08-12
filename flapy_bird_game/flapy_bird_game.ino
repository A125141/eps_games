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
  delay(18); 
}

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