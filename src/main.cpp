#include <Arduino.h>
#include <BLEDevice.h>
#include <BLE2902.h>

#define UUID_ALARM_SYSTEM_SERVICE "c1715fe0-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_GENERAL_STATE_CHARACTERISTIC "c1715fe1-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ADXL345_STATE_CHARACTERISTIC "c1715fe2-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC "c1715fe3-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_BLINK_STATE_CHARACTERISTIC "c1715fe4-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_SIREN_STATE_CHARACTERISTIC "c1715fe5-c403-4b5f-aa02-63358a2a8a3d"

// #define UUID_IGNITION_PASSWORD_SERVICE "dfefecb0-b7eb-4c77-bdf9-8622436a710c"
// #define UUID_FIRST_DIGIT_CHARACTERISTIC "dfefecb1-b7eb-4c77-bdf9-8622436a710c"
// #define UUID_SECOND_DIGIT_CHARACTERISTIC "dfefecb2-b7eb-4c77-bdf9-8622436a710c"

#define UUID_AUTH_DEVICES_SERVICE "9ddcb6d0-b7f8-469b-9e4b-34837c19c8a8"
#define UUID_DEVICE_ID_CHARACTERISTIC "9ddcb6d1-b7f8-469b-9e4b-34837c19c8a8"
#define UUID_ADD_REMOVE_DEVICE_CHARACTERISTIC "9ddcb6d2-b7f8-469b-9e4b-34837c19c8a8"
//para implementação em versão futura
// #define UUID_ITAG_BUTTON_SERVICE "0000ffe0-0000-1000-8000-00805f9b34fb"
// #define UUID_ITAG_BUTTON_CHARACTERISTIC "0000ffe1-0000-1000-8000-00805f9b34fb"



static BLEServer* pServer;
static BLEAdvertising* pAdvertising;
static BLEService* pAlarmSystemService,
                 * pIgnitionPswdService,
                 * pAuthDevicesService;
static BLECharacteristic* pGeneralStateCharacteristic,
                        * pADXL345StateCharacteristic,
                        * pAssaultDetectorStateCharacteristic,
                        * pBlinkCharacteristic,
                        * pSirenCharacteristic,
                        * pFirstDigitCharacteristic,
                        * pSecondDigitCharacteristic,
                        * pDeviceIDCharacteristic,
                        * pAddRemoveDeviceCharacteristic;
//Libs para tratar dispositivo remoto, para implementar em versão futura
//static BLEClient* pClient;
// static BLEScan* pScan;
// static BLEScanResults pScanResults;
// static BLEAdvertisedDevice* pRemoteServer;
// static BLERemoteService* pRemoteService;
// static BLERemoteCharacteristic* pRemoteCharacteristic;


// endereço do iTag
//const char* auth_address = "fc:58:fa:b7:71:5f";

TaskHandle_t xServerMode_Handle;
//TaskHandle_t xClientMode_Handle;
//TaskHandle_t xScanner_Handle;
//TaskHandle_t xDeviceFound_Handle;

void vMainTask(void* pvParameters);
//void vClientMode(void* pvParameters);
void vServerMode(void* pvParameters);
//void vScanner(void* pvParameters);
//void vDeviceFound(void* pvParameters);

void setup() {
  Serial.begin(115200);
  //xTaskCreatePinnedToCore(vMainTask, "vMainTask", 10000, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(vServerMode, "vServerMode", 4096, NULL, 10, NULL, 1);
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
  
  void onConnect(BLEServer* pserver) {
    Serial.println("Server Mode: Connected");
    //esp_ble_gap_stop_advertising();
    //pAdvertising->stop();
    //Serial.println("Advertising stopped");

  }

  void onDisconnect(BLEServer* pserver) {
    Serial.println("Server Mode: Disconnected");
    //Serial.println("Advertising started");    
  }  
};
/**
class ClientModeCallbacks: public BLEClientCallbacks{
  
  void onConnect(BLEClient* pclient) {
    Serial.println("Client Mode: Connected");

  }
  void onDisconnect(BLEClient* pclient) {
    Serial.println("Client Mode: Disconnected");
  }
};
**/
class GeneralCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("General STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("General STATE: ");
    Serial.println(pGeneralStateCharacteristic->getValue().c_str());  
  }  

};

