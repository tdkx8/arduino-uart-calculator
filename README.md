# arduino-uart-calculator
Microcontroller-based calculator with UART communication between PC and Arduino.
# Arduino UART Rechner

Dieses Projekt ist ein einfacher Rechner, bei dem Rechenausdrücke vom PC über eine serielle Schnittstelle
an einen Mikrocontroller gesendet werden. Der Mikrocontroller berechnet das Ergebnis und sendet es
zurück an den PC. Zusätzlich kann das Ergebnis optional auf einem LCD-Display angezeigt werden.

## Hardware

- Arduino Uno R3 oder kompatibles Mikrocontroller-Board
- USB-Kabel zur Verbindung mit dem PC
- Breadboard und Verbindungskabel

## Optionale Hardware

- LCD1602 Display zur Anzeige des Ergebnisses
- Potentiometer (ca. 10 kΩ) zur Kontrasteinstellung
- Widerstand (z. B. 220 Ω) für die Hintergrundbeleuchtung

Das LCD-Display ist optional und dient ausschließlich zur Anzeige des Ergebnisses.

## Software

- PC-Programm in C++
- Getestet unter macOS
- Kompilierung mit einem Standard-C++-Compiler (z. B. g++ oder clang++)

## Serielle Verbindung

Der verwendete serielle Port ist systemspezifisch und muss im Quellcode angepasst werden:

```cpp
std::string port = "/dev/cu.usbmodem401301";
