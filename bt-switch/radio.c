#include "radio.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

Result bt_leggi(bool* acceso) { return btmsysGetRadioOnOff(acceso); }

static bool segna(bool spento) {
    if (R_FAILED(fsdevMountSdmc())) return false;
    struct stat s; bool ok = true;
    if (spento) {
        mkdir("sdmc:/config", 0777); mkdir(DIR_BT, 0777);
        FILE* f = fopen(FILE_SPENTO, "w"); ok = f != NULL;
        if (f) { ok = fputs("Bluetooth was turned off on purpose with BT Switch.\n", f) >= 0; if (fclose(f)) ok = false; }
    } else if (stat(FILE_SPENTO, &s) == 0) ok = unlink(FILE_SPENTO) == 0;
    fsdevUnmountDevice("sdmc"); return ok;
}

Result bt_imposta(bool acceso) {
    if (!acceso) segna(true);                         // prima il segno, cosi' nessuno lo riaccende nel frattempo
    Result rc = acceso ? btmsysEnableRadio() : btmsysDisableRadio();
    if (R_SUCCEEDED(rc)) rc = setsysSetBluetoothEnableFlag(acceso);
    bool ora = !acceso;
    for (int i = 0; i < 10 && R_SUCCEEDED(rc); i++) { // la radio puo' metterci un attimo
        rc = bt_leggi(&ora);
        if (R_FAILED(rc) || ora == acceso) break;
        svcSleepThread(100000000);
    }
    if (R_SUCCEEDED(rc) && ora != acceso) rc = MAKERESULT(Module_Libnx, LibnxError_ShouldNotHappen);
    // Il segno deve dire la verita': resta solo se il Bluetooth e' davvero spento.
    if (acceso ? R_SUCCEEDED(rc) : R_FAILED(rc)) segna(false);
    // Se la radio non ha obbedito, l'impostazione salvata torna com'era.
    if (R_FAILED(rc) && R_SUCCEEDED(bt_leggi(&ora)) && ora != acceso) setsysSetBluetoothEnableFlag(ora);
    return rc;
}

StatoWifi wifi_leggi(void) {
    bool on = false; if (R_FAILED(nifmIsWirelessCommunicationEnabled(&on))) return WIFI_IGNOTO;
    if (!on) return WIFI_SPENTO;
    NifmInternetConnectionType t; u32 barre; NifmInternetConnectionStatus s;
    return R_SUCCEEDED(nifmGetInternetConnectionStatus(&t, &barre, &s)) && s == NifmInternetConnectionStatus_Connected ? WIFI_CONNESSO : WIFI_ACCESO;
}