class ADXL345Callbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("ADXL345 STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("ADXL345 STATE: ");
    Serial.println(pADXL345StateCharacteristic->getValue().c_str());  
  }
};

class AssaultDetectorCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Assault Detector STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    Serial.print("Assault Detector STATE: ");
    Serial.println(pAssaultDetectorStateCharacteristic->getValue().c_str());  


    /**
    String value = pMoveSensorCharacteristic->getValue().c_str();
    String state = value.toInt() == 0 ? "Disable" : "Enable";
    Serial.printf("Move Sensor: %s\n", state);
    */
  }

};

class BlinkCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Blink STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Blink STATE: ");
    Serial.println(pBlinkCharacteristic->getValue().c_str());  
  }
};

class SirenCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Siren STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Siren STATE: ");
    Serial.println(pSirenCharacteristic->getValue().c_str()); 
  }

};
/** 
class FirstDigitCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Ignition First Digit Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("First Digit Ignition: ");
    Serial.println(pFirstDigitCharacteristic->getValue().c_str()); 
  }
};

class SecondDigitCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Ignition Second Digit Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Second Digit Ignition: ");
    Serial.println(pSecondDigitCharacteristic->getValue().c_str());
  }

};
**/
class DeviceIDCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Device ID Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Device ID: ");
    Serial.println(pDeviceIDCharacteristic->getValue().c_str());
  }
};

class AddRemoveDeviceCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Device ID Options Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    Serial.print("Add/Remove Device: ");
    Serial.println(pAddRemoveDeviceCharacteristic->getValue().c_str());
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
// Para implementar em versão futura
// void vClientMode(void *pvParameters){

//   pClient = BLEDevice::createClient();
//   pClient->setClientCallbacks(new ClientModeCallbacks());
//   pClient->connect(pRemoteServer);
//   if(pClient->isConnected()){
//     Serial.println("Client Mode: ON");
//     Serial.printf("Connected to: %s  address: %s  RSSI: %d\n", pRemoteServer->getName().c_str(),
//                                                                 pRemoteServer->getAddress().toString().c_str(),
//                                                                 pRemoteServer->getRSSI());
//     pRemoteService = pClient->getService(UUID_ITAG_BUTTON_SERVICE);
//     pRemoteCharacteristic = pRemoteService->getCharacteristic(UUID_ITAG_BUTTON_CHARACTERISTIC);

//     if(pRemoteService != nullptr){
//         if(pRemoteCharacteristic != nullptr){
//         if(pRemoteCharacteristic->canNotify())
//             pRemoteCharacteristic->registerForNotify(notifyCallback);
//             Serial.println("iTag buttun detected");
//             vTaskDelete(NULL);
//         }else{
//         Serial.println("Presence mode only");
//         vTaskDelete(NULL);
//         }
//     }
//   }else{
//       //Serial.println("Client Mode: OFF");
//       Serial.println("Wasn't possible to establish a connection");
//   }  
// }

void vServerMode(void* pvParameters){

    BLEDevice::init("ESP-AlarmBLE");
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerModeCallbacks);

    pAlarmSystemService = pServer->createService(UUID_ALARM_SYSTEM_SERVICE);
    pGeneralStateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_GENERAL_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE|
                                                            BLECharacteristic:: PROPERTY_NOTIFY
                                                            );
    pGeneralStateCharacteristic->addDescriptor(new BLE2902());
    pADXL345StateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_ADXL345_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );

    pAssaultDetectorStateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC,
                                                                BLECharacteristic::PROPERTY_READ |
                                                                BLECharacteristic::PROPERTY_WRITE
                                                                );
    pBlinkCharacteristic = pAlarmSystemService->createCharacteristic(UUID_BLINK_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );
    pSirenCharacteristic = pAlarmSystemService->createCharacteristic(UUID_SIREN_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );

    pGeneralStateCharacteristic->setCallbacks(new GeneralCallbacks());
    pADXL345StateCharacteristic->setCallbacks(new ADXL345Callbacks());
    pAssaultDetectorStateCharacteristic->setCallbacks(new AssaultDetectorCallbacks());
    pBlinkCharacteristic->setCallbacks(new BlinkCallbacks());
    pSirenCharacteristic->setCallbacks(new SirenCallbacks());

