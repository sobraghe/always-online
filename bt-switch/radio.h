#pragma once
#include <switch.h>
#ifdef __cplusplus
extern "C" {
#endif
// Segno lasciato quando il Bluetooth e' spento di proposito: Always Online (0.6 o successivo) lo rispetta.
#define DIR_BT "sdmc:/config/bt-switch"
#define FILE_SPENTO DIR_BT "/bluetooth_off.txt"
typedef enum { WIFI_SPENTO, WIFI_ACCESO, WIFI_CONNESSO, WIFI_IGNOTO } StatoWifi;
Result bt_leggi(bool* acceso);
Result bt_imposta(bool acceso);   // radio, impostazione salvata e segno sulla SD
StatoWifi wifi_leggi(void);       // solo lettura: questo overlay non tocca il Wi-Fi
#ifdef __cplusplus
}
#endif
