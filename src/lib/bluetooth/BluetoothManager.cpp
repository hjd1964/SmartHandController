// bluetooth manager
#include "BluetoothManager.h"

#if SERIAL_BT_MODE == MASTER

#include "../nv/Nv.h"

struct BluetoothMasterPassword {
  char value[32];
};

bool BluetoothManager::init() {
  if (!active) {
    readSettings();

    setStation(stationNumber);

    VF("MSG: Bluetooth, init device ");
    VF(sta->address); VF(" "); VF(sta->host);

    int channel = 0;
    BTAddress address = BTAddress(sta->address);
    std::map<int, std::string> channels = SERIAL_BT.getChannels(address);
    if (channels.size() > 0) { channel = channels.begin()->first; }
    VF(" on ch "); V(channel);

    if (strlen(sta->passkey) > 0) {
      VF(" w/passkey "); V(bluetoothManager.sta->passkey);
      #if ESP_ARDUINO_VERSION >= 0x30000
        SERIAL_BT.setPin(bluetoothManager.sta->passkey, strlen(bluetoothManager.sta->passkey));
      #else
        SERIAL_BT.setPin(bluetoothManager.sta->passkey);
      #endif
    }

    VF("...");
    if (channel != 0 && SERIAL_BT.connect(address, channel, ESP_SPP_SEC_NONE, ESP_SPP_ROLE_SLAVE)) {
      VLF(" success");
      active = true;
      connectionFailureReported = false;
    } else {
      VLF(" failed");
      if (!connectionFailureReported) { DLF("WRN: Bluetooth, connection failed"); connectionFailureReported = true; }
    }
  }

  return active;
}

void BluetoothManager::setStation(int number) {
  if (number >= 1 && number <= BluetoothStationCount) {
    if (number != stationNumber) connectionFailureReported = false;
    stationNumber = number;
  }
  sta = &settings.station[stationNumber - 1];
}

void BluetoothManager::disconnect() {
  active = false;
  VLF("MSG: Bluetooth, disconnected");      
}

void BluetoothManager::readSettings() {
  if (settingsReady) return;

  #ifdef NV_BT_SETTINGS
  // Individual stations fit even in the compact KV backend.
  BluetoothMasterPassword password;
  memcpy(password.value, settings.masterPassword, sizeof(password.value));
  if (!nv().kv().getOrInit("BT_MASTER_PWD", password)) { DLF("WRN: Nv, init failed for BT_MASTER_PWD"); }
  memcpy(settings.masterPassword, password.value, sizeof(password.value));
  for (int i = 0; i < BluetoothStationCount; i++) {
    char key[24];
    snprintf(key, sizeof(key), "BT_STATION%d", i + 1);
    if (!nv().kv().getOrInit(key, settings.station[i])) { DF("WRN: Nv, init failed for "); DL(key); }
  }
  #endif

  VF("MSG: Bluetooth, Master Pwd = "); VL(settings.masterPassword);

  VF("MSG: Bluetooth, Sta Select = "); VL(stationNumber);

  int currentStationNumber = stationNumber;

  for (int station = 1; station <= BluetoothStationCount; station++) {
    setStation(station);
    VF("MSG: Bluetooth, Sta"); V(station); VF(" NAME  = "); VL(sta->host);
    VF("MSG: Bluetooth, Sta"); V(station); VF(" MAC   = "); VL(sta->address);
    VF("MSG: Bluetooth, Sta"); V(station); VF(" KEY   = "); VL(sta->passkey);
  }

  setStation(currentStationNumber);
  
  settingsReady = true;
}

void BluetoothManager::writeSettings() {
  if (!settingsReady) return;
  
  #ifdef NV_BT_SETTINGS
    VLF("MSG: BluetoothManager, writing settings to NV");
    if (nv().kv().put("BT_MASTER_PWD", (const void*)settings.masterPassword, sizeof(settings.masterPassword)) != KvPartition::Status::Ok) { DLF("WRN: Nv, write failed for BT_MASTER_PWD"); }
    for (int i = 0; i < BluetoothStationCount; i++) {
      char key[24];
      snprintf(key, sizeof(key), "BT_STATION%d", i + 1);
      if (nv().kv().put(key, settings.station[i]) != KvPartition::Status::Ok) { DF("WRN: Nv, write failed for "); DL(key); }
    }
  #endif
}

BluetoothManager bluetoothManager;

#endif
