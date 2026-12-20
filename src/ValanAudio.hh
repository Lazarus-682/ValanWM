#ifndef VALANAUDIO_HH
#define VALANAUDIO_HH

#include <pulse/pulseaudio.h>
#include <string>
#include <vector>

#include "ToolbarItem.hh"
#include "FbTk/Font.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/Timer.hh"
#include "FbMenu.hh"

class BScreen;
class ValanAudio : public ToolbarItem, public FbTk::EventHandler {
  public:
    unsigned int preferredThickness() const override {
        return 96;
    }
    explicit ValanAudio(const FbTk::FbWindow &parent, BScreen &screen);
    ~ValanAudio();

    void move(int x, int y) override;
    void resize(unsigned int w, unsigned int h) override;
    void moveResize(int x, int y, unsigned int w, unsigned int h) override;

    void show() override;
    void hide() override;
    bool ownsWindow(Window win) const {
        return m_window.window() == win;
    }

    unsigned int width() const override;
    unsigned int preferredWidth() const override;
    unsigned int preferredHeight(unsigned int thickness) const override;
    unsigned int height() const override;
    unsigned int borderWidth() const override;

    void renderTheme(int alpha) override;
    void parentMoved() override;
    void updateSizing() override;

    void exposeEvent(XExposeEvent &event) override;
    void buttonPressEvent(XButtonEvent &event) override;

  private:
    struct AudioSink {
        std::string name;
        std::string description;
    };

    static void moveSinkInputCallback(pa_context *, const pa_sink_input_info *,
                                      int, void *);

    void moveAudioStreams();

    class SelectSinkCommand;

    static void sinkListCallback(pa_context *, const pa_sink_info *, int,
                                 void *);

    static void selectSinkCallback(pa_context *, int, void *);

    void requestSinkList();
    void rebuildAudioMenu();
    void selectSink(const std::string &name);

    std::vector<AudioSink> m_sinks;
    std::vector<AudioSink> m_pending_sinks;

    bool m_sink_list_pending = false;
    bool m_sink_list_refresh = true;
    static void stateCallback(pa_context *, void *);
    static void serverCallback(pa_context *, const pa_server_info *, void *);

    static void sinkCallback(pa_context *, const pa_sink_info *, int, void *);

    static void subscriptionCallback(pa_context *, pa_subscription_event_type_t,
                                     uint32_t, void *);

    void connectAudio();
    void disconnectAudio();
    void updateAudio();
    void requestStatus();
    void changeVolume(int delta);
    void toggleMute();
    void redraw();
    void showAudioMenu(int x, int y);
    BScreen &m_screen;
    FbMenu m_audio_menu;
    FbTk::FbWindow m_window;
    FbTk::Timer m_timer;

    Display *m_display;
    GC m_gc;
    FbTk::Font m_status_font{nullptr};
    bool m_status_loaded = false;

    unsigned long m_black;
    unsigned long m_gold;
    unsigned long m_gray;
    unsigned long m_red;

    pa_mainloop *m_loop = nullptr;
    pa_context *m_context = nullptr;

    std::string m_sink_name;
    std::string m_description;

    pa_cvolume m_volume;

    bool m_ready = false;
    bool m_have_sink = false;
    bool m_muted = false;
    bool m_visible = false;
    bool m_refresh = false;
    bool m_query_pending = false;

    uint64_t m_last_connect = 0;
    uint64_t m_volume_generation = 0;
    uint64_t m_query_generation = 0;
};

#endif