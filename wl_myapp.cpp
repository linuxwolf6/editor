// WL_MYAPP.C

#include <algorithm>
#include <iterator>
#include <map>
#include <ctype.h>

// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#ifdef __BORLANDC__
#pragma hdrstop
#endif

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#if !wxUSE_GLCANVAS
    #error "OpenGL required: set wxUSE_GLCANVAS to 1 and rebuild the library"
#endif

#include "wl_myapp.h"

#ifndef wxHAS_IMAGES_IN_RESOURCES
    #include "sample.xpm"
#endif

#include "wl_def.h"

// ----------------------------------------------------------------------------
// constants
// ----------------------------------------------------------------------------

// control ids
enum
{
    //SpinTimer = wxID_HIGHEST + 1
};

// ----------------------------------------------------------------------------
// helper functions
// ----------------------------------------------------------------------------

static void CheckGLError()
{
    GLenum errLast = GL_NO_ERROR;

    for ( ;; )
    {
        GLenum err = glGetError();
        if ( err == GL_NO_ERROR )
            return;

        // normally the error is reset by the call to glGetError() but if
        // glGetError() itself returns an error, we risk looping forever here
        // so check that we get a different error than the last time
        if ( err == errLast )
        {
            wxLogError(wxT("OpenGL error state couldn't be reset."));
            return;
        }

        errLast = err;

        wxLogError(wxT("OpenGL error %d"), err);
    }
}

// ============================================================================
// implementation
// ============================================================================

// ----------------------------------------------------------------------------
// TestGLContext
// ----------------------------------------------------------------------------

TestGLContext::TestGLContext(wxGLCanvas *canvas)
             : wxGLContext(canvas)
{
    SetCurrent(*canvas);

    WolfInit( wxTheApp->argc, wxTheApp->argv );

    CheckGLError();
}

// ----------------------------------------------------------------------------
// MyApp: the application object
// ----------------------------------------------------------------------------

IMPLEMENT_APP(MyApp)

bool MyApp::OnInit()
{
    if ( !wxApp::OnInit() )
        return false;

    new MyFrame();

    return true;
}

int MyApp::OnExit()
{
    delete m_glContext;

    return wxApp::OnExit();
}

TestGLContext& MyApp::GetContext(wxGLCanvas *canvas)
{
    TestGLContext *glContext;
    if ( !m_glContext )
    {
        // Create the OpenGL context for the first mono window which needs it:
        // subsequently created windows will all share the same context.
        m_glContext = new TestGLContext(canvas);
    }
    glContext = m_glContext;

    glContext->SetCurrent(*canvas);
    return *glContext;
}

// ----------------------------------------------------------------------------
// TestGLCanvas
// ----------------------------------------------------------------------------

wxBEGIN_EVENT_TABLE(TestGLCanvas, wxGLCanvas)
    EVT_PAINT(TestGLCanvas::OnPaint)
    EVT_KEY_DOWN(TestGLCanvas::OnKeyDown)
    EVT_KEY_UP(TestGLCanvas::OnKeyUp)
    EVT_SET_FOCUS(TestGLCanvas::OnSetFocus)
    //EVT_CHAR(TestGLCanvas::OnChar)
wxEND_EVENT_TABLE()

TestGLCanvas::TestGLCanvas(wxWindow *parent, int *attribList)
    // With perspective OpenGL graphics, the wxFULL_REPAINT_ON_RESIZE style
    // flag should always be set, because even making the canvas smaller should
    // be followed by a paint event that updates the entire canvas with new
    // viewport settings.
    : wxGLCanvas(parent, wxID_ANY, attribList,
                 wxDefaultPosition, wxDefaultSize,
                 wxFULL_REPAINT_ON_RESIZE)
{
}

void TestGLCanvas::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    // This is required even though dc is not used otherwise.
    wxPaintDC dc(this);

    // Set the OpenGL viewport according to the client size of this canvas.
    // This is done here rather than in a wxSizeEvent handler because our
    // OpenGL rendering context (and thus viewport setting) is used with
    // multiple canvases: If we updated the viewport in the wxSizeEvent
    // handler, changing the size of one canvas causes a viewport setting that
    // is wrong when next another canvas is repainted.
    const wxSize ClientSize = GetClientSize();

    TestGLContext& canvas = wxGetApp().GetContext(this);
    //glViewport(0, 0, ClientSize.x, ClientSize.y);
    WolfResizeCanvas (ClientSize.x, ClientSize.y);

    // Render the graphics and swap the buffers.
    WolfPaint ();
    SwapBuffers();
}

