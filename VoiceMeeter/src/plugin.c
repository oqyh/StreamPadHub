#include <stdint.h>
#include "../SDK/StreamPadKit.h"
#include "vm_commands.h"
#ifndef STREAM_PAD_TEST_DRIVER
#include "vm_remote.h"
#endif
#include "vm_gain.h"

static struct {
    uint64_t lastWrite;
    int writeSlot, writeFrom;
    unsigned writeRevision;
} pending;

static const char *pressToggle(SpPad *pad) {
    const char *check = sp_field(pad, "check");
    if (!*check) return "Enter a Mode 1 Check in Stream Pad.";

    uint64_t now = vmTime();
    if (pollVm(now) < 0) return "Open VoiceMeeter on the Stream Pad PC, then try again.";
    int state = vmEvaluate(check, readValue);
    if (state < 0) return "VoiceMeeter could not read Mode 1 Check. Verify the strip, bus and parameter names.";
    if (pending.lastWrite && pending.writeRevision == sp_revision(pad) &&
        pending.writeSlot == sp_slot(pad) && pending.writeFrom == state &&
        now - pending.lastWrite < 400)
        return "Waiting for VoiceMeeter to apply the previous press.";

    const char *script = sp_field(pad, state ? "off" : "on");
    if (!*script) return state ? "Enter a Mode 2 Key Press in Stream Pad." : "Enter a Mode 1 Key Press in Stream Pad.";
    if (vmEvaluate(script, readValue) < 0) return "VoiceMeeter could not read a Key Press parameter. Check the assignments in Stream Pad.";
    if (!writeValues(script)) return "VoiceMeeter could not apply the Key Press.";

    pending.lastWrite = now;
    pending.writeSlot = sp_slot(pad);
    pending.writeRevision = sp_revision(pad);
    pending.writeFrom = state;

    sp_set_result_state(pad, state ? SP_OFF : SP_ON);
    sp_message(pad, state ? "OFF command sent" : "ON command sent");
    return NULL;
}

static const char *toggleEvent(SpPad *pad) {
    if (sp_event(pad) == SP_VALIDATE) {
        const char *keys[] = {"check", "on", "off"};
        for (int i = 0; i < 3; ++i) {
            const char *script = sp_field(pad, keys[i]);
            if (*script && vmEvaluate(script, NULL) < 0)
                return "Use numeric Strip or Bus assignments separated by semicolons, e.g. Strip[3].A2 = 1.";
        }
        return NULL;
    }
    if (sp_reading(pad)) {
        int state = SP_UNAVAILABLE;
        if (pollVm(vmTime()) >= 0) state = vmEvaluate(sp_field(pad, "check"), readValue);
        sp_set_state(pad, state);
        return NULL;
    }
    if (sp_pressed(pad, NULL) || sp_held(pad)) return pressToggle(pad);
    return "Unsupported toggle event.";
}

static void voiceMeeter(SpPad *pad) {
    unsigned event = sp_event(pad);
    if (event == SP_LOAD) return;
    if (event == SP_IDLE || event == SP_UNLOAD) {
        vmShutdown();
        memset(&pending, 0, sizeof(pending));
        return;
    }
    if (!pad->event->value) {
        sp_error(pad, "VoiceMeeter pad settings are unavailable.");
        return;
    }

    const char *error;
    if (sp_is_action(pad, "toggle")) error = toggleEvent(pad);
    else if (sp_is_action(pad, "gain")) error = gainEvent(pad);
    else error = "Unknown VoiceMeeter action.";
    if (error) sp_error(pad, error);
}

SP_PLUGIN_ALL(voiceMeeter)
