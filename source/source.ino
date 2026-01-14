#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <TinyGPS++.h>

// LCD settings
LiquidCrystal_I2C lcd(0x27, 16, 2);

// GPS settings
SoftwareSerial gpsSerial(2, 3);  // RX, TX
TinyGPSPlus gps;

// time zone setting (hours)
const int TIMEZONE_OFFSET = 3;

// month abbreviations
const char* monthAbbrev[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                               "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// display data buffer (init with spaces)
char line1[16] = "                ";
char line2[16] = "                ";

// adjusting date and time for timezone
void adjustDateTimeForTimezone(int& hour, int& day, int& month, int& year) {
  hour += TIMEZONE_OFFSET;
  if (hour >= 24) {
    hour -= 24;
    day++;

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    // leap year handling
    if (month == 2 && year > 0) {
      bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
      daysInMonth[1] = isLeap ? 29 : 28;
    }

    if (day > daysInMonth[month - 1]) {
      day = 1;
      month++;
      if (month > 12) {
        month = 1;
        year++;
      }
    }
  }

  else if (hour < 0) {
    hour += 24;
    day--;

    if (day < 1) {
      month--;
      if (month < 1) {
        month = 12;
        year--;
      }

      int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

      // leap year handling
      if (month == 2 && year > 0) {
        bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        daysInMonth[1] = isLeap ? 29 : 28;
      }

      day = daysInMonth[month - 1];
    }
  }
}

// check if date is not zero
bool isDateValid(int day, int month) {
  return (day > 0 && day <= 31 && month > 0 && month <= 12);
}

// updating line on LCD by row and text passed
void updateLine(int row, const char* new_text) {
  char* current = (row == 0) ? line1 : line2;

  for (int i = 0; i < 16; i++) {
    char new_char = ' ';
    if (new_text != NULL && i < strlen(new_text)) {
      new_char = new_text[i];
    }

    // updating only if char differ from current
    if (current[i] != new_char) {
      lcd.setCursor(i, row);
      lcd.write(new_char);
      current[i] = new_char;
    }
  }
}

// updating LCD with texts passed
void updateDisplay(const char* text1, const char* text2) {
  if (text1 != NULL) {
    updateLine(0, text1);
  }
  if (text2 != NULL) {
    updateLine(1, text2);
  }
}

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600);
  lcd.init();
  lcd.backlight();
  updateDisplay("GPS NEO-6 clock", "Initializing...");
  delay(2000);
}

void loop() {
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // updating LCD every second
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();

    int currentSatellites = gps.satellites.value();
    int hour = gps.time.hour();
    int minute = gps.time.minute();
    int second = gps.time.second();
    int day = gps.date.day();
    int month = gps.date.month();
    int year = gps.date.year();

    bool hasValidTime = gps.time.isValid();
    bool hasValidDate = gps.date.isValid() && isDateValid(day, month);

    char satellites_line[17] = "";
    char time_line[17] = "";

    if (hasValidTime && hasValidDate) {
      if (gps.satellites.value() == 0) {
        snprintf(satellites_line, sizeof(satellites_line), "Time only: NoFix",
                 currentSatellites);
      } else {
        snprintf(satellites_line, sizeof(satellites_line), "Sats in Fix: %d",
                 currentSatellites);
      }

      adjustDateTimeForTimezone(hour, day, month, year);
      snprintf(time_line, sizeof(time_line), "%02d %s %02d:%02d:%02d", day,
               monthAbbrev[month - 1], hour, minute, second);
    } else {
      strncpy(satellites_line, "No GPS signal", sizeof(satellites_line) - 1);
      satellites_line[sizeof(satellites_line) - 1] = '\0';
    }

    if (hasValidTime && hasValidDate) {
      updateDisplay(satellites_line, time_line);
    } else {
      updateDisplay(satellites_line, NULL);
    }
  }
}