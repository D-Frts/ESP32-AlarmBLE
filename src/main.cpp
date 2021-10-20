#include <Arduino.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <BLE2902.h>
#include <GeneralUtils.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>

#ifndef INCLUDE_xTaskGetCurrentTaskHandle
	#define INCLUDE_xTaskGetCurrentTaskHandle 1
#endif

#define IGNITION_PIN 15 
#define IGNITION_BLOCK_PIN 2 
#define BLINK_PIN_1 16 
#define BLINK_PIN_2 17
#define SIREN_PIN 4 

#define ACCEL_TOLERANCE_MARGIN 5

#define UUID_ALARM_SYSTEM_SERVICE "c1715fe0-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_GENERAL_STATE_CHARACTERISTIC "c1715fe1-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ADXL345_STATE_CHARACTERISTIC "c1715fe2-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC "c1715fe3-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_BLINK_STATE_CHARACTERISTIC "c1715fe4-c403-4b5f-aa02-63358a2a8a3d"
#define UUID_SIREN_STATE_CHARACTERISTIC "c1715fe5-c403-4b5f-aa02-63358a2a8a3d"

#define UUID_SETTINGS_SERVICE "c0940420-da0b-4614-b657-b7edbf7c63c7"
#define UUID_DEVICE_NAME_CHARACTERISTIC "c0940421-da0b-4614-b657-b7edbf7c63c7"
#define UUID_PASS_KEY_CHARACTERISTIC "c0940422-da0b-4614-b657-b7edbf7c63c7"

static BLEServer* pServer;
static BLEAdvertising* pAdvertising;
static BLEService* pAlarmSystemService,
                    * pSettingsService;
static BLECharacteristic* pGeneralStateCharacteristic,
                        * pADXL345StateCharacteristic,
                        * pAssaultDetectorStateCharacteristic,
                        * pBlinkCharacteristic,
                        * pSirenCharacteristic,
                        * pDeviceNameCharacteristic,
                        * pPassKeyCharacteristic; 

Preferences storage;
static const char* nameSpace = "settings";
// Atribui uma ID ao sensor para comunicação I2C
Adafruit_ADXL345_Unified adxl345 = Adafruit_ADXL345_Unified(12345); 

static eTaskState vInputsMonitor_state;
static eTaskState vAlarmBlock_state;
static eTaskState vAlarmTriggered_state;


static std::string received_general;
static std::string  received_adxl345;
static std::string  received_blinkers;
static std::string  received_siren;
static std::string received_deviceName;
static std::string received_passkey;

static float alarmOFF_adxl345_axis[3]; //pos[0] = eixo X, pos[1] = eixo Y, pos[2] = eixo Z
static float alarmON_adxl345_axis[3];

static boolean ignitionState;
static boolean ignBlock;
static boolean adxl345_trigger;
static boolean alarm_status_on;
static boolean alarm_adxl345_on;
static boolean alarm_blinkers_on;
static boolean alarm_siren_on;
static const char* alarm_name;
static uint32_t alarm_passkey;

static boolean last_state_retrived;
static boolean gpio_state_saved;
static boolean adxl345_found;

SemaphoreHandle_t xMutex;

TaskHandle_t x_ServerBLE_handler;
TaskHandle_t x_InputsMonitor_handler;
TaskHandle_t x_AlarmBlock_handler;
TaskHandle_t x_AlarmMonitor_handler;
TaskHandle_t x_AlarmTriggered_handler;

void vServerBLE(void* pvParameters);
void vAlarmMonitor(void* pvParameters);
void vAlarmBlock(void* pvParameters);
void vAlarmONOFF(void* pvParameters);
void vAlarmTriggered(void* pvParameters);
void vSetupADXL345(void* pvParameters);
void vInputsMonitor(void* pvParameters);
void vSaveGpioState(void* pvParameters);
void vRetrieveLastState(void* pvParameters);
void StorageValue(const char* name_space, const char* key, void* value, boolean isString=true);