// Para implementar posteriormente ou em versão futura
    // pIgnitionPswdService = pServer->createService(UUID_IGNITION_PASSWORD_SERVICE);
    // pFirstDigitCharacteristic = pIgnitionPswdService->createCharacteristic(UUID_FIRST_DIGIT_CHARACTERISTIC,
    //                                                         BLECharacteristic::PROPERTY_READ |
    //                                                         BLECharacteristic::PROPERTY_WRITE
    //                                                         );
    // pSecondDigitCharacteristic = pIgnitionPswdService->createCharacteristic(UUID_SECOND_DIGIT_CHARACTERISTIC,
    //                                                         BLECharacteristic::PROPERTY_READ |
    //                                                         BLECharacteristic::PROPERTY_WRITE
    //                                                         );

    // pFirstDigitCharacteristic->setCallbacks(new FirstDigitCallbacks());
    // pSecondDigitCharacteristic->setCallbacks(new SecondDigitCallbacks());


    // pAuthDevicesService = pServer->createService(UUID_AUTH_DEVICES_SERVICE);
    // pDeviceIDCharacteristic = pAuthDevicesService->createCharacteristic(UUID_DEVICE_ID_CHARACTERISTIC,
    //                                                         BLECharacteristic::PROPERTY_READ |
    //                                                         BLECharacteristic::PROPERTY_WRITE
    //                                                         );
    // pAddRemoveDeviceCharacteristic = pAuthDevicesService->createCharacteristic(UUID_ADD_REMOVE_DEVICE_CHARACTERISTIC,
    //                                                         BLECharacteristic::PROPERTY_READ |
    //                                                         BLECharacteristic::PROPERTY_WRITE
    //                                                         );

    // pDeviceIDCharacteristic->setCallbacks(new DeviceIDCallbacks);
    // pAddRemoveDeviceCharacteristic->setCallbacks(new AddRemoveDeviceCallbacks);

    pAlarmSystemService->start();
    // pIgnitionPswdService->start();
    // pAuthDevicesService->start();

    pAdvertising = pServer->getAdvertising();
    pAdvertising->addServiceUUID(UUID_ALARM_SYSTEM_SERVICE);
    //pAdvertising->addServiceUUID(UUID_IGNITION_PASSWORD_SERVICE);
    //pAdvertising->addServiceUUID(UUID_AUTH_DEVICES_SERVICE);
    pAdvertising->setScanResponse(true);
    //pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
    pAdvertising->setMinPreferred(0x12);  
    pAdvertising->start();
    vTaskDelete(NULL);

}
// Para implementar em versão futura
// void vScanner(void* pvParameters){
//   pScan->clearResults();
//   Serial.println("Scanning..");
//   //pScan = BLEDevice::getScan();
//   //pAdvertisedDeviceCallbacks = new AdvertisedDeviceCallbacks();
//   //pScan->setAdvertisedDeviceCallbacks(pAdvertisedDeviceCallbacks);
//   pScan->setActiveScan(true);
//   pScan->start(10, true);
//   pScan->stop(); 
//   Serial.println("Scan finished..");
//   vTaskDelete(NULL);
// }

// void vDevicesFound(void* pvParameters){
  
//   if(pScan->getResults().getCount() != 0){
//     for(int i=0; i<pScan->getResults().getCount(); i++){
//       //deviceFound = pScanResults.getDevice(i);
//       if(pScan->getResults().getDevice(i).getAddress().toString() == auth_address){
//         Serial.println("Device found!");
//         pRemoteServer = new BLEAdvertisedDevice(pScan->getResults().getDevice(i));
//         vTaskDelete(NULL);
//         break;
//       }
//     }
//   }
//   Serial.println("Device not found!");
//   vTaskDelete(NULL);
// }


