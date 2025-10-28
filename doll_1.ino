// ===== pins =====
const int Rled = 9;
const int Gled = 10;
const int Bled = 11;
const int buttonPin = 2;

// ===== hardware polarity =====
const bool COMMON_ANODE = true; // 共陽:true；共陰:false

// ===== mood & timers =====
int mood = 0;
const int neutralMood = 10;     // 0..20 的中性點
int buttonState = 0;
bool buttonpress = 0;           // 記錄是否處於「按下中」

unsigned long touchTimer = 0;   // 最近一次互動時間
unsigned long reduceTimer = 0;  // 上一次遞減時間
const long unTouchInterval = 5000; // >5s 沒互動才開始遞減
const long reduceInterval = 1000;  // 遞減速度：每秒 -1

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);  // 按下讀 LOW
  pinMode(Rled, OUTPUT);
  pinMode(Gled, OUTPUT);
  pinMode(Bled, OUTPUT);
  Serial.begin(9600);

  mood = neutralMood;                // 先從 10 分開始
  touchTimer = millis();
  reduceTimer = millis();
}

// 把 0..255 的 RGB 寫到實體腳位，並處理共陽/共陰
void writeRGB(int r, int g, int b) {
  r = constrain(r, 0, 255);
  g = constrain(g, 0, 255);
  b = constrain(b, 0, 255);

  if (COMMON_ANODE) {
    analogWrite(Rled, 255 - r);
    analogWrite(Gled, 255 - g);
    analogWrite(Bled, 255 - b);
  } else {
    analogWrite(Rled, r);
    analogWrite(Gled, g);
    analogWrite(Bled, b);
  }
}

// 依 mood 顯示顏色（0=紅, 10≈綠, 20=藍）
void showLEDState(int state) {
  int r = 0, g = 0, b = 0;

  if (state <= neutralMood) {
    // 0..10: 紅 -> 綠 線性漸變
    float t = state / float(neutralMood);   // 0..1
    r = int(255 * (1.0 - t));               // 255 -> 0
    g = int(255 * t);                       // 0   -> 255
    b = 0;
  } else {
    // 10..20: 綠 -> 藍 線性漸變
    float t = (state - neutralMood) / float(20 - neutralMood); // 0..1
    r = 0;
    g = int(255 * (1.0 - t));               // 255 -> 0
    b = int(255 * t);                       // 0   -> 255
  }

  writeRGB(r, g, b);
}

void loop() {
  // 顯示目前心情
  showLEDState(mood);

  // 讀按鈕：使用 INPUT_PULLUP，按下=LOW
  buttonState = digitalRead(buttonPin);

  // 剛按下的一瞬間：+1 並列印 up、更新觸碰時間
  if (buttonState == LOW && !buttonpress) {
    mood = mood + 1;
    if (mood > 20) mood = 20;
    Serial.println("up");
    buttonpress = 1;
    touchTimer = millis();   // 很重要：有互動就更新計時
  }

  // 放開的一瞬間：列印 down，允許下次再觸發
  if (buttonState == HIGH && buttonpress) {
    buttonpress = 0;
    Serial.println("down");
  }

  // 超過 5 秒沒互動，就每秒 -1，直到 0
  unsigned long now = millis();
  if (now - touchTimer > unTouchInterval) {
    if (now - reduceTimer > reduceInterval) {
      mood = mood - 1;
      if (mood < 0) mood = 0;
      reduceTimer = now;
    }
  }
}
