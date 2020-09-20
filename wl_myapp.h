#ifndef WL_MYAPP_H
#define WL_MYAPP_H

#include <SDL.h>
#include <vector>
#include "wx/menu.h"

// ----------------------------------------------------------------------------
// forward declarations
// ----------------------------------------------------------------------------

// Define a new application type
class MyApp : public wxApp
{
public:
    MyApp() {}

    // virtual wxApp methods
    virtual bool OnInit();
    virtual int OnExit();

private:
};

// Define a new frame type
class MyFrame : public wxFrame
{
public:
    MyFrame();

	void OnAbout(wxCommandEvent& event);

private:
    wxDECLARE_EVENT_TABLE();
};

#endif
