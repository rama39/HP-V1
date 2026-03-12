//================================================================================================
// KEYPAD

#include <Keypad.h>
const byte ROWS = 4, COLS = 3; 
//define the symbols on the buttons of the keypads
char hexaKeys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'-','0','+'}
};
byte rowPins[ROWS] = {42, 32, 34, 38}, colPins[COLS] = {40, 44, 36};
//initialize an instance of class NewKeypad
Keypad teclado = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS); 

//================================================================================================
// DISPLAY OLED

#include <Wire.h>
#include "BMD31M090.h"
#include "Bitmap.h"

#define DISPLAY_WIDTH   128        // BMD31M090 Module display width, in pixels
#define DISPLAY_HEIGHT  64         // BMD31M090 Module display height, in pixels
#define DISPLAY_ADDRESS 0x3C       // See Schematic "I2C Addr SEL" for address setting,

BMD31M090 BMD31(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire); //Please uncomment out this line of code if you use HW Wire on BMduino

int HPMAX = 128, HP = HPMAX;
int modNum = 0, len = 0; uint8_t modStr[4] = "   ", prevMod[5] = "    ";
bool morrendo = 0, morto = 0; int falhas = 0, sucessos = 0;

void drawClear() {
  BMD31.setFont(FontTable_32X64);
  BMD31.drawString(0, 0, (uint8_t *)"    ");
}

void drawHP(void) {
  int frac, col, row;
  if(HPMAX)frac=HP*128/HPMAX;
  else frac=0;
  for (col = 0; col < frac; col++)
    for (row = 0; row < 24; row++) BMD31.drawPixel(col, row, pixelColor_WHITE);
  for (; col < 128; col++) 
    for (row = 0; row < 24; row++) BMD31.drawPixel(col, row, pixelColor_BLACK);
  BMD31.display();
  
  BMD31.setFont(FontTable_16X32); 
  BMD31.drawNum(0, displayROW2, HP, 3);
  BMD31.drawChar(56, displayROW2, '/');
  BMD31.drawNum(80, displayROW2, HPMAX, 3);
}

void draw(void) {
  drawHP();
  // draw dano tomado
  BMD31.setFont(FontTable_8X16);
  BMD31.drawString(8, displayROW6, prevMod);
  BMD31.drawString(100, displayROW6, modStr);
}

//================================================================================================
// LEDS

#define VERDE_1 11
#define VERDE_2 12
#define VERDE_3 13
#define AMARELO 9
#define VERMELHO_1 8
#define VERMELHO_2 7
#define VERMELHO_3 6

void computeLeds() {
  digitalWrite(AMARELO, (morrendo)?HIGH:LOW);
  digitalWrite(VERMELHO_1, (falhas>0)?HIGH:LOW);
  digitalWrite(VERMELHO_2, (falhas>1)?HIGH:LOW);
  digitalWrite(VERMELHO_3, (falhas>2)?HIGH:LOW);
  digitalWrite(VERDE_1, (sucessos>0)?HIGH:LOW);
  digitalWrite(VERDE_2, (sucessos>1)?HIGH:LOW);
  digitalWrite(VERDE_3, (sucessos>2)?HIGH:LOW);
}

//================================================================================================

#include <EEPROM.h>
//addresses in EEPROM of HP and HPMAX
#define SAVEDADDR 0 //is saved?
#define morrendoADDR 1
#define sucessosADDR 2
#define falhasADDR 3
#define HPADDR 4
#define HPMAXADDR 8
#define mortoADDR 12

void writeInt(int addr, int val) {
  EEPROM.write(addr,   (val    )&255);
  EEPROM.write(addr+1, (val>> 8)&255);
  EEPROM.write(addr+2, (val>>16)&255);
  EEPROM.write(addr+3, (val>>24)&255);
}
int readInt(int addr) {
  int val = 0;
  val += EEPROM.read(addr  )    ;
  val += EEPROM.read(addr+1)<< 8; 
  val += EEPROM.read(addr+2)<<16; 
  val += EEPROM.read(addr+3)<<24;
  return val;
}

void saveFlags() {
  EEPROM.write(morrendoADDR, morrendo); EEPROM.write(mortoADDR, morto);
  EEPROM.write(sucessosADDR, sucessos); EEPROM.write(falhasADDR, falhas);
}
void loadFlags() {
  morrendo = EEPROM.read(morrendoADDR); morto = EEPROM.read(mortoADDR);
  sucessos = EEPROM.read(sucessosADDR); falhas = EEPROM.read(falhasADDR);
}

//================================================================================================
// UTILITIES

