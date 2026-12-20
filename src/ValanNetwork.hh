#ifndef VALANNETWORK_HH
#define VALANNETWORK_HH

#include <NetworkManager.h>
#include <vector>
#include <memory>
#include "ToolbarItem.hh"
#include "FbTk/Font.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/Timer.hh"

class ValanNetwork : public ToolbarItem, public FbTk::EventHandler {
  public:
    // Complete pending network shutdowns at application exit.
    static void finishPending();
    unsigned int preferredThickness() const override {
        return 96;
    }
    explicit ValanNetwork(const FbTk::FbWindow &parent);
    ~ValanNetwork();

    void move(int x, int y) override;
    void resize(unsigned int w, unsigned int h) override;

    void moveResize(int x, int y, unsigned int w, unsigned int h) override;

    void show() override;
    void hide() override;

    unsigned int width() const override;
    unsigned int preferredWidth() const override;
    unsigned int preferredHeight(unsigned int thickness) const override;
    unsigned int height() const override;
    unsigned int borderWidth() const override;

    void renderTheme(int alpha) override;
    void parentMoved() override;
    void updateSizing() override;

    void exposeEvent(XExposeEvent &event) override;

  private:
    struct ShutdownState;
    static std::vector<std::unique_ptr<ShutdownState>>
        s_pending_shutdowns;

    static FbTk::Timer &shutdownTimer();
    static void shutdownReady(
        GObject *source,
        GAsyncResult *result,
        gpointer data);

    static void processPending();
    struct AsyncState;
    struct ConnectivityState;

    static void connectivityReady(GObject *source, GAsyncResult *result,
                                  gpointer data);

    void checkConnectivity();
    static void clientReady(GObject *source, GAsyncResult *result,
                            gpointer data);

    void updateNetwork();
    void redraw();

    FbTk::FbWindow m_window;
    FbTk::Timer m_timer;

    Display *m_display;
    GC m_gc;
    FbTk::Font m_status_font{nullptr};
    bool m_status_loaded = false;

    unsigned long m_black;
    unsigned long m_gold;
    unsigned long m_green;
    unsigned long m_gray;
    unsigned long m_red;

    GMainContext *m_context;
    GCancellable *m_cancel;
    AsyncState *m_async;

    NMClient *m_client;
    bool m_client_initialized = false;

    bool m_ethernet;
    bool m_wifi;
    bool m_wifi_enabled;
    bool m_internet;
    bool m_ready;
    bool m_visible;

    unsigned int m_strength;
    ConnectivityState *m_connectivity_async = nullptr;

    uint64_t m_last_connectivity_check = 0;

    bool m_connectivity_available = false;
};

#endif