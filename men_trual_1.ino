#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <ESP32Servo.h>

#include <WiFi.h>
#include <HTTPClient.h>
//#include <ArduinoJson.h>

//africas talking api configurations
const char* apiUrl = "https://api.sandbox.africastalking.com/version1/messaging";
const char* apiKey = "atsk_7ab5eb7344b16d5b8bb583e8eb49d0d2a18e7b91ff86389f0887366b4dea08ac587b9eae";  
const char* username = "sandbox";
const char* recipientNumber = "+254797853542";


// setting up for the wifi connection
const char* ssid = "TECNO SPARK Go 2021";
const char* password = "12345678";

// the server url remember to update the ip adhress of the local machine 
const char* serverName = "http://192.168.43.236/MEN_STRI/server.php";
//   https://iotrixlabs.42web.io/pages/server.php

// seetting up for the servo pins 
#define SERVO_PIN 14
#define SERVO_PIN2 17

// push button pin 

#define EXIT_BUTTON 34

// ir pin 

int irpin =16;

Servo doorServo;
Servo dispenseServo;

//#define RELAY_PIN 14
#define SS_PIN     5
#define RST_PIN    27

// Ultrasonic Sensor Pins
#define TRIG_PIN  2
#define ECHO_PIN  15
// setting up for the second ultrasonic sensor
int trigpin2 = 25;
int echopin2=4;

// setting up for the led pins 

#define GREEN_LED  12
#define RED_LED    13
#define BUZZER     26 // buzzer pin 



MFRC522 mfrc522(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 20, 4);


// setting up for the admin 2 uids 
unsigned long lastLevelCheck = 0;
String adminUIDs[] = {
  "FAEB9132",
  "B7C69431"
};


// setting up the user uids 
String registeredUIDs[] = {
  "DD2F3C07",
  "E9E4D03E",
  "23F84906",
  "13FD3B07",
  "7D5B5507",
  "09925707",
  "72435707",
  "5978AF02",
  "558CD13E",
  "D6193207"
};

// matching them to respective names as place holders 
String userNames[] = {
  "Mary Wanjiku",
  "Faith Akinyi",
  "Sharon Atieno",
  "Mercy Njeri",
  "Grace Chebet",
  "Ann Wambui",
  "Esther Nyambura",
  "Linda Achieng",
  "Joyce Kiptoo",
  "Brenda Mutheu"
};


// rfid setting up continues 
int swipeCount[10] = {0};

const int totalCards = 10;
const int totalAdmins = 2;



// the main function to send an sms
void sendSMS(String message){

  if(WiFi.status()==WL_CONNECTED){

    HTTPClient http;
    http.begin(apiUrl);

    http.addHeader("Content-Type","application/x-www-form-urlencoded");
    http.addHeader("Accept","application/json");
    http.addHeader("apiKey",apiKey);

    String encodedMessage = message;
    encodedMessage.replace(" ","%20");
    encodedMessage.replace("'","%27");
    encodedMessage.replace("&","%26");

    String postData =
    "username="+String(username)+
    "&to="+String(recipientNumber)+
    "&message="+encodedMessage;

    Serial.println("Sending SMS...");

    int httpResponseCode = http.POST(postData);

    if(httpResponseCode > 0){
      String response = http.getString();
      Serial.println("SMS Sent Successfully");
      Serial.println(response);
    }
    else{
      Serial.println("Error Sending SMS: "+String(httpResponseCode));
    }

    http.end();

  }else{
    Serial.println("WiFi not connected");
  }
}



// admin uid checking happens here 
bool checkIfAdmin(String uid) {

  for (int i = 0; i < 2; i++) {
    if (adminUIDs[i] == uid) {
      return true;
    }
  }

  return false;
}
// =========================
// SETUP
// =========================
void setup() {
Serial.begin(115200);
  lcd.begin();
  lcd.backlight();

  // =========================
  // WIFI CONNECTION SCREEN
  // =========================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  // wifi set up happens here 

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    lcd.setCursor(0, 1);
    lcd.print(".");
  }
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected");
  delay(1000);

  
  Serial.println("SYSTEM STARTED");

  // =========================
  // SYSTEM INIT SCREEN
  // =========================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Initializing...");
  lcd.setCursor(0, 1);
  lcd.print("System Setup");



  // I2C
  Wire.begin(21, 22);

  Serial.begin(115200);
  pinMode(irpin, INPUT);
   pinMode(EXIT_BUTTON, INPUT);

  doorServo.attach(SERVO_PIN);
  dispenseServo.attach(SERVO_PIN2);

  doorServo.write(70);
  dispenseServo.write(0);

  // Ultrasonic Sensor Setup
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

   pinMode(trigpin2, OUTPUT);
  pinMode(echopin2, INPUT);
  digitalWrite(trigpin2, LOW);

  // LEDs & Buzzer
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  // =========================
  // RFID INIT SCREEN
  // =========================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting RFID...");
  
  SPI.begin(18, 19, 23, 5);
  mfrc522.PCD_Init();

  lcd.setCursor(0, 1);
  lcd.print("RFID Ready");

  Serial.println("=================================");
  Serial.println("RFID Reader Ready");
  Serial.println("Max Visits Per Card = 3");
  Serial.println("=================================");

  ShowReaderDetails();

  delay(1000);

  // =========================
  // READY STATE
  // =========================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("RFID System Ready");
  lcd.setCursor(0, 1);
  lcd.print("Scan RFID Card");
}
// =========================
// LOOP///////////////////////////////////////////////////////////////////////////
// =========================
void loop() {

// bin check level continously 
if (millis() - lastLevelCheck >= 1000) {

    lastLevelCheck = millis();

    // Bin Level
    float fillLevel = getFillPercentage();

    Serial.print("Fill Level: ");
    Serial.print(fillLevel);
    Serial.println("%");

    // Pad Level
    float padLevel = getPadfilllevel();

    Serial.print("Pad Level: ");
    Serial.print(padLevel);
    Serial.println("%");
}


  // Waiting State
  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);
  //digitalWrite(RELAY_PIN, LOW);

  // check the push button if pressed
