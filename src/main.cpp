#include <Arduino.h>
#include <BLEDevice.h>
#include <Preferences.h>
#include <BLEServer.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>

#define UUID_ALARM_SERVICE "c1715fe1-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ALARM_CHARACTERISITC "2e67193e-14a3-4fe4-9c84-1cb5a7290987"
#define UUID_BLINK_CHARACTERISITC "9ddcb6d2-b7f8-469b-9e4b-34837c19c8a8"
#define UUID_MOVE_SENSOR_CHARACTERISITC "dfefecb8-b7eb-4c77-bdf9-8622436a710c"
#define UUID_ASSAULT_MODE_CHARACTERISITC "859d39d3-6ddb-49e2-a456-9fde94ae0a5d"
#define UUID_SIREN_CHARACTERISITC "9af81dac-84b2-4d97-b663-8afd583b39af"

#define UUID_ITAG_SERVICE_BUTTON "0000ffe0-0000-1000-8000-00805f9b34fb"
#define UUID_ITAG_CHARACTERISTIC_BUTTON "0000ffe1-0000-1000-8000-00805f9b34fb"

#define RSSI_MAX_VALUE 100
#define IGNITION_GPIO_PIN 2
#define ACCEL_ID 12345
#define ACCEL_TOLERANCE_MARGIN 5


BLEUUID SERVICE_BUTTON(UUID_ITAG_SERVICE_BUTTON);
BLEUUID CHARACTERISTIC_BUTTON(UUID_MOVE_SENSOR_CHARACTERISITC);

static BLEScan* pScan;
static BLEScanResults* pScanResults;
static BLEClient* pClient;
static BLEServer* pServer;
static BLEService* pAlarmService;
static BLECharacteristic* pAlarmCharacteristic;
static BLECharacteristic* pBlinkCharacteristic;
static BLECharacteristic* pMoveSensorCharacteristic;
static BLECharacteristic* pAssaultModeCharacteristic;
static BLECharacteristic* pSirenCharacteristic;
static BLEAdvertisedDevice* pRemoteServer;
static BLERemoteService* pRemoteService;
static BLERemoteCharacteristic* pRemoteCharacteristic;
static BLEAdvertising* pAdvertising;

Preferences preferences;

Adafruit_ADXL345_Unified accelSensor = Adafruit_ADXL345_Unified(ACCEL_ID);

SemaphoreHandle_t xMutex_semaphore;

TaskHandle_t xServerMode_Handle, 
             xClientMode_Handle,
             xScanner_Handle, 
             xSaveStateGpio_Handle, 
             xSensorReadings_Handle;

//static hw_timer_t* timer = NULL;
//static double t_seconds;
static int16_t rssi;
std::string auth_address;


struct IgnitionDigits
{
  static unsigned int first, second;

}ignDigit;

struct Modes
{
  static boolean alarm,
                blink,
                moveSensor,
                assaultMode,
                siren;
}modes;

struct Gpio
{
 static boolean leftBlink,
                rightBlink,
                siren,
                ignBlock;
}gpio;

struct Accelerometer
{
  static float x_axis,
               y_axis,
               z_axis;

}alarmOn, alarmOff;

static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);
void vServerMode(void* pvParameters);
void vClientMode(void* pvParameters);
void vScannner(void* pvParameters);
void vSaveStateModes(void* pvParameters);
void vSaveStateGpio(void* pvParameters);
void vSaveAccelState(void* pvParameters);
void vSaveIgnDigits(void* pvParameters);
void vSetUpSensor(void);


void vMainTask(void* pvParameters){

  xTaskCreate(vServerMode, "vServerMode", 2048, NULL, 10, &xServerMode_Handle);
  vTaskSuspend(xServerMode_Handle);
  xTaskCreate(vClientMode, "vClientMode", 2048, NULL, 10, &xClientMode_Handle);
  vTaskSuspend(xClientMode_Handle);
  xTaskCreate(vScannner, "vScanner", 2048, NULL, 10, &xScanner_Handle);
  vTaskSuspend(xScanner_Handle);

  while(true){
    

  }
}


void setup() {
  Serial.begin(115200);
  xMutex_semaphore = xSemaphoreCreateMutex();
  if(xMutex_semaphore == NULL){
    Serial.printf("Mutex não criado!\nReiniciando dispositivo..!");
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP.restart();
  }
  SetUpSensor();
}