void setup() {
  Serial.begin(115200);
  pinMode(IGNITION_PIN, INPUT);
  pinMode(IGNITION_BLOCK_PIN, OUTPUT);
  pinMode(BLINK_PIN_1, OUTPUT);
  pinMode(BLINK_PIN_2, OUTPUT);
  xMutex = xSemaphoreCreateMutex();
  if(xMutex != NULL){
    Serial.println("Mutex created");
    xTaskCreate(vSetupADXL345, "vSetupADXL345", 4096, NULL, 6, NULL);
    xTaskCreate(vRetrieveLastState, "vRetrieveLastState", 4096, NULL, 6, NULL);
    vTaskDelay(pdMS_TO_TICKS(100));
    if(last_state_retrived && adxl345_found){
      xTaskCreatePinnedToCore(vServerBLE, "vServerBLE", 4096, NULL, 5, &x_ServerBLE_handler, 0); 
      xTaskCreatePinnedToCore(vInputsMonitor, "vInputsMonitor", 4096, NULL, 5, &x_InputsMonitor_handler, 1);
      xTaskCreatePinnedToCore(vAlarmMonitor, "vAlarmMonitor", 4096, NULL, 5, &x_AlarmMonitor_handler, 1);
    }
  }else{
    Serial.println("Mutex not created. Reestarting device");
    for(int i=5; i>1; i--){
      Serial.print(".");
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP.restart();
  }
  
}

void loop() {
  // nothing here
}

class ServerModeCallbacks: public BLEServerCallbacks{
  
  void onConnect(BLEServer* pserver) {

    if(ESP_GATTS_CONNECT_EVT){
      Serial.println("Connecting..\n");
    }

  }

  void onDisconnect(BLEServer* pserver) {
    Serial.println("\n..Disconnected");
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

class GeneralCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("General STATE Readed: %s\n", pGeneralStateCharacteristic->getValue().c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){
     
    std::string received = pGeneralStateCharacteristic->getValue();
    xSemaphoreTake(xMutex, portMAX_DELAY);
    received_general = received;
    alarm_status_on = received_general.at(0) ? true : false;    
    Serial.printf("General STATE received <%s>, configured to: <%d>\n", received_general.c_str(), alarm_status_on);
    StorageValue(nameSpace, "general", &received_general);
    xSemaphoreGive(xMutex);
  }  

};

class ADXL345Callbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("ADXL345 STATE Readed: %s\n", pADXL345StateCharacteristic->getValue().c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pADXL345StateCharacteristic->getValue();
    xSemaphoreTake(xMutex, portMAX_DELAY);
    received_adxl345 = received;
    alarm_adxl345_on = received_adxl345.at(0) ? true : false;
    Serial.printf("ADXL345 State received <%s> configured to <%d>\n", received_adxl345.c_str(), alarm_adxl345_on);
    StorageValue(nameSpace, "adxl345", &received_adxl345);
    xSemaphoreGive(xMutex);    
  }
};

class AssaultDetectorCallbacks: public BLECharacteristicCallbacks{ // remover callbacks posteriormente, será implementado no app
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Assault Detector STATE Readed: %s\n", pAssaultDetectorStateCharacteristic->getValue().c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pAssaultDetectorStateCharacteristic->getValue();
    Serial.printf("Assault Detector State received <%s> configured to ", received.c_str());
    if(received.at(0)){     //inserir função para gravar valor na memoria
    Serial.printf("Assault Detector State received <%s> configured to ", received.c_str());
      Serial.printf("<%d>\n",true);
    }else{
      Serial.printf("Assault Detector State received <%s> configured to ", received.c_str());
      Serial.printf("<%d>\n",false);
    } 
  }
};

class BlinkCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Blink STATE Readed: %s\n", pBlinkCharacteristic->getValue().c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pBlinkCharacteristic->getValue();
    
    xSemaphoreTake(xMutex, portMAX_DELAY);
    received_blinkers = received;
    alarm_blinkers_on = received_blinkers.at(0) ? true : false;
    Serial.printf("Blinker State received <%s> configured to <%d>\n", received_blinkers.c_str(), alarm_blinkers_on);
    StorageValue(nameSpace, "blinkers", &received_blinkers);
    xSemaphoreGive(xMutex);    
  }
};

class SirenCallbacks: public BLECharacteristicCallbacks{
  
  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Siren STATE Readed: %s\n", pSirenCharacteristic->getValue().c_str());
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pSirenCharacteristic->getValue();
    xSemaphoreTake(xMutex, portMAX_DELAY);
    received_siren = received;
    alarm_siren_on = received_siren.at(0) ? true : false;
    Serial.printf("Siren State received <%s> configured to <%d>\n", received_siren.c_str(), alarm_siren_on);
    StorageValue(nameSpace, "siren", &received_siren);
    xSemaphoreGive(xMutex);    
  }
};