checkExitButton();


  // Check for card
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return;
  }

  // Read card
  if (!mfrc522.PICC_ReadCardSerial()) {
    return;
  }

  // Build UID String
  String uid = "";

  for (byte i = 0; i < mfrc522.uid.size; i++) {

    if (mfrc522.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(mfrc522.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();

  Serial.print("UID: ");
  Serial.println(uid);

  ////////////////////////////////////////////////////////////// Admin uid checking 
if (checkIfAdmin(uid)) {

  Serial.println("ADMIN ACCESS - OVERRIDE");

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  doorServo.write(0);   // OPEN DOOR IMMEDIATELY
  delay(6000);  ///////////////////////////////////////////////// delay modified

  doorServo.write(100); // CLOSE

  return; // STOP EVERYTHING HERE
}

  // Find Card //////////////////////////////////////////////////////////////////////////////////////////
  int cardIndex = -1;

  for (int i = 0; i < totalCards; i++) {

    if (uid == registeredUIDs[i]) {
      cardIndex = i;
      break;
    }
  }

  lcd.clear();

  // =========================
  // REGISTERED CARD
  // =========================
  if (cardIndex != -1) {

    if (swipeCount[cardIndex] < 3) {

      swipeCount[cardIndex]++;

      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, HIGH);

      tone(BUZZER, 4000);
      delay(200);
      noTone(BUZZER);

      Serial.println("ACCESS GRANTED");
     
lcd.print("ACCESS GRANTED");

lcd.setCursor(0, 1);
lcd.print(userNames[cardIndex]);

lcd.setCursor(0, 2);
lcd.print("Visit ");
lcd.print(swipeCount[cardIndex]);
lcd.print(" of 3");

lcd.setCursor(0, 3);
lcd.print("Welcome");

      // OPEN DOOR
doorServo.write(0);
delay(6000);   // door open time ////////////////////////////////////////////////open door time modified 

// CLOSE DOOR
doorServo.write(100);
  // door open time

     // DISPENSE
dispenseServo.write(180);

unsigned long startTime = millis();

// Wait for pad to be taken (max 15 sec)
while (digitalRead(irpin) == HIGH) {

  if (millis() - startTime > 20000) {  ////////////////////////////////////////////////////// modified wait time if no user has been detedted to take the pad 
    Serial.println("DISPENSE TIMEOUT");
    break;

    
  }

  delay(10);
}

// Wait for hand to leave
while (digitalRead(irpin) == LOW) {
  delay(3000);///////////////////////////////////////////////////////////even when the hand is still there , give the user some time to remove her hand 
}

dispenseServo.write(0);

      //Serial.println("RELAY WOULD OPEN HERE");
      //digitalWrite(RELAY_PIN, HIGH);   // Open door
      //delay(3000);                     // Door remains unlocked
      //digitalWrite(RELAY_PIN, LOW);    // Lock door again
      Serial.print("Visits Used: ");
      Serial.println(swipeCount[cardIndex]);
 float pad_level = getFillPercentage();   // reuse your ultrasonic
float bin_level = getPadfilllevel();             // temporary (same sensor unless you change later)

sendToServer(userNames[cardIndex], pad_level, bin_level);
      lcd.setCursor(0, 0);

    }
    else {

      digitalWrite(GREEN_LED, LOW);
      digitalWrite(RED_LED, HIGH);

      tone(BUZZER, 500);
      delay(1000);
      noTone(BUZZER);

      Serial.println("LIMIT REACHED");
      //digitalWrite(RELAY_PIN, LOW);

      lcd.setCursor(0, 0);
      lcd.print("LIMIT REACHED");

      lcd.setCursor(0, 1);
      lcd.print("Visits Used 3/3");

      lcd.setCursor(0, 2);
      lcd.print(uid);
    }

  }
  // =========================
  // UNKNOWN CARD
  // =========================
  else {

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);

    tone(BUZZER, 500);
    delay(1000);
    noTone(BUZZER);

    Serial.println("UNKNOWN CARD");
    //digitalWrite(RELAY_PIN, LOW);

    lcd.setCursor(0, 0);
    lcd.print("UNKNOWN CARD");

    lcd.setCursor(0, 1);
    lcd.print("ACCESS DENIED");

    lcd.setCursor(0, 2);
    lcd.print(uid);
  }

  delay(1000);

  // Return to Home Screen
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("RFID System Ready");

  lcd.setCursor(0, 1);
  lcd.print("Scan RFID Card");

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}

