#ifndef LW_COMMAND_H
#define LW_COMMAND_H

#include <string>

#include "lw_edit.h"
#include "lw_keys.h"
#include "lw_mouse.h"
#include "vec.h"

namespace lwlib
{
class Command {
    struct
    {
        lwlib_String_t key;
        bool go;
        lwlib_Keys_Event_t event;
        bool mouseEnabled;
        Mouse_Button::e mouseButton;
        Mouse_Event::e mouseEvent;
    } priv;

public:
    Command();

    explicit Command(lwlib_String_t key, lwlib_Keys_Event_t event)
    {
        lwlib_Zero(priv);
        lwlib_StrCopy(priv.key, key);
        priv.event = event;
    }

    void addToEdit(Edit *edit);

    bool pending();

    void trigger();

    // Describe the current configurable keyboard and mouse bindings.
    std::string inputHint() const;

    // Append an unmodified single-character or Tab hotkey to a UI label.
    std::string labelWithHotkey(const char *label) const;

    void reset();

    void processEvents(lwlib_Keys_t keys, Mouse_t mouse, bool processKeyboard = true);
};

typedef Command *CommandPtr_t;
typedef vec_t(CommandPtr_t) CommandPtrVec_t;

}  // namespace lwlib

#endif