class DeviceNameCallbacks: public BLECharacteristicCallbacks{

  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Current Device Name: %s\n", alarm_name);
  }

  void onWrite(BLECharacteristic* pCharacteristic){

    std::string received = pDeviceNameCharacteristic->getValue();
    xSemaphoreTake(xMutex, portMAX_DELAY);
    received_deviceName = received;
    alarm_name = received_deviceName.c_str();     
    Serial.printf("Device Name received <%s> configured to <%s>\n", received_deviceName.c_str(), alarm_name);
    esp_ble_gap_set_device_name(alarm_name);
    StorageValue(nameSpace, "deviceName", &received_deviceName); 
    xSemaphoreGive(xMutex);
  
  }
};

class PassKeyCallbacks: public BLECharacteristicCallbacks{

  void onRead(BLECharacteristic* pCharacteristic){
    Serial.printf("Current PassKey: %d\n", atoi(pPassKeyCharacteristic->getValue().c_str()));
  }

  void onWrite(BLECharacteristic* pCharacteristic){
    std::string received = pPassKeyCharacteristic->getValue();
    uint32_t newValue = atoi(received.c_str());
    if(newValue > 99999 && newValue < 1000000){
      xSemaphoreTake(xMutex, portMAX_DELAY);
      received_passkey = received;
      alarm_passkey = atoi(received_passkey.c_str());
      Serial.printf("PassKey received <%s> configured to <%d>\n ", received.c_str(), alarm_passkey);
      StorageValue(nameSpace, "passkey", &received_passkey); 
      esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &alarm_passkey, sizeof(uint32_t));
      xSemaphoreGive(xMutex);
    }else{      
      Serial.printf("Value %d not allowed. Only 6 numeric digits!\n", alarm_passkey);
    }
  }
};


void StorageValue(const char* name_space, const char* key, void* value, boolean isString){
  boolean name_space_init = storage.begin(name_space, false);
  
  if(isString){
    std::string _value = *(std::string*)value;
    if(name_space_init){      
      storage.putString(key, _value.c_str());
      Serial.printf("value <%s> saved on %s\n", _value.c_str(), key);
    }else{
      Serial.printf("value <%s>  not saved on %s\n", _value.c_str(), key);
    }  
  }else{
    boolean _value = (boolean)value;
    if(name_space_init){
      storage.putBool(key, _value);
      Serial.printf("value <%d> saved on %s\n", _value, key);
    }else{
      Serial.printf("value <%d>  not saved on %s\n", _value, key);
    }
  }
  storage.end();
}

