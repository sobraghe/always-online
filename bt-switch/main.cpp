// BT Switch: accende e spegne solo il Bluetooth, lasciando stare il Wi-Fi.
#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include "radio.h"
#include "lingue.hpp"

class Pannello : public tsl::Gui {
    tsl::elm::ToggleListItem* m_bt = nullptr;
    tsl::elm::ListItem* m_wifi = nullptr;
    int m_fotogrammi = 0;

    void aggiorna() {
        const Testi& t = testi();
        bool on = false;
        if (R_SUCCEEDED(bt_leggi(&on)) && on != m_bt->getState()) m_bt->setState(on);
        switch (wifi_leggi()) {
            case WIFI_CONNESSO: m_wifi->setValue(t.connesso); break;
            case WIFI_ACCESO:   m_wifi->setValue(t.non_connesso, true); break;
            case WIFI_SPENTO:   m_wifi->setValue(t.spento, true); break;
            default:            m_wifi->setValue("-", true);
        }
    }
public:
    virtual tsl::elm::Element* createUI() override {
        const Testi& t = testi();
        auto frame = new tsl::elm::OverlayFrame("BT Switch", "1.0.0");
        auto lista = new tsl::elm::List();
        bool on = true; bt_leggi(&on);
        m_bt = new tsl::elm::ToggleListItem(t.bt, on, t.si, t.no);
        m_bt->setStateChangedListener([this](bool acceso) {
            const Result rc = bt_imposta(acceso);
            if (R_FAILED(rc)) {
                m_bt->setState(!acceso);
                char v[48]; snprintf(v, sizeof v, "%s 0x%X", testi().errore, rc); m_bt->setValue(v, true);
                m_fotogrammi = -240;   // lascia leggere l'errore per qualche secondo
            }
        });
        lista->addItem(m_bt);
        m_wifi = new tsl::elm::ListItem(t.wifi); lista->addItem(m_wifi);
        lista->addItem(new tsl::elm::CustomDrawer([](tsl::gfx::Renderer* r, s32 x, s32 y, s32, s32) {
            for (int i = 0; i < 4; i++) r->drawString(testi().note[i], false, x + 5, y + 40 + i * 26, 17, r->a(tsl::style::color::ColorDescription));
        }), 160);
        frame->setContent(lista); aggiorna();
        return frame;
    }
    virtual void update() override {
        if (++m_fotogrammi < 60) return;
        m_fotogrammi = 0; aggiorna();
    }
};

class Overlay : public tsl::Overlay {
public:
    virtual void initServices() override { btmsysInitialize(); nifmInitialize(NifmServiceType_User); setInitialize(); }
    virtual void exitServices() override { setExit(); nifmExit(); btmsysExit(); }
    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<Pannello>(); }
};

int main(int argc, char** argv) { return tsl::loop<Overlay>(argc, argv); }
