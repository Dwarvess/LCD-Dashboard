/*
  Steampunk PC Monitor & Dashboard
  Hardware: Arduino Nano/Uno, 16x2 I2C LCD Screen, 1 Push Button
  Features: Python-driven Spotify/Media control, Giant Custom Font Clock, Dual City Weather
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- 1. LEGO BLOCKS (8 Custom Characters for Giant Clock Drawing) ---
byte LT = {0x07, 0x0F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F}; // Left Top
byte UB = {0x1F, 0x1F, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00}; // Upper Bar
byte RT = {0x1C, 0x1E, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F}; // Right Top
byte LL = {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x0F, 0x07}; // Left Lower
byte LB = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x1F}; // Lower Bar
byte LR = {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1E, 0x1C}; // Right Lower
byte MB = {0x1F, 0x1F, 0x1F, 0x00, 0x00, 0x00, 0x1F, 0x1F}; // Middle Bar
byte FB = {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F}; // Full Block

// --- 2. MEDIA ICONS ---
byte playSym  = {0x08, 0x0C, 0x0E, 0x0F, 0x0E, 0x0C, 0x08, 0x00};
byte pauseSym = {0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x00};
byte nextSym  = {0x11, 0x19, 0x1D, 0x1F, 0x1D, 0x19, 0x11, 0x00};
byte prevSym  = {0x11, 0x13, 0x17, 0x1F, 0x17, 0x13, 0x11, 0x00};

// --- PIN AND SYSTEM SETTINGS ---
const int buttonPin = 2; // Mode switch button (Between D2 and GND)
int currentMode = 0;     // 0: Media, 1: Clock, 2: Weather1, 3: Weather2
int scrollPos = 0;
unsigned long lastScroll = 0;
int scrollSpeed = 700;   // Scrolling text speed (Milliseconds)

// Memory Variables
String songInfo = "Waiting...", timeData = "0000", dateStr = "01.01";
String loc1, weather1, temp1, his1;
String loc2, weather2, temp2, his2;
bool isPlaying = false;
int secCounter = 0, minCounter = 0;
unsigned long lastSecondTime = 0;

void setup() {
  Serial.begin(115200); 
  pinMode(buttonPin, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  loadMediaChars(); // Load media icons on boot
}

void loop() {
  // 1. BUTTON MODE SWITCH (With Debounce Protection)
  if (digitalRead(buttonPin) == LOW) {
    currentMode = (currentMode + 1) % 4;
    lcd.clear();
    scrollPos = 0;
    if(currentMode == 0) loadMediaChars();
    else if(currentMode == 1) loadClockChars();
    delay(400); 
  }

  // 2. PARSING INCOMING DATA FROM PYTHON
  if (Serial.available() > 0) {
    String raw = Serial.readStringUntil('\n');
    raw.trim(); // Prevents buffer overflow issues
    
    if (raw.startsWith("M:")) {
      int s1 = raw.indexOf('|');
      String newSong = raw.substring(2, s1);
      // Reset animation and timer when a new song starts
      if(newSong != songInfo) { secCounter=0; minCounter=0; scrollPos=0; songInfo = newSong; } 
      isPlaying = (raw.substring(s1+1).toInt() == 1);
    } 
    else if (raw.startsWith("T:")) {
      int s1 = raw.indexOf('|');
      timeData = raw.substring(2, s1);
      dateStr = raw.substring(s1+1);
    }
    else if (raw.startsWith("W1:")) parseWeather(raw, 1);
    else if (raw.startsWith("W2:")) parseWeather(raw, 2);
  }

  // 3. MEDIA TIME COUNTER
  if (isPlaying && (millis() - lastSecondTime >= 1000)) {
    lastSecondTime = millis();
    secCounter++; 
    if(secCounter >= 60) { secCounter = 0; minCounter++; }
  }

  // 4. SCREEN REFRESH AND SCROLL ANIMATION
  if (millis() - lastScroll > scrollSpeed) {
    lastScroll = millis();
    scrollPos++;
    render();
  }
}

// --- SCREEN RENDERING ENGINE ---
void render() {
  if (currentMode == 0) { 
    // MODE 0: MEDIA PLAYER
    lcd.setCursor(0, 0);
    lcd.print(getScrollPart(" " + songInfo + " ", 16, scrollPos));
    
    lcd.setCursor(1, 1); lcd.write(3); 
    lcd.setCursor(3, 1); lcd.write(isPlaying ? 1 : 0); 
    lcd.setCursor(5, 1); lcd.write(2); 
    
    lcd.setCursor(11, 1);
    if(minCounter < 10) lcd.print("0"); lcd.print(minCounter); lcd.print(":");
    if(secCounter < 10) lcd.print("0"); lcd.print(secCounter);
  } 
  else if (currentMode == 1) { 
    // MODE 1: GIANT CLOCK AND DATE
    drawBigDigit(timeData.substring(0,1).toInt(), 0);
    drawBigDigit(timeData.substring(1,2).toInt(), 3);
    
    lcd.setCursor(6,0); lcd.print("."); lcd.setCursor(6,1); lcd.print(".");
    
    drawBigDigit(timeData.substring(2,3).toInt(), 7);
    drawBigDigit(timeData.substring(3,4).toInt(), 10);
    
    lcd.setCursor(14, 0); lcd.print(dateStr.substring(0,2)); 
    lcd.setCursor(14, 1); lcd.print(dateStr.substring(3,5)); 
  }
  else if (currentMode == 2) drawWeatherView(loc1, weather1, his1, temp1); 
  else if (currentMode == 3) drawWeatherView(loc2, weather2, his2, temp2); 
}

// --- HELPER FUNCTIONS ---

// Generates massive 3x2 digits using lego-style custom characters
void drawBigDigit(int n, int x) {
  switch(n) {
    case 0: lcd.setCursor(x,0); lcd.write((byte)0); lcd.write(1); lcd.write(2); lcd.setCursor(x,1); lcd.write(3); lcd.write(4); lcd.write(5); break;
    case 1: lcd.setCursor(x,0); lcd.write(1); lcd.write(2); lcd.print(" "); lcd.setCursor(x,1); lcd.write(4); lcd.write(7); lcd.write(4); break;
    case 2: lcd.setCursor(x,0); lcd.write(6); lcd.write(6); lcd.write(2); lcd.setCursor(x,1); lcd.write(7); lcd.write(4); lcd.write(4); break;
    case 3: lcd.setCursor(x,0); lcd.write(6); lcd.write(6); lcd.write(2); lcd.setCursor(x,1); lcd.write(4); lcd.write(4); lcd.write(5); break;
    case 4: lcd.setCursor(x,0); lcd.write(3); lcd.write(4); lcd.write(7); lcd.setCursor(x,1); lcd.print(" "); lcd.print(" "); lcd.write(7); break;
    case 5: lcd.setCursor(x,0); lcd.write(7); lcd.write(6); lcd.write(6); lcd.setCursor(x,1); lcd.write(4); lcd.write(4); lcd.write(5); break;
    case 6: lcd.setCursor(x,0); lcd.write((byte)0); lcd.write(6); lcd.write(6); lcd.setCursor(x,1); lcd.write(3); lcd.write(4); lcd.write(5); break;
    case 7: lcd.setCursor(x,0); lcd.write(1); lcd.write(1); lcd.write(2); lcd.setCursor(x,1); lcd.print(" "); lcd.print(" "); lcd.write(7); break;
    case 8: lcd.setCursor(x,0); lcd.write((byte)0); lcd.write(6); lcd.write(2); lcd.setCursor(x,1); lcd.write(3); lcd.write(4); lcd.write(5); break;
    case 9: lcd.setCursor(x,0); lcd.write((byte)0); lcd.write(6); lcd.write(2); lcd.setCursor(x,1); lcd.write(4); lcd.write(4); lcd.write(5); break;
  }
}

// Weather Display (With Degree Symbol)
void drawWeatherView(String loc, String desc, String his, String t) {
  lcd.setCursor(0,0); lcd.print(getScrollPart(loc, 7, scrollPos));
  lcd.setCursor(7,0); lcd.print("|");
  lcd.setCursor(8,0); lcd.print(getScrollPart(desc, 8, scrollPos));
  
  lcd.setCursor(0,1); 
  lcd.print(t); 
  lcd.write(223); // Hardware ° symbol
  lcd.print("C  His:"); 
  lcd.print(his); 
  lcd.write(223); 
  lcd.print("C   "); 
}

// Splits the incoming data packet into variables
void parseWeather(String r, int target) {
  int s1=r.indexOf('|'), s2=r.indexOf('|',s1+1), s3=r.indexOf('|',s2+1), s4=r.indexOf('|',s3+1);
  if(target==1){ loc1=r.substring(3,s1); weather1=r.substring(s1+1,s2); temp1=r.substring(s2+1,s3); his1=r.substring(s4+1); }
  else { loc2=r.substring(3,s1); weather2=r.substring(s1+1,s2); temp2=r.substring(s2+1,s3); his2=r.substring(s4+1); }
}

void loadMediaChars() { 
  lcd.createChar(0, playSym); lcd.createChar(1, pauseSym); 
  lcd.createChar(2, nextSym); lcd.createChar(3, prevSym);
}

void loadClockChars() { 
  lcd.createChar(0, LT); lcd.createChar(1, UB); lcd.createChar(2, RT); 
  lcd.createChar(3, LL); lcd.createChar(4, LB); lcd.createChar(5, LR); 
  lcd.createChar(6, MB); lcd.createChar(7, FB); 
}

// Scrolling window generator for long texts
String getScrollPart(String text, int width, int pos) {
  if (text.length() <= width) { String o=text; while(o.length()<width) o+=" "; return o; }
  String ex = text + "   " + text;
  return ex.substring(pos % (text.length()+3), (pos % (text.length()+3)) + width);
}