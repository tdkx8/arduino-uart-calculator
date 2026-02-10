# Arduino UART Rechner

Dieses Projekt ist ein einfacher Rechner, bei dem Rechenausdrücke vom PC über eine serielle
Schnittstelle (UART) an einen Mikrocontroller gesendet werden. Der Mikrocontroller berechnet
das Ergebnis und sendet es zurück an den PC. Optional kann das Ergebnis zusätzlich auf einem
LCD-Display angezeigt werden.

## Hardware

- Arduino Uno R3 oder kompatibles Mikrocontroller-Board
- USB-Kabel zur Verbindung mit dem PC
- Breadboard und Verbindungskabel

## Optionale Hardware

- LCD1602 Display zur Anzeige des Ergebnisses
- Potentiometer (ca. 10 kΩ) zur Kontrasteinstellung
- Widerstand (z. B. 220 Ω) für die Hintergrundbeleuchtung

Das LCD-Display ist optional und dient ausschließlich zur Anzeige des berechneten Ergebnisses.

## Software

- PC-Programm in C++
- Getestet unter macOS
- Kompilierung mit einem Standard-C++-Compiler (z. B. g++ oder clang++)

## Serielle Verbindung

Der verwendete serielle Port ist systemspezifisch und muss im C++-Quellcode angepasst werden.
Beispiel unter macOS:

```cpp
static const char* PORT = "/dev/cu.usbmodem401301";