// =========================
// RFID READER DETAILS
// =========================
void ShowReaderDetails() {

  byte v = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);

  Serial.print("MFRC522 Version: 0x");
  Serial.println(v, HEX);

  if ((v == 0x00) || (v == 0xFF)) {

    Serial.println("Communication Failure!");

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("RFID Error");

    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
  }
}

float getFillPercentage() {

  long duration;
  float distance;

  // Trigger ultrasonic sensor
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  // Read echo
  duration = pulseIn(ECHO_PIN, HIGH);

  // Calculate distance
  distance = duration * 0.034 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 30) distance = 30;
  if (distance < 1) distance = 1;

  float percentage = ((30 - distance) * 100.0) / 29.0;

  Serial.print("Level: ");
  Serial.print(percentage);
  Serial.println("%");

  // =========================
  // SMS ALERT LOGIC (ADDED)
  // =========================
  static bool smsSent = false;

  if (percentage >= 80 && smsSent == false) {

    Serial.println("BIN FULL ALERT TRIGGERED");

     sendSMS("FemCare Alert: Bin is 80 percent full. Please empty it.");

    smsSent = true;   // prevent spam
  }

  // reset when bin goes down
  if (percentage < 70) {
    smsSent = false;
  }

  return percentage;
}


void sendToServer(String user_name, float pad_level, float bin_level) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return;
  }

  HTTPClient http;

  http.begin(serverName);
  http.addHeader("Content-Type", "application/json");

  String jsonData = "{\"user_name\":\"" + user_name +
                  "\",\"pad_level\":" + String(pad_level, 1) +
                  ",\"bin_level\":" + String(bin_level, 1) +
                  "}";

  int httpResponseCode = http.POST(jsonData);

  Serial.print("HTTP Response: ");
  Serial.println(httpResponseCode);

  String response = http.getString();
  Serial.println(response);

  http.end();
}  /*
void sendToServer(String user_name, float pad_level, float bin_level) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return;
  }

  HTTPClient http;

  http.begin("https://iotrixlabs.42web.io/pages/server.php");
  
  http.addHeader("Content-Type", "application/json");
  http.addHeader("User-Agent", "Mozilla/5.0");
  http.addHeader("Accept", "application/json");

  String jsonData = "{";
  jsonData += "\"user_name\":\"" + user_name + "\",";
  jsonData += "\"pad_level\":" + String(pad_level) + ",";
  jsonData += "\"bin_level\":" + String(bin_level);
  jsonData += "}";

  int httpResponseCode = http.POST(jsonData);

  Serial.print("HTTP Response: ");
  Serial.println(httpResponseCode);

  String response = http.getString();
  Serial.println(response);

  http.end();
}*/
float getPadfilllevel() {

  long duration;
  float distance;

  // Trigger ultrasonic sensor
  digitalWrite(trigpin2, LOW);
  delayMicroseconds(2);

  digitalWrite(trigpin2, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigpin2, LOW);

  // Read echo
  duration = pulseIn(echopin2, HIGH);

  // Calculate distance
  distance = duration * 0.0343 / 2.0;

  Serial.print("Pad Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Limit readings
  if (distance > 26) distance = 26;
  if (distance < 1)  distance = 1;

  // 26 cm = 0%
  // 1 cm  = 100%
  float percentage = ((26.0 - distance) * 100.0) / 25.0;

  Serial.print("Pad Level: ");
  Serial.print(percentage);
  Serial.println("%");

  // =========================
  // LOW PAD ALERT
  // =========================
  static bool smsSent = false;

  if (percentage <= 20 && smsSent == false) {

    Serial.println("LOW PAD STOCK ALERT");

    sendSMS("FemCare Alert: Pad stock is below 20 percent. Please restock.");

    smsSent = true;   // prevent SMS spam
  }

  // Reset alert after restocking
  if (percentage > 30) {
    smsSent = false;
  }

  return percentage;
}

void checkExitButton() {

  if (digitalRead(EXIT_BUTTON) == LOW) {

    Serial.println("EXIT BUTTON PRESSED");

    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("EXIT BUTTON PRESSED");

    lcd.setCursor(0,1);
    lcd.print("Opening Door...");

    lcd.setCursor(0,2);
    lcd.print("Please wait");

    // Open door
    doorServo.write(0);

    delay(5000);

    lcd.setCursor(0,3);
    lcd.print("Closing Door");

    // Close door
    doorServo.write(100);

    delay(500);

    lcd.clear();
  }
}