//update HPMAX
#define UPDATEMAX 5

// numero de milisegundos para desligar tela
const int tempo_tela = 10000;
unsigned long timer_tela = 0;
bool off_tela = 0;

// Atualiza leds, printa ultima atualização, reseta entrada
void confirma(char modCha) {
  prevMod[0]=modCha;
  prevMod[1]=modStr[0];
  prevMod[2]=modStr[1];
  prevMod[3]=modStr[2];
  len=0, modNum=0, modStr[0]=modStr[1]=modStr[2]=' '; 
}

//================================================================================================

void setup(){
  pinMode(VERMELHO_1, OUTPUT);
  pinMode(VERMELHO_2, OUTPUT);
  pinMode(VERMELHO_3, OUTPUT);
  pinMode(VERDE_1, OUTPUT);
  pinMode(VERDE_2, OUTPUT);
  pinMode(VERDE_3, OUTPUT);
  pinMode(AMARELO, OUTPUT);

  Serial.begin(9600);
  BMD31.begin(DISPLAY_ADDRESS);
  delay(100);

  //EEPROM.write(SAVEDADDR, 0); //reset saved
  if (EEPROM.read(SAVEDADDR)) {
    HP = readInt(HPADDR);
    HPMAX = readInt(HPMAXADDR);
    loadFlags();
    computeLeds();
  }
  else {
    EEPROM.write(SAVEDADDR, 1), writeInt(HPADDR, HP), writeInt(HPMAXADDR, HPMAX);
    EEPROM.write(morrendoADDR, 0), EEPROM.write(mortoADDR, 0);
    EEPROM.write(sucessosADDR, 0), EEPROM.write(falhasADDR, 0);
  }

  drawClear();
  drawHP();
}

void loop(){

  if(((millis()-timer_tela) > tempo_tela) && !off_tela) {
    off_tela = 1;
    drawClear();
    digitalWrite(AMARELO, LOW);
    digitalWrite(VERMELHO_1, LOW);
    digitalWrite(VERMELHO_2, LOW);
    digitalWrite(VERMELHO_3, LOW);
    digitalWrite(VERDE_1, LOW);
    digitalWrite(VERDE_2, LOW);
    digitalWrite(VERDE_3, LOW);
  }

  char b = teclado.getKey();
  if (!b) {
    unsigned long prev = millis();
    while (digitalRead(UPDATEMAX)==1); 
    if ((millis()-prev)>100) b='U';
    while (digitalRead(UPDATEMAX)); 
  }

  if (morto) {
    if (b) {
      computeLeds();
      draw();
      timer_tela = millis();
      off_tela = 0;
      if (b=='U')
        morto=morrendo=falhas=sucessos=modNum=0, saveFlags(), HP=HPMAX, writeInt(HPADDR, HP), modStr[0]=modStr[1]=modStr[2]=' ', confirma(' ');
    }
    return;
  }

  if (b) {
    switch (b) {
      case 'U':
        if (modNum>0) {
          HPMAX=modNum;
          if(HP>HPMAX) HP=HPMAX, writeInt(HPADDR, HP); 
          writeInt(HPMAXADDR, HPMAX);
          confirma('U');
        }
      break;
      case '-': 
        if (morrendo) { // '-' é usado para computar resultado
          if (modNum==1)       falhas+=2;
          else if (modNum<10)  falhas++;
          else if (modNum==20) morrendo=falhas=sucessos=0, HP=1, writeInt(HPADDR, HP);
          else                 sucessos++;
          if (falhas >= 3) morrendo=sucessos=0, morto=1;
          if (sucessos >= 3) morrendo=falhas=0;
          confirma((modNum<10)?'-':'+');
        }
        else {
          HP -= modNum; 
          if(HP<=0) {
            if(HP<=-HPMAX) falhas=3, morto=1;
            else morrendo=1; 
            HP=0;
          }
          writeInt(HPADDR, HP);
          confirma('-');
        }
      break;
      case '+': 
        if(modNum>0) {
          HP += modNum; if(HP>HPMAX) HP=HPMAX; 
          morrendo=falhas=sucessos=0;
          writeInt(HPADDR, HP);
          confirma('+');
        }
      break;
      default:
        len++;
        if(len>=4) len=0, modNum=0, modStr[0]=modStr[1]=modStr[2]=' ';
        else modNum*=10, modNum+=(b-'0'), modStr[0]=modStr[1], modStr[1]=modStr[2], modStr[2]=b;
    }
    
    saveFlags();
    computeLeds();
    draw();
    timer_tela = millis();
    off_tela = 0;

  }
}

//================================================================================================