void vServerBLE(void* pvParameters){
    vTaskDelay(pdMS_TO_TICKS(3000));
    Serial.printf("Task vServerBLE assigned to core: %d\n", xPortGetCoreID());
    /**
     * Cria um GATT Server BLE
    */
    BLEDevice::init(alarm_name);                              // inicia o ambiente ble com o nome configurado em deviceName
    Serial.println("BLE Environment configured");
    BLEDevice::setEncryptionLevel(ESP_BLE_SEC_ENCRYPT);       // configura o nivel de encriptamento
    pServer = BLEDevice::createServer();                      // cria um servidor BLE
    Serial.printf("Server created: %s\n", alarm_name);
    pServer->setCallbacks(new ServerModeCallbacks);           // cadastra callbacks para eventos de conexão e desconexão do servidor e a segurança
    BLEDevice::setSecurityCallbacks(new SecurityCallBacks);   //
    Serial.println("Server and Security Callbacks configured");
    /**
     * Cria serviço ALARM SYSTEM e adiciona suas características
     */
    pAlarmSystemService = pServer->createService(UUID_ALARM_SYSTEM_SERVICE);
    Serial.println("Alarm System Service created");

    // cria caracteristica General State
    pGeneralStateCharacteristic = pAlarmSystemService->createCharacteristic(
      UUID_GENERAL_STATE_CHARACTERISTIC, 
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic General State created");
    // cria caracteristica ADXL345 para o sensor de movimento
    pADXL345StateCharacteristic = pAlarmSystemService->createCharacteristic(
      UUID_ADXL345_STATE_CHARACTERISTIC,
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic ADXL345 State created");

    // cria caracteristica Assault Detector
    pAssaultDetectorStateCharacteristic = pAlarmSystemService->createCharacteristic(
      UUID_ASSAULT_DETECTOR_STATE_CHARACTERISTIC,
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic Assault Detector State created");

    // cria caracteristica Blink para opção dos piscas
    pBlinkCharacteristic = pAlarmSystemService->createCharacteristic(
      UUID_BLINK_STATE_CHARACTERISTIC,
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic Blinkers State created");

    // cria caracteristica Siren para opção da buzina
    pSirenCharacteristic = pAlarmSystemService->createCharacteristic(
      UUID_SIREN_STATE_CHARACTERISTIC,
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic Siren State created");
    /**
     * Cria serviço ALARM SYSTEM e adiciona suas características
     */
    pSettingsService = pServer->createService(UUID_SETTINGS_SERVICE);
    Serial.println("Settings Service created");

    // cria caracteristica Device Name para alterar o nome local do dispositivo
    pDeviceNameCharacteristic = pSettingsService->createCharacteristic(
      UUID_DEVICE_NAME_CHARACTERISTIC,    
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
    Serial.println("  -Characteristic Device Name created");

    // cria caracteristica PassKey para alterar o pin estático 123456 posteriormente
    pPassKeyCharacteristic = pSettingsService->createCharacteristic(
      UUID_PASS_KEY_CHARACTERISTIC,    
      BLECharacteristic:: PROPERTY_READ |
      BLECharacteristic:: PROPERTY_WRITE |
      BLECharacteristic:: PROPERTY_NOTIFY |
      BLECharacteristic:: PROPERTY_INDICATE);
  Serial.println("  -Characteristic PassKey created");
    /**
     *  Adiciona o descriptor 2902 para notificações e indicações das caracteristicas
     */
    pGeneralStateCharacteristic->addDescriptor(new BLE2902()); 
    pADXL345StateCharacteristic->addDescriptor(new BLE2902());
    pAssaultDetectorStateCharacteristic->addDescriptor(new BLE2902());
    pBlinkCharacteristic->addDescriptor(new BLE2902());
    pSirenCharacteristic->addDescriptor(new BLE2902());
    pDeviceNameCharacteristic->addDescriptor(new BLE2902());
    pPassKeyCharacteristic->addDescriptor(new BLE2902());
    Serial.println("Descriptors 2902 added to characteristics"); 

    /**
     * cadastra callbacks para eventos ocorridos ao ter os vaolores das caracteristicas lidas ou escritas
     */
    pGeneralStateCharacteristic->setCallbacks(new GeneralCallbacks);
    pADXL345StateCharacteristic->setCallbacks(new ADXL345Callbacks);
    pAssaultDetectorStateCharacteristic->setCallbacks(new AssaultDetectorCallbacks);
    pBlinkCharacteristic->setCallbacks(new BlinkCallbacks);
    pSirenCharacteristic->setCallbacks(new SirenCallbacks);
    pDeviceNameCharacteristic->setCallbacks(new DeviceNameCallbacks);
    pPassKeyCharacteristic->setCallbacks(new PassKeyCallbacks);
    Serial.println("Characteristicas callbacks configured");  
     
    /**
     * iniciando os valores das caracteristicas 
     */
    
    pGeneralStateCharacteristic->setValue(received_general);
    pADXL345StateCharacteristic->setValue(received_adxl345);
    // pAssaultDetectorStateCharacteristic->setValue();
    pBlinkCharacteristic->setValue(received_blinkers);
    pSirenCharacteristic->setValue(received_siren);
    pDeviceNameCharacteristic->setValue(alarm_name);
    pPassKeyCharacteristic->setValue(received_passkey);
    /**
     * iniciando os serviços de ALARM SYSTEM e SETTINGS
    */
    pAlarmSystemService->start();
    Serial.println("Alarm System Service started");
    pSettingsService->start();
    Serial.println("Settings Service started");
    /**
     * Configurando e iniciando o Advertisement
    */
    pAdvertising = pServer->getAdvertising();//inicia um objeto de advertising
    pAdvertising->addServiceUUID(UUID_ALARM_SYSTEM_SERVICE);//adiciona o serviço ALARM SYSTEM ao objeto
    pAdvertising->addServiceUUID(UUID_SETTINGS_SERVICE);//adiciona o serviço SETTINGS ao objeto
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
    pAdvertising->setMinPreferred(0x12);  
    pAdvertising->setAppearance(ESP_BLE_APPEARANCE_UNKNOWN);
    pAdvertising->start();// inicia o Advertisement dos serviços
    Serial.println("Advertisement started");
    /**
     * Configurando os parametros de segurança
    */
    BLESecurity* pSecurity = new BLESecurity();
    esp_ble_gap_set_security_param(ESP_BLE_SM_SET_STATIC_PASSKEY, &alarm_passkey, sizeof(uint32_t)); //configura para usar um pin estático  
	pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND); //configura para usar Conexão Segura contra Man in The Middle e Bonding depois do pareamento
    pSecurity->setKeySize();
	pSecurity->setCapability(ESP_IO_CAP_OUT); //configura a capacidade deste dispositivo como tendo somente saída para exibição do pin estático
	pSecurity->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
    Serial.println("Security configured");

    vTaskDelete(NULL);
}

void vSetupADXL345(void* pvParameters){

    if(!adxl345.begin()){
      Serial.println("Sensor not found.. check the wiring connections");
      adxl345_found = false; 
      vTaskDelete(NULL);
    }else{      
      //Configurações do acelerômetro 
      adxl345.setRange(ADXL345_RANGE_16_G);
      adxl345.setDataRate(ADXL345_DATARATE_100_HZ);
      Serial.println("ADXL345 initiated");
      adxl345_found = true;
      vTaskDelete(NULL);
    }

}

void vRetrieveLastState(void* pvParameters){

  xSemaphoreTake(xMutex, portMAX_DELAY);
  bool storageInit = storage.begin(nameSpace, false, NULL);

  Serial.printf("storage init: %d\n", storageInit);

  if(storageInit){
    received_general = storage.getString("general","").c_str();
    received_adxl345 = storage.getString("adxl345", "").c_str();
    received_blinkers = storage.getString("blinkers", "").c_str();
    received_siren = storage.getString("siren", "").c_str();
    received_deviceName = storage.getString("deviceName", "AlarmBLE-TCC").c_str();
    received_passkey = storage.getString("passkey", "123456").c_str();
    ignBlock = storage.getBool("ignBlock", false);
    storage.end();

    alarm_status_on = received_general == "" ? false : received_general.at(0) ? true : false;
    alarm_adxl345_on = received_adxl345 == "" ? false : received_adxl345.at(0) ? true : false;
    alarm_blinkers_on = received_blinkers == "" ? false : received_blinkers.at(0) ? true : false;
    alarm_siren_on = received_siren == "" ? false : received_siren.at(0) ? true : false;
    alarm_name = received_deviceName.c_str();
    alarm_passkey = atoi(received_passkey.c_str());

    last_state_retrived = true;
    Serial.println("Last Alarm State retrived");
    Serial.printf("General State: <%s> <%d>\n", received_general.c_str(), alarm_status_on);
    Serial.printf("Move Sensor State: <%s> <%d>\n", received_adxl345.c_str(), alarm_adxl345_on);
    Serial.printf("Blinkers Option State: <%s> <%d>\n", received_blinkers.c_str(), alarm_blinkers_on);
    Serial.printf("Siren Option State: <%s> <%d>\n",received_siren.c_str(), alarm_siren_on);
    Serial.printf("Alarm Name: %s\n", alarm_name);
    Serial.printf("Alarm PassKey: %d\n", alarm_passkey);
    Serial.printf("Ignition Block State: %d\n", ignBlock);

  }else{
    Serial.println("Last Alarm State not retrieved");
    last_state_retrived = false;
  }
  xSemaphoreGive(xMutex);
  vTaskDelete(NULL);
}

void vSaveGpioState(void* pvParameters){

  xSemaphoreTake(xMutex, portMAX_DELAY);
    if(storage.begin(nameSpace)){
      storage.putBool("ignBlock", ignBlock);
      storage.end();

      gpio_state_saved = true;
      Serial.println("Current Ingnition Blocker State saved");
    }else{
      gpio_state_saved = false;
      Serial.println("Current Ingnition Blocker State not saved");
    }
  xSemaphoreGive(xMutex);
  vTaskDelete(NULL);
}

void vInputsMonitor(void* pvParameters){

  
  Serial.printf("Task vInputsMonitor assigned to core: %d\n", xPortGetCoreID());

  float axis_diff[3]; // valores de diferença dos eixos x, y e z para as posições 0, 1 e 2 respectivamente

  while(true){ //enquanto o alarme estiver desligado os dados do sensor de movimento são monitorados
    xSemaphoreTake(xMutex, portMAX_DELAY);
    vInputsMonitor_state = eRunning;
    boolean alarmOnOff = alarm_status_on;
    xSemaphoreGive(xMutex);   
    if(!alarmOnOff){
      for(int i = 0; i < 3; i++){
        alarmOFF_adxl345_axis[i] = i == 0 ? adxl345.getX(): i == 1 ? adxl345.getY() : adxl345.getZ();
        Serial.printf("%.1f", alarmOFF_adxl345_axis[i]);
        Serial.print("    ");        
      }
      Serial.println();
      vTaskDelay(pdMS_TO_TICKS(1000));
            
    }else{
      break;
    }    
  }
  /**
   * quando o alarme muda de estado para ativado, as posições de quando estava desativado são gravadas para comparação
   */
  for(int i=0; i < 3; i++){ 
    alarmON_adxl345_axis[i] = alarmOFF_adxl345_axis[i];
    Serial.printf("%.1f-->%.1f", alarmOFF_adxl345_axis[i], alarmON_adxl345_axis[i]);
    Serial1.print("   ");
  }
  Serial.println();
  /**
   * enquanto o alarme estiver ativado o estado da ignição será monitorado 
   * junto com a diferença de valores do sensor de movimento do momento em que o alarme foi ativado com o atual
   */
  while (true){ 
    xSemaphoreTake(xMutex, portMAX_DELAY);
    vInputsMonitor_state = eRunning;
    boolean alarmOnOff = alarm_status_on;
    xSemaphoreGive(xMutex);
    if(alarmOnOff){
      xSemaphoreTake(xMutex, portMAX_DELAY);
      ignitionState = (boolean)digitalRead(IGNITION_PIN);
      xSemaphoreGive(xMutex);
      for(int i = 0; i < 3; i++){      
        alarmOFF_adxl345_axis[i] = i == 0 ? adxl345.getX(): i == 1 ? adxl345.getY() : adxl345.getZ();
        axis_diff[i] = abs(alarmON_adxl345_axis[i] - alarmOFF_adxl345_axis[i]);
        Serial.printf("%.1f<-->%.1f = %.1f", alarmON_adxl345_axis[i], alarmOFF_adxl345_axis[i], axis_diff[i]);
        Serial.print("    ");
        if(axis_diff[i] > ACCEL_TOLERANCE_MARGIN){ // se a diferença entre o valor da posição do eixo atual com o anterior  
          Serial.printf("|%.1f - %1f| = %1f", alarmON_adxl345_axis[i], alarmOFF_adxl345_axis[i], axis_diff[i]);
          Serial.printf("   TM(%d)\n", ACCEL_TOLERANCE_MARGIN);
          adxl345_trigger = true;                  // for maior do que a tolerada,  a flag do gatilho do sensor é ativado
        }else{
          Serial.printf("   TM(%d)\n", ACCEL_TOLERANCE_MARGIN);
        }
      }
      
      vTaskDelay(pdMS_TO_TICKS(1000));      
    }else{
      xSemaphoreTake(xMutex, portMAX_DELAY);
      vInputsMonitor_state = eReady;
      xSemaphoreGive(xMutex);
      break;
    }
    
  } 
  Serial.println("vInputsMonitor terminated");  
  vTaskDelete(NULL);
}

void vAlarmMonitor(void* pvParameters){

  Serial.printf("Task vAlarmMonitor assigned to core: %d\n", xPortGetCoreID());

  while(true){
    xSemaphoreTake(xMutex, portMAX_DELAY);
    boolean alarmOnOff = alarm_status_on;
    boolean isIgnBlocked = ignBlock;
    boolean ignition_on = ignitionState;
    boolean move_sensor_on = alarm_adxl345_on;
    boolean move_sensor_trigger = adxl345_trigger;
    eTaskState alarmBlock = vAlarmBlock_state;
    eTaskState inputsMonitor = vInputsMonitor_state;
    xSemaphoreGive(xMutex);

    if(isIgnBlocked && (alarmBlock != eRunning)){
      xTaskCreatePinnedToCore(vAlarmBlock, "vAlarmBlock", 4096, NULL, 5, &x_AlarmBlock_handler, 1);
      Serial.printf("Task vAlarmBlock initiated\n");
    }

    if(alarmOnOff && (ignition_on || (move_sensor_on && move_sensor_trigger))){
      if(vAlarmBlock_state != eRunning){
        xTaskCreatePinnedToCore(vAlarmBlock, "vAlarmBlock", 4096, NULL, 5, &x_AlarmBlock_handler, 1);
        Serial.printf("Task vAlarmBlock initiated\n");
      }  
    }else if(!alarmOnOff && (inputsMonitor != eRunning)){
      Serial.printf("vInputsMonitor State = %d\n",eTaskGetState(x_InputsMonitor_handler));
      xTaskCreatePinnedToCore(vInputsMonitor, "vInputsMonitor", 4096, NULL, 5, &x_InputsMonitor_handler, 1);
      Serial.printf("Task vInputsMonitor initiated\n");
    }

  }
  vTaskDelete(NULL);
}

void vAlarmBlock(void* pvParameters){

  Serial.printf("Task vAlarmBlock assigned to core: %d\n", xPortGetCoreID());

  xSemaphoreTake(xMutex, portMAX_DELAY);
  vAlarmBlock_state = eRunning;
  ignBlock = true;                                              
  StorageValue(nameSpace, "ignBlock", &ignBlock, false); //grava o valor do estado do bloqueio da ingnição
  digitalWrite(IGNITION_BLOCK_PIN, HIGH);
  xSemaphoreGive(xMutex);
  Serial.println("Alarm triggered");

  while (true){
    xSemaphoreTake(xMutex, portMAX_DELAY);
    boolean alarmOnOff = alarm_status_on;
    eTaskState alarmTriggered = vAlarmTriggered_state;
    xSemaphoreGive(xMutex);
    if(alarmOnOff && (alarmTriggered != eRunning)){                                 // se o alarme estiver ligado e a task vAlarmTriggered não estiver rodando
      xTaskCreatePinnedToCore(vAlarmTriggered, "vAlarmTriggered", 4096, NULL, 5, &x_AlarmTriggered_handler, 1); // cria a task no core 1
    }else if (!alarmOnOff && (alarmTriggered == eRunning)){                         // se o alarme for desativado e a task vAlarmTriggered estiver rodando
      vTaskDelete(x_AlarmTriggered_handler);                                        // deleta a task vAlarmTriggered
    xSemaphoreTake(xMutex, portMAX_DELAY);
    vAlarmTriggered_state = eDeleted;                                               // altera o estado da task
    Serial.println("vAlarmTriggered terminated");
    xSemaphoreGive(xMutex);                                                         
      xTaskCreatePinnedToCore(vAlarmONOFF, "vAlarmONOFF", 4096, NULL, 5, NULL, 1);  // chama a task vAlarmONOFF para indicar que o alarme foi desativado
      break;
    }
  }

  xSemaphoreTake(xMutex, portMAX_DELAY);
  ignBlock = false;
  StorageValue(nameSpace, "ignBlock", &ignBlock, false);
  digitalWrite(IGNITION_BLOCK_PIN, LOW);
  vAlarmBlock_state = eReady;
  xSemaphoreGive(xMutex);
  Serial.println("vAlarmBlock terminated");
  vTaskDelete(NULL);
}

void vAlarmONOFF(void* pvParameters){  

  Serial.printf("Task vAlarmONOFF assigned to core: %d\n", xPortGetCoreID());

  xSemaphoreTake(xMutex, portMAX_DELAY);
  boolean alarmOnOff = alarm_status_on;
  boolean with_blinkers = alarm_blinkers_on;
  boolean with_siren = alarm_siren_on;
  xSemaphoreGive(xMutex);

  if(alarmOnOff && with_blinkers && with_siren){          // soa a buzina e pisca a setas 1 vez indicando alarme ativado
    Serial.println("1 Siren - 1 Blink --> Alarm Activated");
    digitalWrite(SIREN_PIN, HIGH);
    digitalWrite(BLINK_PIN_1, HIGH);
    digitalWrite(BLINK_PIN_2, HIGH);
    vTaskDelay(pdMS_TO_TICKS(300));
    digitalWrite(SIREN_PIN, LOW);
    digitalWrite(BLINK_PIN_1, LOW);
    digitalWrite(BLINK_PIN_2, LOW);
    
    vTaskDelete(NULL);
  }else if(!alarmOnOff && with_blinkers && with_siren){   // soa a buzina e pisca as setas 2 vezes indicando alarme desativado
    for(int i = 0; i< 2; i++){
      Serial.println("2 Sirens - 2 Blinks --> Alarm Deactivated");
      digitalWrite(SIREN_PIN, HIGH);
      digitalWrite(BLINK_PIN_1, HIGH);
      digitalWrite(BLINK_PIN_2, HIGH);
      vTaskDelay(pdMS_TO_TICKS(150));
      digitalWrite(SIREN_PIN, LOW);
      digitalWrite(BLINK_PIN_1, LOW);
      digitalWrite(BLINK_PIN_2, LOW);
      vTaskDelay(pdMS_TO_TICKS(150));
    }
    vTaskDelete(NULL);
  }
  
  if(alarmOnOff && !with_blinkers && with_siren){         // soa apenas a buzina 1 vez indicando alarme ativado
    Serial.println("1 Siren - (OFF) Blink --> Alarm Activated");
    digitalWrite(SIREN_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(300));
    digitalWrite(SIREN_PIN, LOW);
    
    vTaskDelete(NULL);
  }else if(!alarmOnOff && !with_blinkers && with_siren){  // soa apenas a buzina 2 vezes indicando alarme desativado
    Serial.println("2 Sirens - (OFF) Blink --> Alarm Deactivated");
    for(int i = 0; i< 2; i++){
      digitalWrite(SIREN_PIN, HIGH);
      vTaskDelay(pdMS_TO_TICKS(150));
      digitalWrite(SIREN_PIN, LOW);
      vTaskDelay(pdMS_TO_TICKS(150));
    }
    vTaskDelete(NULL);
  }

  if(alarmOnOff && with_blinkers && !with_siren){         // pisca apenas as setas 1 vez indicando alarme ativado
    Serial.println("(OFF) Siren - 1 Blink --> Alarm Activated");
    digitalWrite(BLINK_PIN_1, HIGH);
    digitalWrite(BLINK_PIN_2, HIGH);
    vTaskDelay(pdMS_TO_TICKS(300));
    digitalWrite(BLINK_PIN_1, LOW);
    digitalWrite(BLINK_PIN_2, LOW);
    
    vTaskDelete(NULL);
  }else if(!alarmOnOff && with_blinkers && !with_siren){  // pisca apenas as setas 2 vezes indicando alarme desativado
    Serial.println("(OFF) Siren - 2 Blinks --> Alarm Deactivated");
    for(int i = 0; i< 2; i++){
      digitalWrite(BLINK_PIN_1, HIGH);
      digitalWrite(BLINK_PIN_2, HIGH);
      vTaskDelay(pdMS_TO_TICKS(150));
      digitalWrite(BLINK_PIN_1, LOW);
      digitalWrite(BLINK_PIN_2, LOW);
      vTaskDelay(pdMS_TO_TICKS(150));
    }
    vTaskDelete(NULL);
  }

}
  
void vAlarmTriggered(void* pvParameters){ //task ao iniciada se manterá rodando até ser deletada por outra task
                                          
  Serial.printf("Task vAlarmTriggered assigned to core: %d\n", xPortGetCoreID());
  xSemaphoreTake(xMutex, portMAX_DELAY);
  vAlarmTriggered_state = eRunning;
  xSemaphoreGive(xMutex);

  int count_sec = 0;                    // contador de segundos 
  Serial.print("Alarm buzzing and blinking ");            
  while(true){
     
    for(int i = 0; i < 2; i++){       //soa a buzina e pisca as setas durante 500ms(250ms ON, 250ms OFF) 2 vezes totalizando 1s 
      digitalWrite(SIREN_PIN, HIGH);
      digitalWrite(BLINK_PIN_1, HIGH);
      digitalWrite(BLINK_PIN_2, HIGH);
      vTaskDelay(pdMS_TO_TICKS(250));
      digitalWrite(SIREN_PIN, LOW);
      digitalWrite(BLINK_PIN_1, LOW);
      digitalWrite(BLINK_PIN_2, LOW);
      vTaskDelay(pdMS_TO_TICKS(250));
      Serial.print(".");
      count_sec++;                    // incrementa o contador a cada segundo
    }
    if(count_sec == 120){             // ao totalizar 2 min, fica 30s em silêncio
      count_sec = 0;
      Serial.printf("\nWaiting 30s in silence..");
      for(int i = 0; i<30; i++){
        Serial.printf(" %i", i+1);
        vTaskDelay(pdMS_TO_TICKS(1000));
      }      
      Serial.print("\nAlarm buzzing and blinking ");
    }
  }
  vTaskDelete(NULL);
}






