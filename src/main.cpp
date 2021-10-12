#include <Arduino.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <BLE2902.h>

#define UUID_ALARM_SYSTEM_SERVICE "c1715fe0-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_GENERAL_STATE_CHARACTERISTIC "c1715fe1-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ADXL345_STATE_CHARACTERISTIC "c1715fe2-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC "c1715fe3-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_BLINK_STATE_CHARACTERISTIC "c1715fe4-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_SIREN_STATE_CHARACTERISTIC "c1715fe5-c403-4b5f-aa02-63358a2a8a3d"

#define UUID_SETTINGS_SERVICE "c0940420-da0b-4614-b657-b7edbf7c63c7"
#define UUID_DEVICE_NAME_CHARACTERISTIC "c0940421-da0b-4614-b657-b7edbf7c63c7"
#define UUID_PASS_KEY_CHARACTERISTIC "c0940422-da0b-4614-b657-b7edbf7c63c7"

// #define UUID_IGNITION_PASSWORD_SERVICE "dfefecb0-b7eb-4c77-bdf9-8622436a710c"
// #define UUID_FIRST_DIGIT_CHARACTERISTIC "dfefecb1-b7eb-4c77-bdf9-8622436a710c"
// #define UUID_SECOND_DIGIT_CHARACTERISTIC "dfefecb2-b7eb-4c77-bdf9-8622436a710c"

// #define UUID_AUTH_DEVICES_SERVICE "9ddcb6d0-b7f8-469b-9e4b-34837c19c8a8"
// #define UUID_DEVICE_ID_CHARACTERISTIC "9ddcb6d1-b7f8-469b-9e4b-34837c19c8a8"
// #define UUID_ADD_REMOVE_DEVICE_CHARACTERISTIC "9ddcb6d2-b7f8-469b-9e4b-34837c19c8a8"
//para implementação em versão futura
// #define UUID_ITAG_BUTTON_SERVICE "0000ffe0-0000-1000-8000-00805f9b34fb"
// #define UUID_ITAG_BUTTON_CHARACTERISTIC "0000ffe1-0000-1000-8000-00805f9b34fb"



static BLEServer* pServer;
static BLEAdvertising* pAdvertising;
static BLEService* pAlarmSystemService,
                    * pSettingsService;
                //  * pIgnitionPswdService,
                //  * pAuthDevicesService;
static BLECharacteristic* pGeneralStateCharacteristic,
                        * pADXL345StateCharacteristic,
                        * pAssaultDetectorStateCharacteristic,
                        * pBlinkCharacteristic,
                        * pSirenCharacteristic,
                        // * pFirstDigitCharacteristic,
                        // * pSecondDigitCharacteristic,
                        //* pDeviceIDCharacteristic,
                        //* pAddRemoveDeviceCharacteristic,
                        * pDeviceNameCharacteristic,
                        * pPassKeyCharacteristic; 

static uint32_t passkey = 123456;
static const char* deviceName = "ESP-AlarmBLE";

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

// esp_ble_io_cap_t iocap = ESP_IO_CAP_IO;
// esp_ble_auth_req_t auth_req = ESP_LE_AUTH_BOND;
// uint8_t key_size = 16;
// uint8_t init_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;
// uint8_t rsp_key = ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK;

void setup() {
  Serial.begin(115200);
  //xTaskCreatePinnedToCore(vMainTask, "vMainTask", 10000, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(vServerMode, "vServerMode", 4096, NULL, 10, NULL, 1);
}

void loop() {
  
}

// static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
//     /***
//     Serial.print("Notify callback for characteristic ");
//     Serial.print(pBLERemoteCharacteristic->getUUID().toString().c_str());
//     Serial.print(" of data length ");
//     Serial.println(length);
//     Serial.print("data: ");
//     Serial.println((char*)pData);
//     */
//    Serial.println("iTag button pressed");
// }

class ServerModeCallbacks: public BLEServerCallbacks{
  
  void onConnect(BLEServer* pserver) {

    if(ESP_GATTS_CONNECT_EVT){
      Serial.println("Connecting..\n");
    }

  }

  void onDisconnect(BLEServer* pserver) {
    Serial.println("\n..Disconnected");
    //pServer->startAdvertising();
    pAdvertising->start();   
  }  
};

class SecurityCallBacks : public BLESecurityCallbacks {

