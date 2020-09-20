#ifndef WL_MYAPP_H
#define WL_MYAPP_H

#include <vector>
#include "wx/glcanvas.h"
#include "wx/menu.h"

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
    bool ValidateConfig();

    // the GL context we use for all our mono rendering windows
    TestGLContext *m_glContext;
};

class TestGLCanvas;

class MyFrame;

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

#endif
