// The builtins of Parfait Remake that Majikoi A's VM does not have (parfait_remake.h; id here = the script's + 0x400).
// Most of them are an older game's function that Majikoi A had dropped.
#include "opcodes.h"
#include "parfait_remake.h"
#include "script_vm.h"
#include "vm/script_vm_shared.h"

#include <algorithm>

namespace nexas {

bool ScriptVm::call_builtin_parfait_remake(const ScriptProgram& prog, uint32_t id, int argc, VmWait& wait) {
    argc = std::min(argc, static_cast<int>(args_.size()));
    std::vector<Arg> args(args_.end() - argc, args_.end());
    args_.resize(args_.size() - argc);
    auto I = [&](int i) { return i < argc ? args[i].value : 0; };
    auto S = [&](int i) -> const std::string& {
        static const std::string empty;
        return i < argc && args[i].is_string ? resolve_str(prog, args[i].value) : empty;
    };
    auto majikoi = [&](uint32_t to) { return call_builtin_majikoi(prog, to, args, wait); };
    auto majikoi_s = [&](uint32_t to) {
        args_.insert(args_.end(), args.begin(), args.end());
        return call_builtin_majikoi_s(prog, to, static_cast<int>(args.size()), wait);
    };

    r_[0] = 0;
    switch (id) {
    case 0x409: return majikoi(builtin::GetDate); // the title's picture is one of day or night
    case 0x43f: return majikoi(builtin::ShowCursor);
    case 0x440: return majikoi(builtin::HideCursor);
    case 0x44f: // the number of the event that plays, for the event list and the save's text
        scene_.event_id = I(0);
        break;
    case 0x450: r_[0] = scene_.event_id; break;
    case 0x451: r_[0] = event_extra ? event_extra(I(0)) : -1; break;     // where the event happens (Event.dat column 6)
    case 0x452: r_[0] = event_char ? event_char(I(0), I(1)) : -1; break; // who is in it (from column 7 on)
    case 0x453: scene_.event_name = S(0); break;
    case 0x454: // (x, y, Event.dat row): the event's place and title beside the event list's button
        scene_.aozora_event_chip_x = I(0);
        scene_.aozora_event_chip_y = I(1);
        scene_.aozora_event_chip = I(2);
        break;
    case 0x455: scene_.aozora_event_chip = -1; break;
    case 0x46d: scene_.clear_message(); break; // the text goes, the window stays
    case 0x46e: // 0x5e28d0: a line shown without waiting now waits for the click
        if (scene_.message.text.empty()) break;
        scene_.message.end = MessageEnd::Click;
        wait = {WaitKind::Click, 0, 0, true};
        return true;
    case 0x47f: return majikoi(builtin::BackgroundZoom); // (time, x %, y %, centre x, y, wait)
    case 0x48c: case 0x48d: // 0x5f3f40, 0x5f4030: the background picture's width, height
        if (background_size) r_[0] = id == 0x48c ? background_size().first : background_size().second;
        break;
    // 0x5f3af0 (time, value %, wait): the background's blit 0x10, from full to the value.
    case 0x481: return majikoi(builtin::BackgroundDarken);
    case 0x490: return majikoi(builtin::Transition0bc); // white fades (time, no wait)
    case 0x491: return majikoi(builtin::Transition0bd);
    // The same zoomed (time, x %, y %, centre x, y, no wait): Majikoi S's have an angle after the time.
    case 0x495: case 0x496: case 0x497: case 0x498:
        args.insert(args.begin() + std::min(argc, 1), Arg{});
        return majikoi_s(id == 0x495 ? 0x087 : id == 0x496 ? 0x088 : id == 0x497 ? 0x089 : 0x08a);
    // From one zoom to another (time, 2 x (x %, y %, centre x, y), no wait), with two angles there.
    case 0x49b:
        if (argc < 9) break;
        args.insert(args.begin() + 5, Arg{});
        args.insert(args.begin() + 1, Arg{});
        return majikoi_s(0x08d);
    // Rule fades (time, Rule%02d.fil, no wait).
    case 0x4b8: return majikoi(builtin::TransitionE2);
    case 0x4b9: return majikoi(builtin::TransitionE3);
    case 0x4ba: return majikoi(builtin::TransitionE4);
    case 0x4bb: return majikoi(builtin::TransitionE5);
    case 0x4c7: return majikoi(builtin::WaitTransition);
    case 0x4fb: r_[0] = static_cast<int>(-scene_.screen.dy); break; // 0x5dbb60: how far the screen is scrolled down
    // Eight characters each, 99999 = none, below 0 = all: whose face the message window shows (0x5dbd50).
    case 0x53b: case 0x53c:
        for (int i = 0; i < argc; ++i) {
            if (I(i) == 99999) continue;
            const int who = std::max(I(i), -1);
            if (id == 0x53c) scene_.hidden_faces.insert(who);
            else if (who < 0) scene_.hidden_faces.clear();
            else scene_.hidden_faces.erase(who);
        }
        break;
    // 0x5e40c0 (layer, file, animation, step, x, y, flags): one picture of an animation, standing still.
    case 0x53f: {
        const int step = I(3);
        if (argc > 3) args.erase(args.begin() + 3);
        const bool waits = majikoi(builtin::ShowSpm);
        if (auto it = scene_.images.find(I(0)); it != scene_.images.end()) it->second.step = step;
        return waits;
    }
    case 0x54f: return majikoi(builtin::ScaleLayer2);
    case 0x57c: return majikoi(builtin::WaitLayerFade);
    case 0x5a0: case 0x5a3: break; // deletes an object of a kind no script makes
    case 0x5a8: r_[0] = 0; break; // the plane drawn to: there is one only, no script makes another
    case 0x5ae: { // (row, time): the track gives way to another
        std::vector<Arg> play(7, Arg{});
        play[0] = args.empty() ? Arg{-1, false} : args[0];
        play[1].value = I(1);
        play[2].value = play[4].value = 100;
        current_bgm_row_ = play[0].value;
        args = std::move(play);
        return majikoi_s(0x17e);
    }
    case 0x5b7: return majikoi_s(0x189);              // (name, volume, pan, speed, wait)
    case 0x5b8: return majikoi(builtin::PlaySeChannel); // (channel, name, volume, pan, speed, once)
    case 0x5bf: return majikoi(builtin::WaitSe);
    case 0x5d2: { // 0x59e530 (what for, character): -1 the settings' character, -2 any
        const std::string name = system_voice_file ? system_voice_file(I(0), argc > 1 ? I(1) : -1) : std::string();
        if (!name.empty()) scene_.pending_audio.push_back({AudioKind::SystemVoice, 0, true, name, 100, false, 0});
        break;
    }
    default:
        ++unhandled_[id];
        break;
    }
    return false;
}

} // namespace nexas
