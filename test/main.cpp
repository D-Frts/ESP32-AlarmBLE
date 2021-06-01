#include <Arduino.h>
#include <BLEDevice.h>
#include <Preferences.h>
#include <BLEServer.h>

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
static BLECharacteristic* pAlarmCharacteristic;
static BLECharacteristic* pBlinkCharacteristic;
static BLECharacteristic* pMoveSensorCharacteristic;
static BLECharacteristic* pAssaultModeCharacteristic;
static BLECharacteristic* pSirenCharacteristic;
static BLEAdvertisedDevice* pRemoteServer;
static BLEAdvertising* pAdvertising;


void ServerRoleConnection(void);


void setup() {
  ServerRoleConnection();
}

void loop() {
  // put your main code here, to run repeatedly:
}

void ServerRoleConnection(void){

  BLEDevice::init("ESP-Server");
  pServer = BLEDevice::createServer();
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

  pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(UUID_ALARM_SERVICE);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();

  pAlarmService->start();

}
