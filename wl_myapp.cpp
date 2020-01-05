// WL_MYAPP.C

#include <algorithm>
#include <iterator>
#include <map>
#include <ctype.h>
#include "lw_tool.h"

// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#ifdef __BORLANDC__
#pragma hdrstop
#endif

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include "wx/tglbtn.h"

#if !wxUSE_GLCANVAS
    #error "OpenGL required: set wxUSE_GLCANVAS to 1 and rebuild the library"
#endif

#include "wl_myapp.h"

// define this to use XPMs everywhere (by default, BMPs are used under Win)
// BMPs use less space, but aren't compiled into the executable on other platforms
#ifdef __WINDOWS__
    #define USE_XPM_BITMAPS 0
#else
    #define USE_XPM_BITMAPS 1
#endif

#ifndef wxHAS_IMAGES_IN_RESOURCES
    #include "sample.xpm"
#endif

#if USE_XPM_BITMAPS
    #include "bitmaps/new.xpm"
    #include "bitmaps/open.xpm"
    #include "bitmaps/save.xpm"
    #include "bitmaps/copy.xpm"
    #include "bitmaps/cut.xpm"
    #include "bitmaps/preview.xpm"  // paste XPM
    #include "bitmaps/print.xpm"
    #include "bitmaps/help.xpm"
    #include "bitmaps/picker.xpm"
#endif // USE_XPM_BITMAPS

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

    MyFrame* frame = new MyFrame(nullptr);
    frame->InitFrame();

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
    EVT_KILL_FOCUS(TestGLCanvas::OnKillFocus)
    EVT_MOTION(TestGLCanvas::OnMouseMove)
    EVT_LEFT_DOWN(TestGLCanvas::OnMouseLeftDown)
    EVT_RIGHT_DOWN(TestGLCanvas::OnMouseRightDown)
    EVT_MOUSEWHEEL(TestGLCanvas::OnMouseWheel)
    //EVT_CHAR(TestGLCanvas::OnChar)
wxEND_EVENT_TABLE()

TestGLCanvas::TestGLCanvas(MyFrame *parent, int *attribList, bool& noidlefocus)
    // With perspective OpenGL graphics, the wxFULL_REPAINT_ON_RESIZE style
    // flag should always be set, because even making the canvas smaller should
    // be followed by a paint event that updates the entire canvas with new
    // viewport settings.
    : wxGLCanvas(parent, wxID_ANY, attribList,
                 wxDefaultPosition, wxDefaultSize,
                 wxFULL_REPAINT_ON_RESIZE)
    , m_parent(*parent)
    , m_noidlefocus(noidlefocus)
    , m_use_glcontext(true)
{
}

void TestGLCanvas::ToggleUseGlContext()
{
    m_use_glcontext = !m_use_glcontext;
}

void TestGLCanvas::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    if( !m_use_glcontext )
    {
        return;
    }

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
    (void)canvas;
    //glViewport(0, 0, ClientSize.x, ClientSize.y);
    WolfResizeCanvas (ClientSize.x, ClientSize.y);

    // Render the graphics and swap the buffers.
    WolfPaint ();
    SwapBuffers();

    m_parent.FlushToolWxEvents();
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

    // allow escaping the glcanvas via tab key
    if( sdl_ev.key.keysym.sym == SDLK_TAB )
    {
        m_noidlefocus = true;
        event.Skip();
        return;
    }

    WolfProcessSDLEvent (sdl_ev);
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
    printf("gain focus\n");
    SDL_Event sdl_event;
    memset(&sdl_event, 0, sizeof(sdl_event));
    sdl_event.key.type = SDL_ACTIVEEVENT;
    sdl_event.active.state = SDL_APPACTIVE|SDL_APPINPUTFOCUS;
    sdl_event.active.gain = 1;
    WolfProcessSDLEvent (sdl_event);
    event.Skip();
    m_parent.FlushToolWxEvents();
}

void TestGLCanvas::OnKillFocus(wxFocusEvent& event)
{
    printf("lost focus\n");
    event.Skip();
}

