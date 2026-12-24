#pragma once
#include <switch.h>
struct Testi { const char *bt, *si, *no, *wifi, *connesso, *non_connesso, *spento, *errore, *note[4]; };
inline const Testi& testi() {
    static const Testi en = { "Bluetooth", "On", "Off", "Wi-Fi", "Connected", "Not connected", "Off", "Not changed",
        { "Wi-Fi is never touched.", "With Bluetooth off, wireless controllers", "and headphones disconnect. To turn it back on", "use attached Joy-Con or the touch screen." } };
    static const Testi it = { "Bluetooth", "Acceso", "Spento", "Wi-Fi", "Connesso", "Non connesso", "Spento", "Non cambiato",
        { "Il Wi-Fi non viene mai toccato.", "Col Bluetooth spento si scollegano controller", "e cuffie senza fili. Per riaccenderlo usa i", "Joy-Con agganciati o lo schermo touch." } };
    static const Testi fr = { "Bluetooth", "Activé", "Désactivé", "Wi-Fi", "Connecté", "Non connecté", "Désactivé", "Inchangé",
        { "Le Wi-Fi n'est jamais modifié.", "Sans Bluetooth, manettes et casques sans fil", "se déconnectent. Pour le réactiver, utilisez", "les Joy-Con attachés ou l'écran tactile." } };
    static const Testi de = { "Bluetooth", "Ein", "Aus", "WLAN", "Verbunden", "Nicht verbunden", "Aus", "Nicht geändert",
        { "Das WLAN bleibt unverändert.", "Ohne Bluetooth trennen sich kabellose", "Controller und Kopfhörer. Einschalten mit", "angesteckten Joy-Con oder Touchscreen." } };
    static const Testi es = { "Bluetooth", "Activado", "Desactivado", "Wi-Fi", "Conectado", "No conectado", "Desactivado", "Sin cambios",
        { "El Wi-Fi no se toca nunca.", "Sin Bluetooth se desconectan los mandos y", "auriculares inalámbricos. Para activarlo usa", "los Joy-Con acoplados o la pantalla táctil." } };
    static const Testi pt = { "Bluetooth", "Ligado", "Desligado", "Wi-Fi", "Ligado à rede", "Sem ligação", "Desligado", "Não alterado",
        { "O Wi-Fi nunca é alterado.", "Sem Bluetooth, comandos e auscultadores", "sem fios desligam-se. Para o ligar, use os", "Joy-Con acoplados ou o ecrã tátil." } };
    static const Testi nl = { "Bluetooth", "Aan", "Uit", "Wifi", "Verbonden", "Niet verbonden", "Uit", "Niet gewijzigd",
        { "De wifi wordt nooit aangepast.", "Zonder bluetooth verbreken draadloze", "controllers en koptelefoons. Weer aanzetten:", "bevestigde Joy-Con of het touchscreen." } };
    static const Testi* scelta = nullptr;
    if (!scelta) {
        u64 codice = 0; SetLanguage l = SetLanguage_ENUS;
        if (R_SUCCEEDED(setGetSystemLanguage(&codice))) setMakeLanguage(codice, &l);
        switch (l) {
            case SetLanguage_IT: scelta = &it; break;
            case SetLanguage_FR: case SetLanguage_FRCA: scelta = &fr; break;
            case SetLanguage_DE: scelta = &de; break;
            case SetLanguage_ES: case SetLanguage_ES419: scelta = &es; break;
            case SetLanguage_PT: case SetLanguage_PTBR: scelta = &pt; break;
            case SetLanguage_NL: scelta = &nl; break;
            default: scelta = &en;
        }
    }
    return *scelta;
}