	uint32_t onPassKeyRequest(){
    return 0;
	}
	void onPassKeyNotify(uint32_t pass_key){

        Serial.printf("Input the PassKey number:%d \n", pass_key);
	}

	bool onConfirmPIN(uint32_t pass_key){
      // Serial.printf("The passkey YES/NO number:%d \n", pass_key);
	    // vTaskDelay(5000);
		return true;
	}

	bool onSecurityRequest(){
      Serial.println("SecurityRequest");
		return true;
	}

	void onAuthenticationComplete(esp_ble_auth_cmpl_t cmpl){
      
      if (cmpl.success){
        Serial.println("Authorization granted.\nConnected!");
        pAdvertising->stop();
      }else
        Serial.println("Authorization denied. Try again.\nNot connected!\n");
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
     
    std::string received = pGeneralStateCharacteristic->getValue();
    Serial.print("General STATE configured to: ");
    if(received.at(0)){     //inserir função para gravar valor na memoria
      Serial.println(true);
    }else{ 
      Serial.println(false);
    }
  }  

};

class ADXL345Callbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("ADXL345 STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pADXL345StateCharacteristic->getValue();
    Serial.print("ADXL345 STATE configured to: ");
    if(received.at(0)){    //inserir função para gravar valor na memoria
      Serial.println(true);
    }else{
 
      Serial.println(false);
    }
  }
};

class AssaultDetectorCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Assault Detector STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pAssaultDetectorStateCharacteristic->getValue();
    Serial.print("Assault Detector STATE configured to: ");
    if(received.at(0)){     //inserir função para gravar valor na memoria
      Serial.println(true);
    }else{
      Serial.println(false);
    } 
  }
};

class BlinkCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Blink STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pBlinkCharacteristic->getValue();
    Serial.print("Blinker STATE configured to: ");
    if(received.at(0)){     //inserir função para gravar valor na memoria
      Serial.println(true);
    }else{ 
      Serial.println(false);
    } 
  }
};

class SirenCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.println("Siren STATE Readed");
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pSirenCharacteristic->getValue();
    Serial.print("Siren STATE configured to: ");
    if(received.at(0)){     //inserir função para gravar valor na memoria
      Serial.println(true);
    }else{
      Serial.println(false);
    }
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

// class DeviceIDCallbacks: public BLECharacteristicCallbacks{
  
//   void onRead(BLECharacteristic* pCharacteristic){
//     Serial.println("Device ID Readed");
//   }

//   void onWrite(BLECharacteristic* pCharacteristic){
//     Serial.print("Device ID: ");
//     Serial.println(pDeviceIDCharacteristic->getValue().c_str());
//   }
// };

// class AddRemoveDeviceCallbacks: public BLECharacteristicCallbacks{
  
//   void onRead(BLECharacteristic* pCharacteristic){
//     Serial.println("Device ID Options Readed");
//   }

//   void onWrite(BLECharacteristic* pCharacteristic){
//     Serial.print("Add/Remove Device: ");
//     Serial.println(pAddRemoveDeviceCharacteristic->getValue().c_str());
//   }

// };
**/

class DeviceNameCallbacks: public BLECharacteristicCallbacks{

  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Current Device Name: %s\n", String(deviceName).c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){

        //std::string received = pDeviceNameCharacteristic->getValue().c_str();
        deviceName = pDeviceNameCharacteristic->getValue().c_str();
        Serial.printf("Device Name configured to: %s\n", deviceName);
        esp_ble_gap_set_device_name(deviceName);     
  }
};

class PassKeyCallbacks: public BLECharacteristicCallbacks{

  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Current PassKey: %i\n", passkey);
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    uint32_t new_value = atoi(pPassKeyCharacteristic->getValue().c_str());