void TestGLCanvas::OnKeyChange(wxKeyEvent& event, KeyDir dir)
{
    using KeyEvent = std::pair<int, KeyDir>;
    auto kev = KeyEvent{event.GetKeyCode(), dir};

    auto to_sdl = [](auto kev)
    {
        auto keycode = kev.first;
        auto dir = kev.second;

        SDLKey sdl_sym = SDLK_UNKNOWN;

        static const std::map<wxKeyCode, SDLKey> m =
        {
            { WXK_LEFT, SDLK_LEFT },
            { WXK_UP, SDLK_UP },
            { WXK_RIGHT, SDLK_RIGHT },
            { WXK_DOWN, SDLK_DOWN },
            { WXK_SHIFT, SDLK_LSHIFT },
            { WXK_ALT, SDLK_LALT },
            { WXK_CONTROL, SDLK_LCTRL },
            { WXK_END, SDLK_END },
            { WXK_HOME, SDLK_HOME },
            { WXK_MULTIPLY, SDLK_ASTERISK },
            { WXK_ADD, SDLK_PLUS },
            { WXK_SUBTRACT, SDLK_MINUS },
            { WXK_DECIMAL, SDLK_PERIOD },
            { WXK_DIVIDE, SDLK_SLASH },
            { WXK_BACK, SDLK_BACKSPACE },
            { WXK_TAB, SDLK_TAB },
            { WXK_RETURN, SDLK_RETURN },
            { WXK_ESCAPE, SDLK_ESCAPE },
            { WXK_SPACE, SDLK_SPACE },
            { WXK_DELETE, SDLK_DELETE },
            { WXK_PAGEUP, SDLK_PAGEUP },
            { WXK_PAGEDOWN, SDLK_PAGEDOWN },
        };
        if (m.find((wxKeyCode)keycode) != m.end())
            sdl_sym = m.find((wxKeyCode)keycode)->second;
        else if (keycode != 0 && isascii(keycode))
            sdl_sym = static_cast<SDLKey>(tolower(keycode));

        SDL_Event sdl_event;
        memset(&sdl_event, 0, sizeof(sdl_event));
        sdl_event.key.type = (dir == KeyDir::DOWN ? SDL_KEYDOWN : SDL_KEYUP);
        sdl_event.key.which = 0;
        sdl_event.key.state = (dir == KeyDir::DOWN ? SDL_PRESSED : SDL_RELEASED);
        sdl_event.key.keysym.scancode = 0;
        sdl_event.key.keysym.sym = sdl_sym;
        sdl_event.key.keysym.mod = KMOD_NONE;
        sdl_event.key.keysym.unicode = 0;

        return sdl_event;
    };

    auto sdl_ev = to_sdl(kev);

    if (!WolfProcessSDLEvent (sdl_ev))
        event.Skip();
}

void TestGLCanvas::OnKeyDown(wxKeyEvent& event)
{
    OnKeyChange(event, KeyDir::DOWN);
    Refresh(false);
}

void TestGLCanvas::OnKeyUp(wxKeyEvent& event)
{
    OnKeyChange(event, KeyDir::UP);
    Refresh(false);
}

void TestGLCanvas::OnChar(wxKeyEvent& event)
{
    auto wxKey = std::make_pair(event.GetUnicodeKey(), event.GetKeyCode());
    if (!WolfProcessWxKey (wxKey))
        event.Skip();
    Refresh(false);
}

void TestGLCanvas::OnSetFocus(wxFocusEvent& event)
{
    SDL_Event sdl_event;
    memset(&sdl_event, 0, sizeof(sdl_event));
    sdl_event.key.type = SDL_ACTIVEEVENT;
    sdl_event.active.state = SDL_APPACTIVE|SDL_APPINPUTFOCUS;
    sdl_event.active.gain = 1;
    WolfProcessSDLEvent (sdl_event);
    event.Skip();
}

wxString glGetwxString(GLenum name)
{
    const GLubyte *v = glGetString(name);
    if ( v == 0 )
    {
        // The error is not important. It is GL_INVALID_ENUM.
        // We just want to clear the error stack.
        glGetError();

        return wxString();
    }

    return wxString((const char*)v);
}


// ----------------------------------------------------------------------------
// MyFrame: main application window
// ----------------------------------------------------------------------------

wxBEGIN_EVENT_TABLE(MyFrame, wxFrame)
    EVT_MENU(wxID_NEW, MyFrame::OnNewWindow)
    EVT_MENU(wxID_CLOSE, MyFrame::OnClose)
wxEND_EVENT_TABLE()

MyFrame::MyFrame()
       : wxFrame(NULL, wxID_ANY, wxT("EisenEdit"))
{
    wxBoxSizer *leftsizer = new wxBoxSizer( wxHORIZONTAL );

    leftsizer->Add(
        new TestGLCanvas(this, NULL),
        1,            // make vertically stretchable
        wxEXPAND |    // make horizontally stretchable
        wxALL,        //   and make border all around
        10 );         // set border width to 10

    wxBoxSizer *button_sizer = new wxBoxSizer( wxVERTICAL );
    auto yankmode_btn = [this,s=button_sizer]( auto id, auto name ) {
        return s->Add(
            new wxButton( this, id, name ),
            0,           // make horizontally unstretchable
            wxALL,       // make border all around (implicit top alignment)
            10 );        // set border width to 10
    };
    yankmode_btn( ID_YANKMODE_TILE, "Tile" );
    yankmode_btn( ID_YANKMODE_SECTOR, "Sector" );
    yankmode_btn( ID_YANKMODE_ZONE, "Zone" );

    leftsizer->Add(
        button_sizer,
        0,                // make horizontally unstretchable
        wxALIGN_CENTER ); // no border and centre vertically

    SetSizerAndFit(leftsizer); // use the sizer for layout and size window
                              // accordingly and prevent it from being resized
                              // to smaller size

    //new TestGLCanvas(this, NULL);

    SetIcon(wxICON(sample));

    // Make a menubar
    wxMenu *fileMenu = new wxMenu;
    fileMenu->Append(wxID_NEW);
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_CLOSE);
    wxMenuBar *menuBar = new wxMenuBar;
    menuBar->Append(fileMenu, wxT("&File"));

    SetMenuBar(menuBar);

    CreateStatusBar();

    SetClientSize(400, 400);
    Show();

    // test IsDisplaySupported() function:
    static const int attribs[] = { WX_GL_RGBA, WX_GL_DOUBLEBUFFER, 0 };
    wxLogStatus("Double-buffered display %s supported",
                wxGLCanvas::IsDisplaySupported(attribs) ? "is" : "not");
}

void MyFrame::OnClose(wxCommandEvent& WXUNUSED(event))
{
    // true is to force the frame to close
    Close(true);
}

void MyFrame::OnNewWindow( wxCommandEvent& WXUNUSED(event) )
{
    new MyFrame();
}
