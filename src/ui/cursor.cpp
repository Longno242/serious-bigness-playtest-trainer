#include "ui/cursor.hpp"

#include "core/logger.hpp"
#include "game/offsets.hpp"
#include "il2cpp/helpers.hpp"
#include "il2cpp/resolver.hpp"
#include "ui/overlay.hpp"

namespace il2cpp_base::ui::cursor {
namespace {

constexpr int kLockNone = 0;

il2cpp::Method* set_lock = nullptr;
il2cpp::Method* get_lock = nullptr;
il2cpp::Method* set_visible = nullptr;

int game_lock = kLockNone;
bool forcing = false;

bool active() {
    return overlay::menu_open() && options().unlock_cursor;
}

il2cpp::Class* find_cursor_class() {
    for (const char* module : { "UnityEngine.CoreModule.dll", "UnityEngine.dll" }) {
        if (il2cpp::Image* image = il2cpp::image(module)) {
            if (il2cpp::Class* klass = image->klass("Cursor", "UnityEngine")) {
                return klass;
            }
        }
    }
    return nullptr;
}

il2cpp::Method* usable(il2cpp::Class* klass, std::uint64_t rva, int args) {
    il2cpp::Method* method = il2cpp::method_by_rva(klass, rva, args);
    return method && method->address() ? method : nullptr;
}

int read_lock() {
    if (!get_lock) {
        return kLockNone;
    }
    void* boxed = get_lock->invoke(nullptr);
    return boxed ? il2cpp::unbox<int>(boxed) : kLockNone;
}

void write_lock(int state) {
    if (!set_lock) {
        return;
    }
    void* args[] = { &state };
    set_lock->invoke(nullptr, args);
}

void write_visible(bool visible) {
    if (!set_visible) {
        return;
    }
    void* args[] = { &visible };
    set_visible->invoke(nullptr, args);
}

} // namespace

void install() {
    il2cpp::Class* klass = find_cursor_class();
    if (!klass) {
        LOG_WARN("Cursor", "UnityEngine.Cursor not found, cursor unlock disabled");
        return;
    }

    set_lock = usable(klass, game::offsets::unity::cursor_set_lock_state, 1);
    get_lock = usable(klass, game::offsets::unity::cursor_get_lock_state, 0);
    set_visible = usable(klass, game::offsets::unity::cursor_set_visible, 1);
    if (!set_lock || !get_lock || !set_visible) {
        set_lock = nullptr;
        get_lock = nullptr;
        set_visible = nullptr;
        LOG_WARN("Cursor", "Cursor accessors not found, cursor unlock disabled");
        return;
    }

    // Unity 6000 in this game exports visible as write-only. Unlock still works through set_visible.
    game_lock = read_lock();
    LOG_INFO("Cursor", "unlock ready");
}

void update() {
    if (!set_lock) {
        return;
    }

    if (active()) {
        if (!forcing) {
            game_lock = read_lock();
            forcing = true;
        }
        if (read_lock() != kLockNone) {
            write_lock(kLockNone);
        }
        write_visible(true);
    } else if (forcing) {
        forcing = false;
        write_lock(game_lock);
    }
}

} // namespace il2cpp_base::ui::cursor
