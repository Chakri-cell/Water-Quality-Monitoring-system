#define BLYNK_TEMPLATE_ID "TMPL39kucEeHJ"
#define BLYNK_TEMPLATE_NAME "Water quality monitoring"
#define BLYNK_AUTH_TOKEN "yDizE1yOS2_vwhdklcXNqG0TqouaSZZC"

// Comment this out to disable prints and save space
#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <LiquidCrystal_I2C.h>
#include <Firebase_ESP_Client.h>

// Firebase credentials
#define API_KEY "AIzaSyBK04dfpK3gXjWy1PvsGTKIgCtkNeip3eE"
#define DATABASE_URL "https://water-quality-monitor-2e966-default-rtdb.asia-southeast1.firebasedatabase.app/"

// LCD configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Your WiFi credentials.
char ssid[] = "aaabbb";
char pass[] = "asdfghjkl";

// Blynk authentication token
char auth[] = BLYNK_AUTH_TOKEN;

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth_firebase;
FirebaseConfig config_firebase;

namespace pin {
    const byte tds_sensor = 34;
}

namespace device {
    float aref = 3.3; // Vref, this is for 3.3v compatible controller boards, for Arduino use 5.0v.
}

namespace sensor {
    float ec = 0;
    unsigned int tds = 0;
    float ecCalibration = 1;
}

void setup() {
    Serial.begin(115200); // Debugging on hardware Serial 0
    Blynk.begin(auth, ssid, pass);

    // Initialize LCD
    lcd.init();  // Changed from lcd.begin() to lcd.init()
    lcd.backlight();
  
    // Display "Tech Trends Shameer"
    lcd.setCursor(3, 0);
    lcd.print("IOT project ");
    lcd.setCursor(3, 1);
    lcd.print("  Chakri    ");
    delay(2000);  // Wait for 3 seconds

    // Clear the LCD and display "Water Quality Monitoring"
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("Water Quality");
    lcd.setCursor(3, 1);
    lcd.print("Monitoring   ");
    lcd.setCursor(12, 0);  // Adjust the position for the heart symbol
    delay(2000);
    lcd.clear();

    // Setup Firebase
    config_firebase.api_key = API_KEY;
    config_firebase.database_url = DATABASE_URL;
    Firebase.begin(&config_firebase, &auth_firebase);
    Firebase.reconnectWiFi(true);

    Serial.println("Connected to Firebase!");
}

void loop() {
    Blynk.run();
    readTdsQuick();
    delay(2000);  // Wait for 2 seconds before the next reading
}

void readTdsQuick() {
    // Read the raw analog value and convert to voltage
    float rawEc = analogRead(pin::tds_sensor) * device::aref / 1024.0;
    
    // Debugging: Print the raw analog value
    Serial.print(F("Raw Analog Value: "));
    Serial.println(rawEc);

    // Adjust this offset based on the sensor's dry reading (without immersion)
    float offset = 0.14; // Set this to the observed raw analog value in air

    // Apply calibration and offset compensation
    sensor::ec = (rawEc * sensor::ecCalibration) - offset;

    // If the EC is below zero after adjustment, set it to zero
    if (sensor::ec < 0) sensor::ec = 0;

    // Convert voltage value to TDS value using a cubic equation with increased multiplier
    sensor::tds = (133.42 * pow(sensor::ec, 3) - 255.86 * sensor::ec * sensor::ec + 857.39 * sensor::ec) * 1.2; // Multiplier adjusted

    // Debugging: Print the TDS and EC values
    Serial.print(F("TDS: "));
    Serial.println(sensor::tds);
    Serial.print(F("EC: "));
    Serial.println(sensor::ec, 2);
    
    // Display on LCD
    lcd.setCursor(0, 0);
    lcd.print("TDS: ");
    lcd.print("    ");
    lcd.setCursor(4, 0);
    lcd.print(sensor::tds);

    lcd.setCursor(0, 1);
    lcd.print("EC: ");
    lcd.print("      ");
    lcd.setCursor(4, 1);
    lcd.print(sensor::ec, 2);

    // Send data to Blynk virtual pins
    Blynk.virtualWrite(V0, sensor::tds);
    Blynk.virtualWrite(V1, sensor::ec);

    // Send TDS and EC data to Firebase
    if (Firebase.RTDB.setInt(&fbdo, "/water_quality/tds_value", sensor::tds)) {
        Serial.println("TDS Value Sent to Firebase: " + String(sensor::tds));
    } else {
        Serial.println("Failed to send TDS data to Firebase: " + fbdo.errorReason());
    }

    if (Firebase.RTDB.setFloat(&fbdo, "/water_quality/ec_value", sensor::ec)) {
        Serial.println("EC Value Sent to Firebase: " + String(sensor::ec));
    } else {
        Serial.println("Failed to send EC data to Firebase: " + fbdo.errorReason());
    }
}
