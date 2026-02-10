#include <LiquidCrystal.h>
#include <stdlib.h>  // atol()

// LCD (so ist es bei mir verdrahtet: RS=2, E=3, D0..D7 an 4..11)
LiquidCrystal lcd(2, 3, 4, 5, 6, 7, 8, 9, 10, 11);

const byte MAX_LEN = 31;
char eingabe[MAX_LEN + 1];
byte pos = 0;

void rechne(char *text);
void zeigeFehler();

void setup() {
  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Warte auf");
  lcd.setCursor(0, 1);
  lcd.print("Eingabe...");
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();

    // Enter beendet die Eingabe
    if (c == '\n' || c == '\r') {
      eingabe[pos] = '\0';

      if (pos > 0) {
        rechne(eingabe);
      }

      pos = 0;
    } else {
      // einfache Begrenzung, damit nichts überläuft
      if (pos < MAX_LEN) {
        eingabe[pos] = c;
        pos++;
      }
    }
  }
}

void rechne(char *text) {
  // Leerzeichen entfernen (z. B. 12 + 3 )
  char buf[MAX_LEN + 1];
  byte j = 0;

  for (byte i = 0; text[i] != '\0'; i++) {
    if (text[i] != ' ') {
      if (j < MAX_LEN) {
        buf[j] = text[i];
        j++;
      }
    }
  }
  buf[j] = '\0';

  // Operator finden (nur ein Operator)
  int opPos = -1;
  char op = 0;

  for (int i = 0; buf[i] != '\0'; i++) {
    char ch = buf[i];

    if (ch == '+' || ch == '*' || ch == '/') {
      opPos = i;
      op = ch;
      break;
    }

    // Minus am Anfang ist Vorzeichen, sonst Operator
    if (ch == '-' && i > 0) {
      opPos = i;
      op = ch;
      break;
    }
  }

  if (opPos <= 0) {
    zeigeFehler();
    return;
  }

  if (buf[opPos + 1] == '\0') {
    zeigeFehler();
    return;
  }

  // links / rechts trennen
  buf[opPos] = '\0';
  long a = atol(buf);
  long b = atol(buf + opPos + 1);

  if (op == '/' && b == 0) {
    zeigeFehler();
    return;
  }

  long erg = 0;
  if (op == '+') {
    erg = a + b;
  } else if (op == '-') {
    erg = a - b;
  } else if (op == '*') {
    erg = a * b;
  } else if (op == '/') {
    erg = a / b;  // bewusst Ganzzahl-Division
  } else {
    zeigeFehler();
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Erg:");
  lcd.setCursor(0, 1);
  lcd.print(erg);   
  Serial.print(">> ");
  Serial.println(erg);
}

void zeigeFehler() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fehler");
  lcd.setCursor(0, 1);
  lcd.print("z.B. 12+3");

  Serial.println(">> Fehler");
}