void loop() {
  // put your main code here, to run repeatedly:
}

static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
    Serial.print("Notify callback for characteristic ");
    Serial.print(pBLERemoteCharacteristic->getUUID().toString().c_str());
    Serial.print(" of data length ");
    Serial.println(length);
    Serial.print("data: ");
    Serial.println((char*)pData);
}
class ServerModeCallbacks: public BLEServerCallbacks{
    void onConnect(BLEServer* pServer) {
      Serial.println("..Connected");
      pAdvertising->stop();
    }

    void onDisconnect(BLEServer* pServer) {
      Serial.println("Disconnected..");      
    }
};
class ClientModeCallbacks: public BLEClientCallbacks{
  void onConnect(BLEClient* pclient) {
  }

  void onDisconnect(BLEClient* pclient) {
    
  }
};
class AlarmCallbacks: public BLECharacteristicCallbacks{
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Alarm: ");
    Serial.println(pAlarmCharacteristic->getValue().c_str());  
  }  

};
class BlinkCallbacks: public BLECharacteristicCallbacks{
  void onRead(BLECharacteristic* pCharacteristic){
    
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    String value = pBlinkCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Blink: %s\n", state);
  }

};
class MoveSensorCallbacks: public BLECharacteristicCallbacks{
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    String value = pMoveSensorCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Move Sensor: %s\n", state);
  }

};
class AssaultModeCallbacks: public BLECharacteristicCallbacks{
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    String value = pAssaultModeCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Assault Mode: %s\n", state);
  }

};
class SirenCallbacks: public BLECharacteristicCallbacks{
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    String value = pSirenCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Siren: %s\n", state);
  }

};

