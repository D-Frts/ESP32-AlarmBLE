#include <Arduino.h>
#include <FreeRTOS.h>
#include <BLEDevice.h>

#define UUID_ALARM_SERVICE "c1715fe1-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ALARM_CHARACTERISITC "2e67193e-14a3-4fe4-9c84-1cb5a7290987"
#define UUID_BLINK_CHARACTERISITC "9ddcb6d2-b7f8-469b-9e4b-34837c19c8a8"
#define UUID_MOVE_SENSOR_CHARACTERISITC "dfefecb8-b7eb-4c77-bdf9-8622436a710c"
#define UUID_ASSAULT_MODE_CHARACTERISITC "859d39d3-6ddb-49e2-a456-9fde94ae0a5d"
#define UUID_SIREN_CHARACTERISITC "9af81dac-84b2-4d97-b663-8afd583b39af"

#define UUID_ITAG_SERVICE_BUTTON "0000ffe0-0000-1000-8000-00805f9b34fb"
#define UUID_ITAG_CHARACTERISTIC_BUTTON "0000ffe1-0000-1000-8000-00805f9b34fb"

static BLEScan* pScan;
static BLEScanResults pScanResults;
static BLEClient* pClient;
static BLEServer* pServer;
static BLEService* pAlarmService;
static BLECharacteristic* pAlarmCharacteristic,
                        * pBlinkCharacteristic,
                        * pMoveSensorCharacteristic,
                        * pAssaultModeCharacteristic,
                        * pSirenCharacteristic;
static BLEAdvertisedDevice* pRemoteServer;
static BLERemoteService* pRemoteService;
static BLERemoteCharacteristic* pRemoteCharacteristic;
static BLEAdvertising* pAdvertising;


const char* auth_address = "fc:58:fa:b7:71:5f";


TaskHandle_t xClientMode_Handle;
TaskHandle_t xServerMode_Handle;
TaskHandle_t xScanner_Handle;
TaskHandle_t xDeviceFound_Handle;

TaskHandle_t xTask1_Handle;
TaskHandle_t xTask2_Handle;
TaskHandle_t xTask3_Handle;

void vMainTask(void* pvParameters);
void vClientMode(void* pvParameters);
void vServerMode(void* pvParameters);
void vScanner(void* pvParameters);
bool vDeviceFound(void* pvParameters);

void setup() {
  Serial.begin(115200);
  //xTaskCreatePinnedToCore(vMainTask, "vMainTask", 10000, NULL, 2, NULL, 0);
  //xTaskCreatePinnedToCore(vServerMode, "vServerMode", 4096, NULL, 10, NULL, 1);
}

void loop() {
  delayMicroseconds(1000);
}

static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
    /***
    Serial.print("Notify callback for characteristic ");
    Serial.print(pBLERemoteCharacteristic->getUUID().toString().c_str());
    Serial.print(" of data length ");
    Serial.println(length);
    Serial.print("data: ");
    Serial.println((char*)pData);
    */
   Serial.println("iTag button pressed");
}

class ServerModeCallbacks: public BLEServerCallbacks{
  
  void onConnect(BLEServer* pServer) {
    Serial.println("Server Mode: Connected");
    //pAdvertising->stop();
  }

  void onDisconnect(BLEServer* pServer) {
    Serial.println("Server Mode: Disconnected");      
  }
  
};

class ClientModeCallbacks: public BLEClientCallbacks{
  
  void onConnect(BLEClient* pclient) {
    Serial.println("Client Mode: Connected");

  }
  void onDisconnect(BLEClient* pclient) {
    Serial.println("Client Mode: Connected");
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
    /**
    String value = pBlinkCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Blink: %s\n", state);
    */
  }

};

class MoveSensorCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    /**
    String value = pMoveSensorCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Move Sensor: %s\n", state);
    */
  }

};

class AssaultModeCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    /**
    String value = pAssaultModeCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Assault Mode: %s\n", state);
    */
  }

};

class SirenCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){

  }

  void onWrite(BLECharacteristic* pCharacteristic){
    /**
    String value = pSirenCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Siren: %s\n", state);
    */
  }

};


void vMainTask(void *pvParameters){
  xTaskCreate(vServerMode, "vServerMode", 10000, NULL, 1, &xServerMode_Handle);
  vTaskDelay(pdMS_TO_TICKS(5));
  //vTaskSuspend(xServerMode_Handle);
  //xTaskCreate(vServerMode, "vServerMode", 10000, NULL, 1, &xClientMode_Handle);
  //vTaskDelay(pdMS_TO_TICKS(5));
  //vTaskSuspend(xClientMode_Handle);
  
}

void vClientMode(void *pvParameters){

  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new ClientModeCallbacks());
  pClient->connect(pRemoteServer);
  Serial.println("Client Mode: ON");
  Serial.printf("Conectado ao: %s  endereço: %s  RSSI: %d\n", pRemoteServer->getName().c_str(),
                                                              pRemoteServer->getAddress().toString().c_str(),
                                                              pRemoteServer->getRSSI());
  pRemoteService = pClient->getService(UUID_ITAG_SERVICE_BUTTON);
  pRemoteCharacteristic = pRemoteService->getCharacteristic(UUID_ITAG_CHARACTERISTIC_BUTTON);

  if(pRemoteService != nullptr){
    if(pRemoteCharacteristic != nullptr){
      if(pRemoteCharacteristic->canNotify())
        pRemoteCharacteristic->registerForNotify(notifyCallback);
        Serial.println("iTag buttun detected");
        vTaskDelete(NULL);
    }else{
      Serial.println("Presence mode only");
      vTaskDelete(NULL);
    }
  }  
}

void vServerMode(void *pvParameters){

  BLEDevice::init("ESP-Server");
  pServer = BLEDevice::createServer();
  pAlarmService = pServer->createService(UUID_ALARM_SERVICE);
  pBlinkCharacteristic = pAlarmService->createCharacteristic(UUID_BLINK_CHARACTERISITC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
  pMoveSensorCharacteristic = pAlarmService->createCharacteristic(UUID_MOVE_SENSOR_CHARACTERISITC,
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

  pAlarmService->start();

  pAdvertising = pServer->getAdvertising();
  pAdvertising->addServiceUUID(UUID_ALARM_SERVICE);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  pAdvertising->setMinPreferred(0x12);  
  pAdvertising->start();
  vTaskDelete(NULL);

}

void vScanner(void* pvParameters){
  pScan->clearResults();
  Serial.println("Escaneando..");
  //pScan = BLEDevice::getScan();
  //pAdvertisedDeviceCallbacks = new AdvertisedDeviceCallbacks();
  //pScan->setAdvertisedDeviceCallbacks(pAdvertisedDeviceCallbacks);
  pScan->setActiveScan(true);
  pScan->start(10, true);
  pScan->stop(); 
  Serial.println("Scan terminado..");
  vTaskDelete(NULL);
}

void vDevicesFound(void* pvParameters){
  
  if(pScan->getResults().getCount() != 0){
    for(int i=0; i<pScan->getResults().getCount(); i++){
      //deviceFound = pScanResults.getDevice(i);
      if(pScan->getResults().getDevice(i).getAddress().toString() == auth_address){
        Serial.println("Device found!");
        pRemoteServer = new BLEAdvertisedDevice(pScan->getResults().getDevice(i));
        vTaskDelete(NULL);
        break;
      }
    }
  }
  Serial.println("Device not found!");
  vTaskDelete(NULL);
}


