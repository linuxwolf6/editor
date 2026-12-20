#include "lw_command.h"
using namespace lwlib;

Command::Command()
{
	lwlib_Zero(priv);
}

void Command::addToEdit(Edit *edit)
{
	edit->addItem_string("key", priv.key, sizeof(priv.key));
	edit->addItem_bool("go", &priv.go);
	edit->addItem_enum("event", 
		(int *)&priv.event, lwlib_Keys_Event_Str, NULL,
		lwlib_Keys_Event_StrCount);
	edit->addItem_bool("mouseEnabled", &priv.mouseEnabled);
	edit->addItem_enum("mouseButton", 
		(int *)&priv.mouseButton, Mouse_Button_Str, NULL,
		Mouse_Button_StrCount);
	edit->addItem_enum("mouseEvent", 
		(int *)&priv.mouseEvent, Mouse_Event_Str, NULL,
		Mouse_Event_StrCount);
}

bool Command::pending()
{
	bool go;

	go = priv.go;
	if (go)
	{
		priv.go = false;
	}

	return go;
}

void Command::trigger()
{
	priv.go = true;
}

std::string Command::labelWithHotkey(const char *label) const
{
	const char key = priv.key.v[0];
	if ((((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z') ||
		(key >= '0' && key <= '9')) &&
		priv.key.v[1] == '\0') || std::string(priv.key.v) == "tab")
	{
		return std::string(label) + " (" + priv.key.v + ")";
	}
	return label;
}

std::string Command::inputHint() const
{
	std::string hint;
	if (priv.key.v[0])
	{
		hint = std::string("Key: ") + priv.key.v;
		if (priv.event == lwlib_Keys_Event(Down))
			hint += " (hold)";
		else if (priv.event == lwlib_Keys_Event(Released))
			hint += " (release)";
	}
	if (priv.mouseEnabled && priv.mouseButton >= Mouse_Button::Left &&
		priv.mouseButton < Mouse_Button::Max)
	{
		if (!hint.empty())
			hint += "\n";
		hint += std::string("Mouse: ") + Mouse_Button_Str[priv.mouseButton];
		if (priv.mouseEvent == Mouse_Event::Down)
			hint += " (hold)";
		else if (priv.mouseEvent == Mouse_Event::Released)
			hint += " (release)";
		else
			hint += " (click)";
	}
	return hint.empty() ? "No hotkey assigned" : hint;
}

void Command::processEvents(lwlib_Keys_t keys, Mouse_t mouse, bool processKeyboard)
{
	if (processKeyboard && lwlib_Keys_CheckEvent(keys, priv.key, priv.event))
	{
		priv.go = true;
	}

	if (priv.mouseEnabled)
	{
		if (mouse->checkButtonStatus(priv.mouseButton,
			priv.mouseEvent))
		{
			priv.go = true;
		}
	}
}