void ServerMode(void* pvParameters){

  BLEDevice::init("ESP32-Server");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerModeCallbacks());
  pAlarmService = pServer->createService(UUID_ALARM_SERVICE);
  pAlarmCharacteristic = pAlarmService->createCharacteristic(UUID_ALARM_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pBlinkCharacteristic = pAlarmService->createCharacteristic(UUID_BLINK_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pMoveSensorCharacteristic = pAlarmService->createCharacteristic(UUID_MOVE_SENSOR_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pAssaultModeCharacteristic = pAlarmService->createCharacteristic(UUID_ASSAULT_MODE_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pSirenCharacteristic = pAlarmService->createCharacteristic(UUID_SIREN_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pAlarmCharacteristic->setCallbacks(new AlarmCallbacks());
  pBlinkCharacteristic->setCallbacks(new BlinkCallbacks());
  pMoveSensorCharacteristic->setCallbacks(new MoveSensorCallbacks());
  pAssaultModeCharacteristic->setCallbacks(new AssaultModeCallbacks());
  pSirenCharacteristic->setCallbacks(new SirenCallbacks());
  /***
  pAlarmCharacteristic->setValue("");
  pBlinkCharacteristic->setValue("");
  pMoveSensorCharacteristic->setValue("");
  pAssaultModeCharacteristic->setValue("");
  pSirenCharacteristic->setValue("");
  */
  pAlarmService->start();

  //pAdvertising = BLEDevice::getAdvertising();
  pAdvertising = pServer->getAdvertising();
  pAdvertising->addServiceUUID(UUID_ALARM_SERVICE);
  pAdvertising->setScanResponse(true);
  //pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  //pAdvertising->setMinPreferred(0x12);  
  pAdvertising->start();
}

void ClientMode(void* pvParameters){

  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new ClientModeCallbacks());
  pClient->connect(pRemoteServer);
  Serial.println("Client Mode: ON");
  Serial.printf("Conectado ao: %s  endereço: %s  RSSI: %d\n", pRemoteServer->getName().c_str(),
                                                            pRemoteServer->getAddress().toString().c_str(),
                                                            pRemoteServer->getRSSI());
  pRemoteService = pClient->getService(SERVICE_BUTTON);
  pRemoteCharacteristic = pRemoteService->getCharacteristic(CHARACTERISTIC_BUTTON);

  if(pRemoteService != nullptr){
    if(pRemoteCharacteristic != nullptr){
      if(pRemoteCharacteristic->canNotify())
        pRemoteCharacteristic->registerForNotify(notifyCallback);
        Serial.println("iTag buttun detected");
    }else{
      Serial.println("Presence mode only");
    }
  }
}

void Scanner(void* pvParameters){
  pScan->clearResults();
  Serial.println("Escaneando..");
  //pScan = BLEDevice::getScan();
  //pAdvertisedDeviceCallbacks = new AdvertisedDeviceCallbacks();
  //pScan->setAdvertisedDeviceCallbacks(pAdvertisedDeviceCallbacks);
  pScan->setActiveScan(true);
  pScan->start(10, true);
  pScan->stop(); 
  Serial.println("Scan terminado..");
}

void vDevicesFound(void* pvParameters){
  
  for(int i=0; i<pScan->getResults().getCount(); i++){
    //deviceFound = pScanResults.getDevice(i);
    if(pScan->getResults().getDevice(i).getAddress().toString() == auth_address){
      Serial.println("Dispositivo autorizado encontrado!");
      pRemoteServer = new BLEAdvertisedDevice(pScan->getResults().getDevice(i));
      break;
    }
    Serial.println("Nenhum dispositivos autorizado encontrado!");
  }
}

void vSaveStateModes(void* pvParameters){
  preferences.begin("modes-state", false);
  preferences.putBool("alarm", modes.alarm);
  preferences.putBool("blink", modes.blink);
  preferences.putBool("MoveSensor", modes.moveSensor);
  preferences.putBool("AssaultMode", modes.assaultMode);
  preferences.putBool("Siren", modes.siren);
  preferences.end();
}

void vSaveStateGpio(void* pvParameters){
  preferences.begin("gpio-state");
  preferences.putBool("leftBlink", gpio.leftBlink);
  preferences.putBool("rigtBlink", gpio.rightBlink);
  preferences.putBool("siren", gpio.siren);
  preferences.putBool("ignBlock", gpio.ignBlock);
  preferences.end();
}

void vSaveAccelState(void* pvParameters){

  preferences.begin("accel-states", false);
  preferences.putFloat("X_axis", alarmOn.x_axis);
  preferences.putFloat("Y_axis", alarmOn.y_axis);
  preferences.putFloat("Z_axis", alarmOn.z_axis);
  preferences.end();

}

void vSaveIgnDigits(void* pvParameters){
  preferences.begin("ign-psw", false);
  preferences.putFloat("first-digit", ignDigit.first);
  preferences.putFloat("second-digit", ignDigit.second);
  preferences.end();
}

void SetUpSensor(void){

  if(!accelSensor.begin())
  {
   
    Serial.println("ADXL345 not detected ... Check your wiring!");
    delay(1000);
    ESP.restart();
  }
  accelSensor.setRange(ADXL345_RANGE_16_G);
  accelSensor.setDataRate(ADXL345_DATARATE_100_HZ);
}

void vSensorReading(void* pvParameters){

  alarmOff.x_axis = accelSensor.getX();
  alarmOff.y_axis = accelSensor.getY();
  alarmOff.z_axis = accelSensor.getZ();

  xSemaphoreTake(xMutex_semaphore, portMAX_DELAY)
  if(!modes.alarm){
    alarmOn.x_axis = alarmOff.x_axis;
    alarmOn.y_axis = alarmOff.y_axis;
    alarmOn.z_axis = alarmOff.z_axis;
  }
  xSemaphoreGive(xMutex_semaphore);
  vTaskDelete(NULL);
}

void vAlarmTrigger(void* pvParameters){
 
  rssi = pRemoteServer->getRSSI();

  float x_diff = abs(alarmOn.x_axis-alarmOff.x_axis);
  float y_diff = abs(alarmOn.y_axis-alarmOff.y_axis);
  float z_diff = abs(alarmOn.z_axis-alarmOff.z_axis);

  if ((modes.alarm && digitalRead(IGNITION_GPIO_PIN)) ||
      (modes.alarm && (x_diff>ACCEL_TOLERANCE_MARGIN || y_diff>ACCEL_TOLERANCE_MARGIN || z_diff>ACCEL_TOLERANCE_MARGIN)) ||
      (digitalRead(IGNITION_GPIO_PIN) && rssi < RSSI_MAX_VALUE)){

      /**
       * Sirene: ON
       * Ignição: OFF
      */
  }
  
}
