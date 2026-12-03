#include "Focus.hpp"
#include "cosmic-toplevel-info.h"
#include <QSocketNotifier>
#include <algorithm>
#include <map>
#include <string>

struct Focus::Connection {
    struct Window {
        std::string id;
        bool active = false, target = false;
    };
    using Handle = zcosmic_toplevel_handle_v1;
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    zcosmic_toplevel_info_v1 *info = nullptr;
    uint32_t global = 0;
    bool ready = false;
    std::map<Handle *, Window> windows;
    std::unique_ptr<QSocketNotifier> notifier;
    std::function<void()> changed;
    static Connection &self(void *data) { return *static_cast<Connection *>(data); }
    static void added(void *data, zcosmic_toplevel_info_v1 *, Handle *h) {
        self(data).windows.emplace(h, Window{});
        static const zcosmic_toplevel_handle_v1_listener listener{
            [](void *d, Handle *h) {
                self(d).windows.erase(h);
                zcosmic_toplevel_handle_v1_destroy(h);
                self(d).changed();
            },
            [](void *d, Handle *h) {
                auto &w = self(d).windows.at(h);
                w.target = w.active && w.id == "org.vinegarhq.Sober";
                self(d).changed();
            },
            [](void *, Handle *, const char *) {},
            [](void *d, Handle *h, const char *id) { self(d).windows.at(h).id = id; },
            [](void *, Handle *, wl_output *) {},
            [](void *, Handle *, wl_output *) {},
            [](void *, Handle *, zcosmic_workspace_handle_v1 *) {},
            [](void *, Handle *, zcosmic_workspace_handle_v1 *) {},
            [](void *d, Handle *h, wl_array *a) {
                auto *values = static_cast<uint32_t *>(a->data);
                bool active = false;
                for (size_t i = 0; i < a->size / sizeof(*values); ++i)
                    active |= values[i] == ZCOSMIC_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED;
                self(d).windows.at(h).active = active;
            }};
        zcosmic_toplevel_handle_v1_add_listener(h, &listener, data);
    }
    explicit Connection(std::function<void()> callback) : changed(std::move(callback)) {
        display = wl_display_connect(nullptr);
        if (!display)
            return;
        registry = wl_display_get_registry(display);
        static const wl_registry_listener registryListener{
            [](void *d, wl_registry *r, uint32_t name, const char *interface, uint32_t) {
                auto &c = self(d);
                if (std::string_view(interface) != "zcosmic_toplevel_info_v1" || c.info)
                    return;
                c.global = name;
                c.info = static_cast<zcosmic_toplevel_info_v1 *>(
                    wl_registry_bind(r, name, &zcosmic_toplevel_info_v1_interface, 1));
                static const zcosmic_toplevel_info_v1_listener listener{added, [](void *d, auto *) {
                                                                            self(d).ready = false;
                                                                            self(d).changed();
                                                                        }};
                zcosmic_toplevel_info_v1_add_listener(c.info, &listener, d);
            },
            [](void *d, wl_registry *, uint32_t name) {
                if (self(d).global == name) {
                    self(d).ready = false;
                    self(d).changed();
                }
            }};
        wl_registry_add_listener(registry, &registryListener, this);
        if (wl_display_roundtrip(display) < 0 || !info || wl_display_roundtrip(display) < 0)
            return;
        ready = true;
        notifier = std::make_unique<QSocketNotifier>(wl_display_get_fd(display), QSocketNotifier::Read);
        QObject::connect(notifier.get(), &QSocketNotifier::activated, [this] {
            if (wl_display_dispatch(display) < 0) {
                ready = false;
                notifier->setEnabled(false);
                changed();
            } else
                wl_display_flush(display);
        });
    }
    ~Connection() {
        notifier.reset();
        for (auto &[h, w] : windows)
            zcosmic_toplevel_handle_v1_destroy(h);
        if (info)
            zcosmic_toplevel_info_v1_destroy(info);
        if (registry)
            wl_registry_destroy(registry);
        if (display)
            wl_display_disconnect(display);
    }
};
Focus::Focus(std::function<void()> f) : connection(std::make_unique<Connection>(std::move(f))) {}
Focus::~Focus() = default;
bool Focus::available() const { return connection && connection->ready; }
bool Focus::sober() const {
    return available() &&
           std::ranges::any_of(connection->windows, [](auto &item) { return item.second.target; });
}

bool Focus::hasSoberWindow() const {
    return available() && std::ranges::any_of(connection->windows, [](const auto &item) {
               return item.second.id == "org.vinegarhq.Sober";
           });
}