    if(new_value > 99999 && new_value < 1000000){
      Serial.print("PassKey configured to: ");
      passkey = new_value; 
      esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &passkey, sizeof(uint32_t));   
      Serial.println(passkey);
    }else{      
      Serial.printf("Value %d not allowed. Only 6 digit values!\n", new_value);
    }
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

    BLEDevice::init(deviceName);
    BLEDevice::setEncryptionLevel(ESP_BLE_SEC_ENCRYPT);
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerModeCallbacks);
    BLEDevice::setSecurityCallbacks(new SecurityCallBacks);

    pAlarmSystemService = pServer->createService(UUID_ALARM_SYSTEM_SERVICE);
    pGeneralStateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_GENERAL_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE |
                                                            BLECharacteristic:: PROPERTY_NOTIFY |
                                                            BLECharacteristic:: PROPERTY_INDICATE
                                                            );
    pGeneralStateCharacteristic->addDescriptor(new BLE2902());
    pADXL345StateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_ADXL345_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE
                                                            );

    pAssaultDetectorStateCharacteristic = pAlarmSystemService->createCharacteristic(UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC,
                                                                BLECharacteristic::PROPERTY_READ |
                                                                BLECharacteristic::PROPERTY_WRITE |
                                                                BLECharacteristic:: PROPERTY_NOTIFY |
                                                                BLECharacteristic:: PROPERTY_INDICATE
                                                                );
    pBlinkCharacteristic = pAlarmSystemService->createCharacteristic(UUID_BLINK_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE |
                                                            BLECharacteristic:: PROPERTY_NOTIFY |
                                                            BLECharacteristic:: PROPERTY_INDICATE
                                                            );
    pSirenCharacteristic = pAlarmSystemService->createCharacteristic(UUID_SIREN_STATE_CHARACTERISTIC,
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE |
                                                            BLECharacteristic:: PROPERTY_NOTIFY |
                                                            BLECharacteristic:: PROPERTY_INDICATE
                                                            );

    pSettingsService = pServer->createService(UUID_SETTINGS_SERVICE);
    pDeviceNameCharacteristic = pSettingsService->createCharacteristic(UUID_DEVICE_NAME_CHARACTERISTIC,    
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE |
                                                            BLECharacteristic:: PROPERTY_NOTIFY |
                                                            BLECharacteristic:: PROPERTY_INDICATE
                                                            );
    pPassKeyCharacteristic = pSettingsService->createCharacteristic(UUID_PASS_KEY_CHARACTERISTIC,    
                                                            BLECharacteristic::PROPERTY_READ |
                                                            BLECharacteristic::PROPERTY_WRITE |
                                                            BLECharacteristic:: PROPERTY_NOTIFY |
                                                            BLECharacteristic:: PROPERTY_INDICATE
                                                            );
    uint32_t pattern_value = 0;
    pGeneralStateCharacteristic->setCallbacks(new GeneralCallbacks);
    pGeneralStateCharacteristic->setValue(pattern_value);
    pADXL345StateCharacteristic->setCallbacks(new ADXL345Callbacks);
    pADXL345StateCharacteristic->setValue(pattern_value);
    pAssaultDetectorStateCharacteristic->setCallbacks(new AssaultDetectorCallbacks);
    pAssaultDetectorStateCharacteristic->setValue(pattern_value);
    pBlinkCharacteristic->setCallbacks(new BlinkCallbacks);
    pBlinkCharacteristic->setValue(pattern_value);
    pSirenCharacteristic->setCallbacks(new SirenCallbacks);
    pSirenCharacteristic->setValue(pattern_value);
    pDeviceNameCharacteristic->setCallbacks(new DeviceNameCallbacks);
    pDeviceNameCharacteristic->setValue((std::string)deviceName);
    pPassKeyCharacteristic->setCallbacks(new PassKeyCallbacks);    
    pPassKeyCharacteristic->setValue("123456");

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
    pSettingsService->start();
    // pIgnitionPswdService->start();
    // pAuthDevicesService->start();

    pAdvertising = pServer->getAdvertising();
    pAdvertising->addServiceUUID(UUID_ALARM_SYSTEM_SERVICE);
    pAdvertising->addServiceUUID(UUID_SETTINGS_SERVICE);
    //pAdvertising->addServiceUUID(UUID_IGNITION_PASSWORD_SERVICE);
    //pAdvertising->addServiceUUID(UUID_AUTH_DEVICES_SERVICE);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
    pAdvertising->setMinPreferred(0x12);  
    pAdvertising->setAppearance(ESP_BLE_APPEARANCE_UNKNOWN);
    pAdvertising->start();

    BLESecurity* pSecurity = new BLESecurity();
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &passkey, sizeof(uint32_t));    
	  pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND);
    pSecurity->setKeySize();
	  pSecurity->setCapability(ESP_IO_CAP_OUT);
	  pSecurity->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);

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


