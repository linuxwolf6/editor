#ifndef WL_MYAPP_H
#define WL_MYAPP_H

#include <SDL.h>
#include <vector>
#include "wx/glcanvas.h"
#include "wx/menu.h"
#include "uwefdoc.h"

// ----------------------------------------------------------------------------
// forward declarations
// ----------------------------------------------------------------------------

enum class ED_ToolID: unsigned int;

// ----------------------------------------------------------------------------
// main header
// ----------------------------------------------------------------------------

// the rendering context used by all GL canvases
class TestGLContext : public wxGLContext
{
public:
    TestGLContext(wxGLCanvas *canvas);

    // render the cube showing it at given angles
    void DrawRotatedCube(float xangle, float yangle);

private:
    // textures for the cube faces
    GLuint m_textures[6];
};

// Define a new application type
class MyApp : public wxApp
{
public:
    MyApp() { m_glContext = NULL; }

    // Returns the shared context used by all frames and sets it as current for
    // the given canvas.
    TestGLContext& GetContext(wxGLCanvas *canvas);

    // virtual wxApp methods
    virtual bool OnInit();
    virtual int OnExit();

private:
    bool ValidateConfig(UwefDoc::Document &res);

    // the GL context we use for all our mono rendering windows
    TestGLContext *m_glContext;
};

class TestGLCanvas;

// Define a new frame type
class MyFrame : public wxFrame
{
public:
    MyFrame();

    void FlushToolWxEvents();
    void HandleToolWxEvent(int id);

private:
    void OnWolfRefresh(wxCommandEvent& event);
    void OnClose(wxCommandEvent& event);
    void OnNewWindow(wxCommandEvent& event);
    void OnToolLeftClick(wxCommandEvent& event);
    void OnPropertySheet(wxCommandEvent& event);
    void OnResetConfig(wxCommandEvent& event);
    void OnTileModeToggle(wxCommandEvent &event, int n);
    void OnNorthToggle(wxCommandEvent &event);
    void OnSouthToggle(wxCommandEvent &event);
    void OnEastToggle(wxCommandEvent &event);
    void OnWestToggle(wxCommandEvent &event);
    void OnView3DControl(int n);
    void OnView3DNorth(wxCommandEvent &event);
    void OnView3DSouth(wxCommandEvent &event);
    void OnView3DEast(wxCommandEvent &event);
    void OnView3DWest(wxCommandEvent &event);
    void OnIdle(wxIdleEvent &event);
    void OnYankmodeChoice(wxCommandEvent& event);
    void OnPickermodeChoice(wxCommandEvent& event);
    void OnUpdateUI(wxUpdateUIEvent& event);
    void OnNextClick(wxCommandEvent&);
    void OnPrevClick(wxCommandEvent&);
    void OnPaint(wxPaintEvent&);
    void OnResize(wxSizeEvent& event);
    void OnContextMenu(wxContextMenuEvent& event);

    void PopulateToolbar(wxToolBarBase* toolBar, int rows);
    void DrawCustomBitmap(wxDC& dc, lwlib::Img* p_img);
    void ShowContextMenu(const wxPoint& pos);

    wxToggleButton *m_tilemode_tb_north;
    wxToggleButton *m_tilemode_tb_south;
    wxToggleButton *m_tilemode_tb_east;
    wxToggleButton *m_tilemode_tb_west;
    TestGLCanvas *m_glcanvas;
    wxChoice *m_yankmode_choice;
    wxChoice *m_pickermode_choice;
    std::map< int, bool > m_ui_enabled;
    std::map< int, bool > m_ui_toggled;
    wxToolBar* m_toolbar;
    wxToolBarToolBase *m_yankmode_tb_tool;
    wxStaticBox* m_tilemode_staticbox;
    wxStaticBox* m_view3d_staticbox;
    wxToolBar *m_tbar;
    bool m_glcanvas_noidlefocus;
    std::map< int, wxToolBarToolBase * > m_tb_tools;
    wxSizerItem* m_image_spacer;
    lwlib::Img* m_custom_img;
    wxStaticText* m_tilename_st;

    wxDECLARE_EVENT_TABLE();
};

class TestGLCanvas : public wxGLCanvas
{
public:
    TestGLCanvas(MyFrame *parent, int *attribList, bool& noidlefocus);

private:
    enum class KeyDir
    {
        UP,
        DOWN,
    };

    void OnPaint(wxPaintEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnKeyUp(wxKeyEvent& event);
    void OnChar(wxKeyEvent& event);
    void OnSetFocus(wxFocusEvent& event);
    void OnKillFocus(wxFocusEvent& event);
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnMouseWheel(wxMouseEvent &event);
    void OnKeyChange(wxKeyEvent& event, KeyDir dir);

    void FlushToolWxEvents();

    MyFrame& m_parent;
    bool& m_noidlefocus;
    ED_ToolID m_last_click_toolid;

    wxDECLARE_EVENT_TABLE();
};

enum
{
    //NEW_STEREO_WINDOW = wxID_HIGHEST + 1
};

#endif
