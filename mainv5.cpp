#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <thread>
#include <ctime>
#include <cstdlib>
#include <cerrno>
#include <cstring>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <sys/stat.h>

static const char* PORT = "/dev/cu.usbmodem401301";

// Wartezeiten nach dem Öffnen des Ports, damit der Arduino nach dem Reset vollständig hochfahren kann
static const int ARDUINO_BOOT_MS = 900;
static const int WAIT_AFTER_SEND_MS = 120;
static const int READ_TIMEOUT_TOTAL_MS = 5000;

static std::string timestamp()
{
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    return std::string(buf);
}

// Arduino schickt z.B. "12.34" zurück, wir wollen nur den Wert
static std::string parseAntwort(std::string s)
{
    // trim whitespace
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.erase(s.begin());

    if (s.rfind(">>", 0) == 0) return s.substr(2);
    return s;
}

// liest bis \n kommt oder timeout erreicht wird
static bool readLineSimple(int fd, std::string& outLine, int totalTimeoutMs)
{
    outLine.clear();

    int waited = 0;
    char c = 0;

    while (waited < totalTimeoutMs) {
        ssize_t n = read(fd, &c, 1);

        if (n == 1) {
            if (c == '\r') continue;     // CR ignorieren
            if (c == '\n') return true;  // Zeile fertig
            outLine.push_back(c);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            waited += 10;
        }
    }
    return false;
}

static int openSerial(const char* portName)
{
    int fd = open(portName, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        std::cerr << "Port geht nicht auf: " << portName
                  << " (" << std::strerror(errno) << ")\n";
        return -1;
    }

    termios tty{};
    if (tcgetattr(fd, &tty) != 0) {
        std::cerr << "tcgetattr ging nicht ("
                  << std::strerror(errno) << ")\n";
        close(fd);
        return -1;
    }

    // Baudrate 9600 (Arduino Standard)
    cfsetospeed(&tty, B9600);
    cfsetispeed(&tty, B9600);

    // Serielle Einstellungen für 8N1 (8 Datenbits, kein Parity, 1 Stopbit)
    // Aus Beispielen abgeleitet und angepasst
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | CSTOPB | CRTSCTS);

    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;  // raw mode, kein echo

    
    // VMIN=0 verhindert Blockieren bei leeren Puffern
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 2;  // 0.2s timeout pro read

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        std::cerr << "tcsetattr ging nicht ("
                  << std::strerror(errno) << ")\n";
        close(fd);
        return -1;
    }

    // Microcontroler braucht nach dem Öffnen kurz Zeit (Reset)
    std::this_thread::sleep_for(std::chrono::milliseconds(ARDUINO_BOOT_MS));

    // TODO: manchmal bleibt der Buffer hängen
    // tcflush hilft 
    tcflush(fd, TCIFLUSH);

    std::cout << "Port offen: " << portName << "\n";
    return fd;
}

int main()
{
    // HOME-Verzeichnis holen (z. B. /Users/dominik)
    std::string home = std::getenv("HOME") ? std::getenv("HOME") : "";
    std::string projDir = home + "/Projekte";     // Pfad für Logdatei
    std::string logPath = projDir + "/log.txt";

    // Projektordner anlegen, falls nicht vorhanden
    if (!projDir.empty()) {
        if (mkdir(projDir.c_str(), 0755) != 0) {
            if (errno != EEXIST) {
                std::cerr << "Ordner konnte nicht angelegt werden: "
                          << std::strerror(errno) << "\n";
            }
        }
    }

    // Logdatei öffnen (wird am Ende automatisch geschlossen)
    std::ofstream log(logPath, std::ios::app);
    if (!log) {
        std::cerr << "Log ging nicht auf: " << logPath << "\n";
        return 1;
    }

    log << "Start: " << timestamp() << "\n";

    // Pfade zur Kontrolle anzeigen
    std::cout << "Ordner: " << projDir << "\n";
    std::cout << "Port:   " << PORT << "\n";
    std::cout << "Log:    " << logPath << "\n";

    // seriellen Port öffnen
    int fd = openSerial(PORT);
    bool ok = (fd >= 0);

    if (!ok) {
        std::cout << "Warnung: kein Port offen, schreibe nur ins Log.\n";
        log << "[" << timestamp() << "] WARN: Port nicht offen\n";
    }

    std::string input;
    while (true) {
        std::cout << "\nRechenausdruck (z.B. 12*3) oder 'exit': ";
        if (!std::getline(std::cin, input)) break;
        if (input == "exit") break;
        if (input.empty()) continue;

        // Eingabe mit Timestamp ins Log schreiben
        log << "[" << timestamp() << "] " << input << " -> ";
        log.flush();

        // Wenn Port nicht offen ist nur ins Log schreiben
        if (!ok) {
            std::cout << "(nicht gesendet)\n";
            log << "(nicht gesendet)\n";
            continue;
        }

        // Rechenausdruck an Mikrocontroller senden
        std::string msg = input + "\n";
        if (write(fd, msg.c_str(), msg.size()) < 0) {
            std::cout << "Konnte nicht senden.\n";
            log << "(send fail)\n";
            continue;
        }

        // kurze Wartezeit, damit Arduino antworten kann
        std::this_thread::sleep_for(
            std::chrono::milliseconds(WAIT_AFTER_SEND_MS));

        // Antwort empfangen
        std::string raw;
        if (!readLineSimple(fd, raw, READ_TIMEOUT_TOTAL_MS)) {
            std::cout << "Timeout.\n";
            log << "(timeout)\n";
            continue;
        }

        // Antwort bereinigen und anzeigen
        std::string antwort = parseAntwort(raw);
        std::cout << "Ergebnis: " << antwort << "\n";
        log << antwort << "\n";
    }

    log << "Ende: " << timestamp() << "\n\n";
    log.flush();

    if (fd >= 0) close(fd);

    std::cout << "\nFertig.\n";
    return 0;
}