void TestGLCanvas::OnMouseMove(wxMouseEvent& event)
{
    wxPaintDC dc(this);
    wxPoint pt = event.GetLogicalPosition(dc);
    auto& tool = ED_GetActiveTool();
    if( !m_noidlefocus )
    {
        tool.handleWxMouseMove(pt.x, pt.y);
    }
    if (event.LeftIsDown())
    {
        tool.handleWxEvent(int(WolfWxID::PASTETILE));
        m_parent.RefocusGlCanvas();
    }
    else if (event.RightIsDown())
    {
        tool.handleWxEvent(wxID_COPY);
        m_parent.RefocusGlCanvas();
    }
    Refresh(false);
    m_parent.FlushToolWxEvents();
}

void TestGLCanvas::OnMouseLeftDown(wxMouseEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(int(WolfWxID::PASTETILE));
    m_parent.RefocusGlCanvas();
    Refresh(false);
    event.Skip();
    m_parent.FlushToolWxEvents();
}

void TestGLCanvas::OnMouseRightDown(wxMouseEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(wxID_COPY);
    m_parent.RefocusGlCanvas();
    Refresh(false);
    event.Skip();
    m_parent.FlushToolWxEvents();
}

void TestGLCanvas::OnMouseWheel(wxMouseEvent &event)
{
    auto rot = event.GetWheelRotation();
    auto& tool = ED_GetActiveTool();
    if (rot > 0)
        tool.handleWxEvent(int(WolfWxID::ZOOMIN));
    else if (rot < 0)
        tool.handleWxEvent(int(WolfWxID::ZOOMOUT));
    m_parent.RefocusGlCanvas();
    Refresh(false);
    event.Skip();
    m_parent.FlushToolWxEvents();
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

enum
{
    ID_TOOLBAR = 1,
};

wxBEGIN_EVENT_TABLE(MyFrame, wxFrame)
    EVT_MENU(wxID_NEW, MyFrame::OnNewWindow)
    EVT_MENU(wxID_CLOSE, MyFrame::OnClose)
    EVT_MENU(wxID_ANY, MyFrame::OnToolLeftClick)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_NORTH), MyFrame::OnNorthToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_SOUTH), MyFrame::OnSouthToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_EAST), MyFrame::OnEastToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_WEST), MyFrame::OnWestToggle)
    EVT_IDLE(MyFrame::OnIdle)
    EVT_CHOICE(int(WolfWxID::YANKMODE), MyFrame::OnYankmodeChoice)
    EVT_UPDATE_UI(wxID_ANY, MyFrame::OnUpdateUI)
wxEND_EVENT_TABLE()

MyFrame::MyFrame(wxWindow* parent)
       : wxFrame(parent, wxID_ANY, wxT("EisenEdit"))
       , m_tilemode_tb_north(nullptr)
       , m_tilemode_tb_south(nullptr)
       , m_glcanvas(nullptr)
       , m_yankmode_choice(nullptr)
       , m_toolbar(nullptr)
       , m_yankmode_tb_tool(nullptr)
       , m_tilemode_staticbox(nullptr)
       , m_tbar(nullptr)
       , m_glcanvas_noidlefocus(false)
{
}

void MyFrame::InitFrame()
{
    m_glcanvas = new TestGLCanvas(this, NULL, m_glcanvas_noidlefocus);

    static const long TOOLBAR_STYLE = wxTB_FLAT | wxTB_DOCKABLE | wxTB_TEXT;
    long style = TOOLBAR_STYLE;
    style &= ~(wxTB_HORIZONTAL | wxTB_VERTICAL | wxTB_BOTTOM | wxTB_RIGHT | wxTB_HORZ_LAYOUT);
    style |= wxTB_TOP;
    style &= ~wxTB_NO_TOOLTIPS;
    m_toolbar = CreateToolBar(style, ID_TOOLBAR);
    PopulateToolbar(m_toolbar, 1);
    
    AddFrameElements(m_glcanvas);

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

    SetClientSize(960, 600);
    Show();

    m_glcanvas->SetFocus();

    // test IsDisplaySupported() function:
    static const int attribs[] = { WX_GL_RGBA, WX_GL_DOUBLEBUFFER, 0 };
    wxLogStatus("Double-buffered display %s supported",
                wxGLCanvas::IsDisplaySupported(attribs) ? "is" : "not");

    auto make_ui_enabled = []() {
        std::map< int, bool > m;
        m[int(WolfWxID::PICKER)] = true;
        m[int(WolfWxID::YANKMODE)] = true;
        m[int(WolfWxID::TILEMODE)] = true;
        return m;
    };
    m_ui_enabled = make_ui_enabled();

    auto make_ui_toggled = []() {
        std::map< int, bool > m;
        m[int(WolfWxID::PICKER_TEXTURE)] = true;
        m[int(WolfWxID::PICKER_ACTOR)] = false;
        return m;
    };
    m_ui_toggled = make_ui_toggled();

    HandleToolWxEvent( int(WolfWxID::TILEMODE_EAST) );
}

void MyFrame::PopulateToolbar(wxToolBarBase* toolBar, int rows)
{
    // Set up toolbar
    enum
    {
        Tool_new,
        Tool_open,
        Tool_save,
        Tool_copy,
        Tool_cut,
        Tool_paste,
        Tool_print,
        Tool_help,
        Tool_picker,
        Tool_Max
    };

    wxBitmap toolBarBitmaps[Tool_Max];

#if USE_XPM_BITMAPS
    #define INIT_TOOL_BMP(bmp) \
        toolBarBitmaps[Tool_##bmp] = wxBitmap(bmp##_xpm)
#else // !USE_XPM_BITMAPS
    #define INIT_TOOL_BMP(bmp) \
        toolBarBitmaps[Tool_##bmp] = wxBITMAP(bmp)
#endif // USE_XPM_BITMAPS/!USE_XPM_BITMAPS

    INIT_TOOL_BMP(new);
    INIT_TOOL_BMP(open);
    INIT_TOOL_BMP(save);
    INIT_TOOL_BMP(copy);
    INIT_TOOL_BMP(cut);
    INIT_TOOL_BMP(paste);
    INIT_TOOL_BMP(print);
    INIT_TOOL_BMP(help);
    INIT_TOOL_BMP(picker);

    int w = toolBarBitmaps[Tool_new].GetWidth(),
        h = toolBarBitmaps[Tool_new].GetHeight();

    // this call is actually unnecessary as the toolbar will adjust its tools
    // size to fit the biggest icon used anyhow but it doesn't hurt neither
    toolBar->SetToolBitmapSize(wxSize(w, h));

    //toolBar->AddTool(wxID_NEW, wxT("New"),
    //                 toolBarBitmaps[Tool_new], wxNullBitmap, wxITEM_NORMAL,
    //                 wxT("New file"), wxT("This is help for new file tool"));

    //toolBar->AddTool(wxID_OPEN, wxT("Open"),
    //                 toolBarBitmaps[Tool_open], wxNullBitmap, wxITEM_NORMAL,
    //                 wxT("Open file"), wxT("This is help for open file tool"));

    //toolBar->AddTool(wxID_COPY, wxT("Copy"),
    //                 toolBarBitmaps[Tool_copy], wxNullBitmap, wxITEM_DROPDOWN,
    //                 wxT("Copy object"), wxT("Use drop list to change yank mode"));

    toolBar->AddTool(int(WolfWxID::PICKER), wxT("Picker"),
                     toolBarBitmaps[Tool_picker], wxNullBitmap, wxITEM_NORMAL,
                     wxT("Access the picker"),
                     wxT("The picker allows you to select an object or texture"));

    toolBar->AddSeparator();

    m_yankmode_choice = new wxChoice(toolBar, int(WolfWxID::YANKMODE), wxDefaultPosition, wxSize(100,-1) );
    m_yankmode_choice->Append(wxT("<Edit>"));
    m_yankmode_choice->Append(wxT("Tile"));
    m_yankmode_choice->Append(wxT("Sector"));
    m_yankmode_choice->Append(wxT("Zone"));
    m_yankmode_choice->Append(wxT("Spot"));
    m_yankmode_choice->Append(wxT("Thing"));
    m_yankmode_choice->Append(wxT("Trigger"));
    m_yankmode_tb_tool = toolBar->AddControl(m_yankmode_choice, wxT("Yank Mode"));
    m_yankmode_choice->SetSelection(0);

    //toolBar->AddSeparator();

    toolBar->AddTool(wxID_SAVE, wxT("Save"), toolBarBitmaps[Tool_save], wxT("Toggle button 1"), wxITEM_CHECK);

    toolBar->AddSeparator();
    //toolBar->AddTool(wxID_COPY, wxT("Copy"), toolBarBitmaps[Tool_copy], wxT("Toggle button 2"), wxITEM_CHECK);
    toolBar->AddTool(wxID_CUT, wxT("Cut"), toolBarBitmaps[Tool_cut], wxT("Toggle/Untoggle help button"));
    toolBar->AddTool(wxID_PASTE, wxT("Paste"), toolBarBitmaps[Tool_paste], wxT("Paste"));
    toolBar->AddSeparator();

    if ( 0/*m_useCustomDisabled*/ )
    {
        wxBitmap bmpDisabled(w, h);
        {
            wxMemoryDC dc;
            dc.SelectObject(bmpDisabled);
            dc.DrawBitmap(toolBarBitmaps[Tool_print], 0, 0);

            wxPen pen(*wxRED, 5);
            dc.SetPen(pen);
            dc.DrawLine(0, 0, w, h);
        }

        toolBar->AddTool(wxID_PRINT, wxT("Print"), toolBarBitmaps[Tool_print],
                         bmpDisabled);
    }
    else
    {
        toolBar->AddTool(wxID_PRINT, wxT("Print"), toolBarBitmaps[Tool_print],
                         wxT("Delete this tool. This is a very long tooltip to test whether it does the right thing when the tooltip is more than Windows can cope with."));
    }

    // add a stretchable space before the "Help" button to make it
    // right-aligned
    toolBar->AddStretchableSpace();
    toolBar->AddTool(wxID_HELP, wxT("Help"), toolBarBitmaps[Tool_help], wxT("Help button"), wxITEM_CHECK);

    // after adding the buttons to the toolbar, must call Realize() to reflect
    // the changes
    toolBar->Realize();

    toolBar->SetRows(toolBar->IsVertical() ? toolBar->GetToolsCount() / rows
                                           : rows);
}

void MyFrame::AddFrameElements(TestGLCanvas* glcanvas)
{
    wxBoxSizer *leftsizer = new wxBoxSizer( wxHORIZONTAL );

    leftsizer->Add(
        glcanvas,
        1,            // make vertically stretchable
        wxEXPAND |    // make horizontally stretchable
        wxALL,        //   and make border all around
        1  );         // set border width to 1

    auto make_tile_mode_sizer = [p=this]() {
        p->m_tilemode_staticbox = new wxStaticBox(p, wxID_ANY, wxT("Tile Side"));
        wxBoxSizer *statsizer = new wxStaticBoxSizer( p->m_tilemode_staticbox,
                                                      wxVERTICAL );
        auto tbN = new wxToggleButton(p, int(WolfWxID::TILEMODE_NORTH), wxT("N"),
                                      wxDefaultPosition, wxSize(30,30) );
        auto tbS = new wxToggleButton(p, int(WolfWxID::TILEMODE_SOUTH), wxT("S"),
                                      wxDefaultPosition, wxSize(30,30) );
        auto tbW = new wxToggleButton(p, int(WolfWxID::TILEMODE_WEST), wxT("W"),
                                      wxDefaultPosition, wxSize(30,30) );
        auto tbE = new wxToggleButton(p, int(WolfWxID::TILEMODE_EAST), wxT("E"),
                                      wxDefaultPosition, wxSize(30,30) );
        p->m_tilemode_tb_north = tbN;
        p->m_tilemode_tb_south = tbS;
        p->m_tilemode_tb_east = tbE;
        p->m_tilemode_tb_west = tbW;
        wxGridSizer *gridsizer = new wxGridSizer(3, 1, 1);
        auto szflags = wxSizerFlags().Align(wxALIGN_CENTER).Border(wxALL,1);
        gridsizer->Add(new wxStaticText(p, wxID_ANY, wxT(" ")), szflags);
        gridsizer->Add(tbN, szflags);
        gridsizer->Add(new wxStaticText(p, wxID_ANY, wxT(" ")), szflags);
        gridsizer->Add(tbW, szflags);
        gridsizer->Add(new wxStaticText(p, wxID_ANY, wxT(" ")), szflags);
        gridsizer->Add(tbE, szflags);
        gridsizer->Add(new wxStaticText(p, wxID_ANY, wxT(" ")), szflags);
        gridsizer->Add(tbS, szflags);
        gridsizer->Add(new wxStaticText(p, wxID_ANY, wxT(" ")), szflags);
        statsizer->Add(
            gridsizer,
            wxSizerFlags().Border(wxALL, 10));
        return statsizer;
    };

    //auto make_cycle_buttons_sizer = [p=this]() {
    //    wxBoxSizer *statsizer = new wxStaticBoxSizer(
    //        new wxStaticBox(p, wxID_ANY, wxT("Next/Prev")), wxVERTICAL );
    //    wxBoxSizer *leftsizer = new wxBoxSizer( wxHORIZONTAL );
    //    leftsizer->Add(
    //        new wxButton( p, int(WolfWxID::PREV), wxT("<"),
    //                      wxDefaultPosition, wxSize(30,30) ),
    //        wxSizerFlags().Border(wxALL, 5));
    //    leftsizer->Add(
    //        new wxButton( p, int(WolfWxID::NEXT), wxT(">"),
    //                      wxDefaultPosition, wxSize(30,30) ),
    //        wxSizerFlags().Border(wxALL, 5));
    //    statsizer->Add(
    //        leftsizer,
    //        wxSizerFlags().Border(wxALL, 10));
    //    return statsizer;
    //};

    auto make_side_pane_sizer = [p=this,make_tile_mode_sizer]() {
        return make_tile_mode_sizer();
        //wxBoxSizer *topsizer = new wxBoxSizer( wxVERTICAL );
        //topsizer->Add(
        //    make_tile_mode_sizer(),
        //    wxSizerFlags().Border(wxDOWN|wxUP, 5));
        //topsizer->Add(
        //    make_cycle_buttons_sizer(),
        //    wxSizerFlags().Align(wxALIGN_CENTRE_HORIZONTAL).Border(wxDOWN|wxUP, 5));
        //return topsizer;
    };

    leftsizer->Add(
        make_side_pane_sizer(),
        wxSizerFlags().Border(wxALL, 5));

    SetSizerAndFit(leftsizer); // use the sizer for layout and size window
                              // accordingly and prevent it from being resized
                              // to smaller size
}

void MyFrame::OnClose(wxCommandEvent& WXUNUSED(event))
{
    // true is to force the frame to close
    Close(true);
}

void MyFrame::OnNewWindow( wxCommandEvent& WXUNUSED(event) )
{
    MyFrame* frame = new MyFrame(nullptr);
    frame->InitFrame();
}

void MyFrame::OnToolLeftClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
    FlushToolWxEvents();
}

void MyFrame::OnTileModeToggle(wxCommandEvent &event, int n)
{
    static const std::vector<int> events =
    {
        int(WolfWxID::TILEMODE_NORTH),
        int(WolfWxID::TILEMODE_SOUTH),
        int(WolfWxID::TILEMODE_EAST),
        int(WolfWxID::TILEMODE_WEST),
    };
    if (event.GetInt() > 0)
    {
        auto& tool = ED_GetUwmfTool();
        tool.handleWxEvent(events[n]);
        Refresh(false);
        HandleToolWxEvent(events[n]);
    }
}

void MyFrame::OnNorthToggle(wxCommandEvent &event)
{
    OnTileModeToggle(event, 0);
}

void MyFrame::OnSouthToggle(wxCommandEvent &event)
{
    OnTileModeToggle(event, 1);
}

void MyFrame::OnEastToggle(wxCommandEvent &event)
{
    OnTileModeToggle(event, 2);
}

void MyFrame::OnWestToggle(wxCommandEvent &event)
{
    OnTileModeToggle(event, 3);
}

void MyFrame::OnIdle(wxIdleEvent& WXUNUSED(event))
{
    // we do this to bring focus back on the gl canvas after the user interacts
    // with the controls in the gui
    // but only if user did not issue request to release focus
    if( !m_glcanvas_noidlefocus )
    {
        m_glcanvas->SetFocus();
    }
}

void MyFrame::OnYankmodeChoice(wxCommandEvent& event)
{
    static const std::vector<int> events =
    {
        wxNOT_FOUND,
        int(WolfWxID::YANKMODE_TILE),
        int(WolfWxID::YANKMODE_SECTOR),
        int(WolfWxID::YANKMODE_ZONE),
        int(WolfWxID::YANKMODE_PREVIEW),
        int(WolfWxID::YANKMODE_THING),
        int(WolfWxID::YANKMODE_TRIGGER),
    };
    auto sel = event.GetSelection();
    if (sel != wxNOT_FOUND && events[sel] != wxNOT_FOUND)
    {
        auto& tool = ED_GetUwmfTool();
        tool.handleWxEvent(events[sel]);
    }
    Refresh(false);
}

void MyFrame::FlushToolWxEvents()
{
    for (int i = 0; i < int(ED_ToolID::ACTIVE); i++)
    {
        auto& tool = ED_GetActiveTool( static_cast<ED_ToolID>(i) );
        auto pendingWxEvents = tool.flushPendingWxEvents();
        for (auto id : pendingWxEvents)
        {
            HandleToolWxEvent(id);
        }
    }
}

void MyFrame::HandleToolWxEvent(int id)
{
    auto yankmode_sel_update = [&]() {
        static const std::vector<int> events =
        {
            wxNOT_FOUND,
            int(WolfWxID::YANKMODE_TILE),
            int(WolfWxID::YANKMODE_SECTOR),
            int(WolfWxID::YANKMODE_ZONE),
            int(WolfWxID::YANKMODE_PREVIEW),
            int(WolfWxID::YANKMODE_THING),
            int(WolfWxID::YANKMODE_TRIGGER),
            int(WolfWxID::YANKMODE_PICKER),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            auto n = it - std::begin(events);
            if ( id == int(WolfWxID::YANKMODE_PICKER) )
            {
                n = 0;
            }
            m_yankmode_choice->SetSelection(n);
        }
    };
    auto tilemode_val_update = [&]() {
        static const std::vector<int> events =
        {
            int(WolfWxID::TILEMODE_NORTH),
            int(WolfWxID::TILEMODE_SOUTH),
            int(WolfWxID::TILEMODE_EAST),
            int(WolfWxID::TILEMODE_WEST),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            auto n = it - std::begin(events);
            std::vector<wxToggleButton*> buttons =
            {
                m_tilemode_tb_north,
                m_tilemode_tb_south,
                m_tilemode_tb_east,
                m_tilemode_tb_west,
            };
            for (int i = 0; i < 4; i++)
            {
                buttons[i]->SetValue(i == n);
            }
        }
    };
    auto picker_update = [&]() {
        static const std::vector<int> events =
        {
            int(WolfWxID::PICKER),
            wxID_EXIT,
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            auto n = it - std::begin(events);

            printf("n=%d\n", (int)n);
            m_glcanvas->ToggleUseGlContext();
            if( n == 0 )
            {
                auto* picker_frame = new PickerFrame(this);
                picker_frame->InitFrame();
            }
        }
    };
    auto yankmode_update = [&]() {
        static const std::vector<int> events =
        {
            int(WolfWxID::YANKMODE),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            //auto n = it - std::begin(events);
            m_ui_enabled[ id ] = !m_ui_enabled[ id ];

            if ( m_ui_enabled[ id ] )
            {
                wxToolBarBase *tb = m_toolbar;
                tb->InsertTool(3, m_yankmode_tb_tool);
                // must call Realize() after adding a new button
                tb->Realize();
            }
            else
            {
                wxToolBarBase *tb = m_toolbar;
                m_yankmode_tb_tool = tb->RemoveTool( id );
            }
        }
    };
    auto tilemode_update = [&]() {
        static const std::vector<int> events =
        {
            int(WolfWxID::TILEMODE),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            //auto n = it - std::begin(events);
            m_ui_enabled[ id ] = !m_ui_enabled[ id ];

            auto enable = m_ui_enabled[ id ];
            m_tilemode_tb_north->Enable( enable );
            m_tilemode_tb_south->Enable( enable );
            m_tilemode_tb_east->Enable( enable );
            m_tilemode_tb_west->Enable( enable );
            m_tilemode_staticbox->Enable( enable );
        }
    };
    yankmode_sel_update();
    tilemode_val_update();
    tilemode_update();
    picker_update();
    yankmode_update();
}

void MyFrame::RefocusGlCanvas()
{
    if( m_glcanvas_noidlefocus )
    {
        m_glcanvas_noidlefocus = false;
        m_glcanvas->SetFocus();
    }
}

void MyFrame::OnUpdateUI(wxUpdateUIEvent& event)
{
    auto it = m_ui_enabled.find( event.GetId() );
    if( it != m_ui_enabled.end() )
    {
        event.Enable( it->second );
    }

    auto toggle_it = m_ui_toggled.find( event.GetId() );
    if( toggle_it != m_ui_toggled.end() )
    {
        event.Check( toggle_it->second );
    }
}

// ----------------------------------------------------------------------------
// PickerFrame: picker application window
// ----------------------------------------------------------------------------

wxBEGIN_EVENT_TABLE(PickerFrame, wxFrame)
    EVT_BUTTON(int(WolfWxID::NEXT), PickerFrame::OnNextClick)
    EVT_BUTTON(int(WolfWxID::PREV), PickerFrame::OnPrevClick)
wxEND_EVENT_TABLE()

PickerFrame::PickerFrame(wxWindow* parent)
           : MyFrame(parent)
{
}

void PickerFrame::PopulateToolbar(wxToolBarBase* toolBar, int rows)
{
    enum
    {
        Tool_new,
        Tool_open,
        Tool_save,
        Tool_cut,
        Tool_help,
        Tool_Max
    };

    wxBitmap toolBarBitmaps[Tool_Max];

    INIT_TOOL_BMP(new);
    INIT_TOOL_BMP(open);
    INIT_TOOL_BMP(save);
    INIT_TOOL_BMP(cut);
    INIT_TOOL_BMP(help);

    int w = toolBarBitmaps[Tool_new].GetWidth(),
        h = toolBarBitmaps[Tool_new].GetHeight();

    // this call is actually unnecessary as the toolbar will adjust its tools
    // size to fit the biggest icon used anyhow but it doesn't hurt neither
    toolBar->SetToolBitmapSize(wxSize(w, h));

    toolBar->AddTool(wxID_EXIT, wxT("Close"),
                    toolBarBitmaps[Tool_save], wxNullBitmap, wxITEM_NORMAL,
                    wxT("Close picker"),
                    wxT("Click on this to close the picker"));

    toolBar->AddRadioTool(int(WolfWxID::PICKER_TEXTURE), wxT("Texture"),
                            toolBarBitmaps[Tool_save], wxNullBitmap,
                            wxT("Textures"),
                            wxT("Choose a texture"));
    //auto* actor_rt =
        toolBar->AddRadioTool(int(WolfWxID::PICKER_ACTOR), wxT("Actor"),
                                toolBarBitmaps[Tool_save], wxNullBitmap,
                                wxT("Actors"),
                                wxT("Choose an actor"));

    toolBar->AddSeparator();

    toolBar->AddTool(int(WolfWxID::NEXT), wxT("Next"),
                    toolBarBitmaps[Tool_save], wxNullBitmap, wxITEM_NORMAL,
                    wxT("Next Page"),
                    wxT("Go to next page"));
    toolBar->AddTool(int(WolfWxID::PREV), wxT("Prev"),
                    toolBarBitmaps[Tool_new], wxNullBitmap, wxITEM_NORMAL,
                    wxT("Prev Page"),
                    wxT("Go to prev page"));

    //if( m_ui_toggled[ int(WolfWxID::PICKER_ACTOR) ] )
    //{
    //    printf("toggle\n");
    //    actor_rt->Toggle();
    //}

    // after adding the buttons to the toolbar, must call Realize() to reflect
    // the changes
    toolBar->Realize();

    toolBar->SetRows(toolBar->IsVertical() ? toolBar->GetToolsCount() / rows
                                           : rows);
}

void PickerFrame::AddFrameElements(TestGLCanvas* glcanvas)
{
    // nothing to do
}

void PickerFrame::OnNextClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
}

void PickerFrame::OnPrevClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
}

void PickerFrame::HandleToolWxEvent(int id)
{
    auto picker_update = [&]() {
        static const std::vector<int> events =
        {
            wxID_EXIT,
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            Close(true);
        }
    };
    auto picker_category_update = [&]() {
        static const std::vector<int> events =
        {
            int(WolfWxID::PICKER_TEXTURE),
            int(WolfWxID::PICKER_ACTOR),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            for( auto event : events )
            {
                m_ui_toggled[ event ] = (event == id);
            }
        }
    };
    picker_category_update();
    picker_update();
}
