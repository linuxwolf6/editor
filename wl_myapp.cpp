// WL_MYAPP.C

#include <algorithm>
#include <iterator>
#include <map>
#include <sstream>
#include <ctype.h>
#include "lw_tool.h"
#include "lw_uwmftool.h"
#include "lw_maptool.h"

// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#ifdef __BORLANDC__
#pragma hdrstop
#endif

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include "wx/image.h"
#include "wx/tglbtn.h"
#include "wx/bookctrl.h"
#include "wx/spinctrl.h"
#include "wx/propdlg.h"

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

    ReadConfig ();

    UwefDoc::Document uwefDoc;
    if (!ValidateConfig(uwefDoc))
    {
        wxLogError(wxT("Failed to init app"));
        return false;
    }
    snprintf(extension, sizeof(extension), "%s", uwefDoc.nativeGameExt.c_str());
    mapformat_useuwmf = (uwefDoc.numMaps > 0);
    mapformat_planelim = uwefDoc.nativePlaneLim;

    ed = ED_New();

    new MyFrame();

    return true;
}

int MyApp::OnExit()
{
    WriteConfig();

    delete m_glContext;

    return wxApp::OnExit();
}

bool MyApp::ValidateConfig(UwefDoc::Document &res)
{
    const auto maxtries = 2;
    std::string nativeGameExt;

    int tries = 0;
    while (tries < maxtries)
    {
        FILE *fp = fopen(conf_gamedesc, "r");

        UwefDoc::Document uwefDoc;
        if (fp == NULL || !parse(fp, uwefDoc))
        {
            if (fp != NULL)
                fclose(fp);

            if (tries + 1 < maxtries)
            {
                wxLogError(wxT("Locate your game descriptor file"));

                auto path = wxLoadFileSelector("Game descriptor", "");
                snprintf(conf_gamedesc, MAX_CONF_STR, "%s",
                    static_cast<const char *>(path.c_str()));
            }
        }
        else
        {
            nativeGameExt = uwefDoc.nativeGameExt;
            fclose(fp);

            res = uwefDoc;
            break;
        }
        tries++;
    }
    if (tries >= maxtries)
    {
        return false;
    }

    auto path_uses_ext = [](auto path, auto ext) {
        auto s = std::string(path);
        auto name = std::string("vswap.") + ext;
        return (s.length() >= name.length() &&
            s.rfind(name) == s.length() - name.length());
    };
    if (!path_uses_ext(conf_gamepath, nativeGameExt))
    {
        strcpy(conf_gamepath, "vswap.???");
        //snprintf(conf_gamepath, MAX_CONF_STR, "vswap.%s",
        //    nativeGameExt.c_str());
    }

    tries = 0;
    while (tries < maxtries)
    {
        if (!path_uses_ext(conf_gamepath, nativeGameExt))
        {
            if (tries + 1 < maxtries)
            {
                wxLogError(wxT("Locate game VSWAP with '%s' extension"),
                    nativeGameExt.c_str());

                auto path = wxLoadFileSelector("Game VSWAP", "");
                snprintf(conf_gamepath, MAX_CONF_STR, "%s",
                    static_cast<const char *>(path.c_str()));
            }

            tries++;
            continue;
        }

        FILE *fp = fopen(conf_gamepath, "r");

        if (fp == NULL)
        {
            if (tries + 1 < maxtries)
            {
                wxLogError(wxT("Locate your game VSWAP"));

                auto path = wxLoadFileSelector("Game VSWAP", "");
                snprintf(conf_gamepath, MAX_CONF_STR, "%s",
                    static_cast<const char *>(path.c_str()));
            }
        }
        else
        {
            fclose(fp);
            break;
        }
        tries++;
    }
    if (tries >= maxtries)
    {
        return false;
    }

    return true;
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
    //EVT_RIGHT_DOWN(TestGLCanvas::OnMouseRightDown)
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
    , m_last_click_toolid( ED_ToolID::ACTIVE )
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
    auto wxKey = std::make_pair(WXK_NONE/*event.GetUnicodeKey()*/,
        event.GetKeyCode());
    if (!WolfProcessWxKey (wxKey))
        event.Skip();
    Refresh(false);
}

void TestGLCanvas::OnSetFocus(wxFocusEvent& event)
{
    //printf("refocusing\n");
    m_noidlefocus = false;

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
    //printf("lost focus\n");
    event.Skip();
}

void TestGLCanvas::OnMouseMove(wxMouseEvent& event)
{
    wxClientDC dc(this);
    PrepareDC(dc);

    wxPoint pt = event.GetLogicalPosition(dc);
    auto& tool = ED_GetActiveTool();
    if( !m_noidlefocus )
    {
        tool.handleWxMouseMove(pt.x, pt.y);
        if( m_last_click_toolid == ED_GetActiveToolID() )
        {
            if (event.LeftIsDown())
            {
                tool.handleWxEvent(int(WolfWxID::PASTETILE));
            }
            //else if (event.RightIsDown())
            //{
            //    tool.handleWxEvent(wxID_COPY);
            //}
        }
        Refresh(false);
        m_parent.FlushToolWxEvents();
    }
}

void TestGLCanvas::OnMouseLeftDown(wxMouseEvent& event)
{
    auto& tool = ED_GetActiveTool();
    if( !m_noidlefocus )
    {
        tool.handleWxEvent(int(WolfWxID::PASTETILE));
        m_last_click_toolid = ED_GetActiveToolID();
        Refresh(false);
        m_parent.FlushToolWxEvents();
    }
    event.Skip();
}

void TestGLCanvas::OnMouseRightDown(wxMouseEvent& event)
{
    auto& tool = ED_GetActiveTool();
    if( !m_noidlefocus )
    {
        tool.handleWxEvent(wxID_COPY);
        m_last_click_toolid = ED_GetActiveToolID();
        Refresh(false);
        m_parent.FlushToolWxEvents();
    }
    event.Skip();
}

void TestGLCanvas::OnMouseWheel(wxMouseEvent &event)
{
    auto rot = event.GetWheelRotation();
    auto& tool = ED_GetActiveTool();
    if (rot > 0)
        tool.handleWxEvent(int(WolfWxID::ZOOMIN));
    else if (rot < 0)
        tool.handleWxEvent(int(WolfWxID::ZOOMOUT));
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

#if wxUSE_BOOKCTRL
    #define USE_SETTINGS_DIALOG 1
#else
    #define USE_SETTINGS_DIALOG 0
#endif

#if USE_SETTINGS_DIALOG
// ----------------------------------------------------------------------------
// SettingsDialog
// ----------------------------------------------------------------------------

// Property sheet dialog
class SettingsDialog: public wxPropertySheetDialog
{
DECLARE_CLASS(SettingsDialog)
public:
    SettingsDialog(wxWindow* parent, int dialogType);

    wxPanel* CreateThingSettingsPage(wxWindow* parent);

    void ApplyThingChanges();

protected:
    using TApplyThingChanges = std::function<void()>;

    enum {
        ID_TYPE = 300,
        ID_X,
        ID_Y,
        ID_Z,
        ID_ANGLE,
        ID_AMBUSH,
        ID_PATROL,
        ID_SKILL1,
        ID_SKILL2,
        ID_SKILL3,
        ID_SKILL4,
        ID_COMMENT,
    };

    TApplyThingChanges m_apply_thing_changes;

DECLARE_EVENT_TABLE()
};

IMPLEMENT_CLASS(SettingsDialog, wxPropertySheetDialog)

wxBEGIN_EVENT_TABLE(SettingsDialog, wxPropertySheetDialog)
wxEND_EVENT_TABLE()

SettingsDialog::SettingsDialog(wxWindow* win, int dialogType)
{
    SetExtraStyle(wxDIALOG_EX_CONTEXTHELP|wxWS_EX_VALIDATE_RECURSIVELY);

    int tabImage1 = -1;

    int resizeBorder = wxRESIZE_BORDER;

    Create(win, wxID_ANY, _("Properties"), wxDefaultPosition, wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE| (int)wxPlatform::IfNot(wxOS_WINDOWS_CE, resizeBorder)
    );

    // If using a toolbook, also follow Mac style and don't create buttons
    CreateButtons( wxOK | wxCANCEL |
                   ( int ) wxPlatform::IfNot( wxOS_WINDOWS_CE, wxHELP ) );

    wxBookCtrlBase* notebook = GetBookCtrl();

    auto& tool = ED_GetUwmfTool();
    if (tool.selectedThing().second)
    {
        wxPanel* thingSettings = CreateThingSettingsPage(notebook);

        notebook->AddPage(thingSettings, _("Thing"), true, tabImage1);
    }

    LayoutDialog();
}

wxPanel* SettingsDialog::CreateThingSettingsPage(wxWindow* parent)
{
    auto& tool = ED_GetUwmfTool();
    auto &thing = tool.selectedThing().first;

    wxPanel* panel = new wxPanel(parent, wxID_ANY);

    wxBoxSizer *topSizer = new wxBoxSizer( wxVERTICAL );
    wxBoxSizer *itemH = new wxBoxSizer( wxHORIZONTAL );
    wxBoxSizer *item0 = new wxStaticBoxSizer( wxVERTICAL, panel, wxEmptyString );
    wxBoxSizer *item1 = new wxStaticBoxSizer( wxVERTICAL, panel, wxEmptyString );

    //// LOAD LAST FILE

    using TCheckBoxBinding = std::pair<wxCheckBox *, bool &>;
    std::vector<TCheckBoxBinding> bindings;

    using TTextCtrlBinding = std::pair<wxTextCtrl *, std::string &>;
    std::vector<TTextCtrlBinding> textctrl_bindings;

    using TSpinCtrlBinding = std::pair<wxSpinCtrl *, int &>;
    std::vector<TSpinCtrlBinding> spinctrl_bindings;

    using TDoubleCtrlBinding = std::pair<wxTextCtrl *, double &>;
    std::vector<TDoubleCtrlBinding> doublectrl_bindings;

    auto add_checkbox = [&bindings,panel](auto* item0, auto id, auto label, bool& prop) {
        wxBoxSizer* itemSizer3 = new wxBoxSizer( wxHORIZONTAL );
        wxCheckBox* checkBox3 = new wxCheckBox(panel, id, label, wxDefaultPosition, wxDefaultSize);
        itemSizer3->Add(checkBox3, 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        item0->Add(itemSizer3, 0, wxGROW|wxALL, 0);

        bindings.push_back(TCheckBoxBinding{checkBox3, prop});
    };

    auto add_textctrl = [&textctrl_bindings,panel](auto* item0, auto id, auto label, std::string& prop) {
        wxBoxSizer* itemSizer3 = new wxBoxSizer( wxHORIZONTAL );
        itemSizer3->Add(new wxStaticText(panel, wxID_ANY, label), 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        wxTextCtrl* textTitle = new wxTextCtrl(panel, wxID_ANY, prop);
        itemSizer3->Add(textTitle, 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        item0->Add(itemSizer3, 0, wxGROW|wxALL, 0);

        textctrl_bindings.push_back(TTextCtrlBinding{textTitle, prop});
    };

    auto add_spinctrl = [&spinctrl_bindings,panel](auto* item0, auto id, auto label, int& prop, auto min, auto max) {
        wxBoxSizer* itemSizer3 = new wxBoxSizer( wxHORIZONTAL );
        itemSizer3->Add(new wxStaticText(panel, wxID_ANY, label), 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        wxSpinCtrl* spinCtrl = new wxSpinCtrl(panel, id, wxEmptyString, wxDefaultPosition, wxSize(80, wxDefaultCoord), wxSP_ARROW_KEYS, min, max);
        itemSizer3->Add(spinCtrl, 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        item0->Add(itemSizer3, 0, wxGROW|wxALL, 0);

        spinctrl_bindings.push_back(TSpinCtrlBinding{spinCtrl, prop});
    };

    auto add_doublectrl = [&doublectrl_bindings,panel](auto* item0, auto id, auto label, double& prop) {
        std::stringstream ss;
        ss << prop;
        const auto prop_str = ss.str();

        wxBoxSizer* itemSizer3 = new wxBoxSizer( wxHORIZONTAL );
        itemSizer3->Add(new wxStaticText(panel, wxID_ANY, label), 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        wxTextCtrl* textTitle = new wxTextCtrl(panel, wxID_ANY, prop_str);
        itemSizer3->Add(textTitle, 0, wxALL|wxALIGN_CENTER_VERTICAL, 5);
        item0->Add(itemSizer3, 0, wxGROW|wxALL, 0);

        doublectrl_bindings.push_back(TDoubleCtrlBinding{textTitle, prop});
    };

    add_textctrl(item0, ID_TYPE, _("&Type"), thing.type);
    add_doublectrl(item0, ID_X, _("&X"), thing.x);
    add_doublectrl(item0, ID_Y, _("&Y"), thing.y);
    add_doublectrl(item0, ID_Z, _("&Z"), thing.z);
    add_spinctrl(item0, ID_ANGLE, _("A&ngle"), thing.angle, 0, 359);
    add_checkbox(item0, ID_AMBUSH, _("&Ambush"), thing.ambush);
    add_checkbox(item0, ID_PATROL, _("&Patrol"), thing.patrol);
    add_checkbox(item1, ID_SKILL1, _("&Skill 1"), thing.skill1);
    add_checkbox(item1, ID_SKILL2, _("&Skill 2"), thing.skill2);
    add_checkbox(item1, ID_SKILL3, _("&Skill 3"), thing.skill3);
    add_checkbox(item1, ID_SKILL4, _("&Skill 4"), thing.skill4);
    add_textctrl(item1, ID_COMMENT, _("&Comment"), thing.comment);

    itemH->Add( item0, 1, wxGROW|wxALIGN_CENTRE|wxALL, 5 );
    itemH->Add( item1, 1, wxGROW|wxALIGN_CENTRE|wxALL, 5 );
    topSizer->Add( itemH, 1, wxGROW|wxALIGN_CENTRE|wxALL, 5 );

    panel->SetSizerAndFit(topSizer);

    auto apply_binding_read = [](auto binding) {
        binding.second = binding.first->GetValue();
    };
    auto apply_binding_write = [](auto binding) {
        binding.first->SetValue(binding.second);
    };

    auto apply_binding_readtextctrl = [](auto binding) {
        binding.second = binding.first->GetLineText(0).ToStdString();
    };

    auto apply_binding_readdoublectrl = [](auto binding) {
        std::stringstream ss(binding.first->GetLineText(0).ToStdString());
        ss >> binding.second;
    };

    m_apply_thing_changes = [bindings,textctrl_bindings,spinctrl_bindings,doublectrl_bindings,apply_binding_read,apply_binding_readtextctrl,apply_binding_readdoublectrl]() {
        std::for_each(std::begin(bindings), std::end(bindings),
            apply_binding_read);
        std::for_each(std::begin(spinctrl_bindings), std::end(spinctrl_bindings),
            apply_binding_read);
        std::for_each(std::begin(textctrl_bindings), std::end(textctrl_bindings),
            apply_binding_readtextctrl);
        std::for_each(std::begin(doublectrl_bindings),
            std::end(doublectrl_bindings), apply_binding_readdoublectrl);
    };

    std::for_each(std::begin(bindings), std::end(bindings),
        apply_binding_write);
    std::for_each(std::begin(spinctrl_bindings), std::end(spinctrl_bindings),
        apply_binding_write);

    return panel;
}

void SettingsDialog::ApplyThingChanges()
{
    m_apply_thing_changes();
}

#endif // USE_SETTINGS_DIALOG

// ----------------------------------------------------------------------------
// MyFrame: main application window
// ----------------------------------------------------------------------------

enum
{
    ID_TOOLBAR = 1,

    Menu_Help_About,

    Menu_Popup_ToBeDeleted = 50,
    Menu_Popup_ToBeGreyed,
    Menu_Popup_ToBeChecked,
    Menu_Popup_Edit,

    Menu_PopupChoice,

    Menu_Edit_First = 70,
    Menu_Edit_Second,
    Menu_Edit_Third,
    Menu_Edit_Fourth,
    Menu_Edit_Last,

    Menu_SettingsDialog = 80,
    Menu_ResetConfig,
};

wxDECLARE_EVENT(WOLF_REFRESH_EVENT, wxCommandEvent);
wxDEFINE_EVENT(WOLF_REFRESH_EVENT, wxCommandEvent);

wxBEGIN_EVENT_TABLE(MyFrame, wxFrame)
    EVT_MENU(wxID_NEW, MyFrame::OnNewWindow)
    EVT_MENU(wxID_CLOSE, MyFrame::OnClose)
    EVT_MENU(Menu_SettingsDialog, MyFrame::OnPropertySheet)
    EVT_MENU(Menu_ResetConfig, MyFrame::OnResetConfig)
    EVT_MENU(wxID_ANY, MyFrame::OnToolLeftClick)
    EVT_MENU(wxID_ANY, MyFrame::OnToolLeftClick)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_NORTH), MyFrame::OnNorthToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_SOUTH), MyFrame::OnSouthToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_EAST), MyFrame::OnEastToggle)
    EVT_TOGGLEBUTTON(int(WolfWxID::TILEMODE_WEST), MyFrame::OnWestToggle)
    EVT_BUTTON(int(WolfWxID::VIEW3D_NORTH), MyFrame::OnView3DNorth)
    EVT_BUTTON(int(WolfWxID::VIEW3D_SOUTH), MyFrame::OnView3DSouth)
    EVT_BUTTON(int(WolfWxID::VIEW3D_EAST), MyFrame::OnView3DEast)
    EVT_BUTTON(int(WolfWxID::VIEW3D_WEST), MyFrame::OnView3DWest)
    EVT_IDLE(MyFrame::OnIdle)
    EVT_CHOICE(int(WolfWxID::YANKMODE), MyFrame::OnYankmodeChoice)
    EVT_CHOICE(int(WolfWxID::PICKERMODE), MyFrame::OnPickermodeChoice)
    EVT_UPDATE_UI(wxID_ANY, MyFrame::OnUpdateUI)
    EVT_BUTTON(int(WolfWxID::NEXT), MyFrame::OnNextClick)
    EVT_BUTTON(int(WolfWxID::PREV), MyFrame::OnPrevClick)
    EVT_PAINT(MyFrame::OnPaint)
    EVT_SIZE(MyFrame::OnResize)
    EVT_CONTEXT_MENU(MyFrame::OnContextMenu)
wxEND_EVENT_TABLE()

void MyFrame::OnWolfRefresh(wxCommandEvent& event)
{
    Refresh(false);
    FlushToolWxEvents();
}

MyFrame::MyFrame()
       : wxFrame(NULL, wxID_ANY, wxT("EisenEdit"))
       , m_tilemode_tb_north(nullptr)
       , m_tilemode_tb_south(nullptr)
       , m_glcanvas(nullptr)
       , m_yankmode_choice(nullptr)
       , m_pickermode_choice(nullptr)
       , m_toolbar(nullptr)
       , m_yankmode_tb_tool(nullptr)
       , m_tilemode_staticbox(nullptr)
       , m_view3d_staticbox(nullptr)
       , m_tbar(nullptr)
       , m_glcanvas_noidlefocus(false)
       , m_image_spacer(nullptr)
       , m_custom_img(nullptr)
       , m_tilename_st(nullptr)
{
    Bind(WOLF_REFRESH_EVENT, &MyFrame::OnWolfRefresh, this);

    ED_GetPicker().registerWolfRefreshCb( [this]() {
        wxCommandEvent event( WOLF_REFRESH_EVENT, this->GetId() );
        event.SetEventObject( this );
        this->ProcessWindowEvent( event );
    } );

    m_glcanvas = new TestGLCanvas(this, NULL, m_glcanvas_noidlefocus);

    static const long TOOLBAR_STYLE = wxTB_FLAT | wxTB_DOCKABLE | wxTB_TEXT;
    long style = TOOLBAR_STYLE;
    style &= ~(wxTB_HORIZONTAL | wxTB_VERTICAL | wxTB_BOTTOM | wxTB_RIGHT | wxTB_HORZ_LAYOUT);
    style |= wxTB_TOP;
    style &= ~wxTB_NO_TOOLTIPS;
    m_toolbar = CreateToolBar(style, ID_TOOLBAR);
    PopulateToolbar(m_toolbar, 2);

    wxBoxSizer *leftsizer = new wxBoxSizer( wxHORIZONTAL );

    leftsizer->Add(
        m_glcanvas,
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

    auto make_view3d_control_sizer = [p=this]() {
        p->m_view3d_staticbox = new wxStaticBox(p, wxID_ANY, wxT("3D View"));
        wxBoxSizer *statsizer = new wxStaticBoxSizer( p->m_view3d_staticbox,
                                                      wxVERTICAL );
        auto tbN = new wxButton(p, int(WolfWxID::VIEW3D_NORTH), wxT("N"),
                                wxDefaultPosition, wxSize(30,30) );
        auto tbS = new wxButton(p, int(WolfWxID::VIEW3D_SOUTH), wxT("S"),
                                wxDefaultPosition, wxSize(30,30) );
        auto tbW = new wxButton(p, int(WolfWxID::VIEW3D_WEST), wxT("W"),
                                wxDefaultPosition, wxSize(30,30) );
        auto tbE = new wxButton(p, int(WolfWxID::VIEW3D_EAST), wxT("E"),
                                wxDefaultPosition, wxSize(30,30) );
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

    auto make_side_pane_sizer = [p=this,make_tile_mode_sizer,make_view3d_control_sizer]() {
        wxBoxSizer *topsizer = new wxBoxSizer( wxVERTICAL );
        topsizer->Add(
            mapformat_useuwmf ? make_tile_mode_sizer() :
                make_view3d_control_sizer(),
            wxSizerFlags().Border(wxDOWN|wxUP, 5));
        auto szflags = wxSizerFlags().Align(wxALIGN_CENTER).Border(wxALL,1);
        p->m_tilename_st = new wxStaticText(p, wxID_ANY, wxT(" "));
        topsizer->Add( p->m_tilename_st, szflags );
        p->m_image_spacer = topsizer->Add( 0, 0, 1, wxALL|wxEXPAND, 10 );
        return topsizer;
    };

    leftsizer->Add(
        make_side_pane_sizer(),
        wxSizerFlags().Border(wxALL, 5));

    SetSizerAndFit(leftsizer); // use the sizer for layout and size window
                              // accordingly and prevent it from being resized
                              // to smaller size

    SetIcon(wxICON(sample));

    // Make a menubar
    wxMenu *fileMenu = new wxMenu;
    fileMenu->Append(wxID_NEW);
    fileMenu->Append(Menu_ResetConfig, wxT("&Reset Config"));
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_CLOSE);
    wxMenuBar *menuBar = new wxMenuBar;
    menuBar->Append(fileMenu, wxT("&File"));

    SetMenuBar(menuBar);

    CreateStatusBar();

    SetClientSize(1280, 800);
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
        m[int(WolfWxID::PICKERMODE)] = false;
        m[int(WolfWxID::TILEMODE)] = true;
        m[wxID_EXIT] = false;
        m[int(WolfWxID::PICKER_TEXTURE)] = false;
        m[int(WolfWxID::PICKER_ACTOR)] = false;
        m[int(WolfWxID::NEXT)] = false;
        m[int(WolfWxID::PREV)] = false;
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

    toolBar->AddTool(int(WolfWxID::PICKER), wxT("Picker"),
                     toolBarBitmaps[Tool_picker], wxNullBitmap, wxITEM_NORMAL,
                     wxT("Access the picker"),
                     wxT("The picker allows you to select an object or texture"));

    if (mapformat_useuwmf)
    {
        m_yankmode_choice = new wxChoice(toolBar, int(WolfWxID::YANKMODE), wxDefaultPosition, wxSize(100,-1) );
        m_yankmode_choice->Append(wxT("<Edit>"));
        m_yankmode_choice->Append(wxT("Tile"));
        m_yankmode_choice->Append(wxT("Sector"));
        m_yankmode_choice->Append(wxT("Zone"));
        m_yankmode_choice->Append(wxT("Spot"));
        m_yankmode_choice->Append(wxT("Thing"));
        m_yankmode_choice->Append(wxT("Trigger"));
        m_yankmode_choice->Append(wxT("Texture"));
        toolBar->AddControl(m_yankmode_choice, wxT("Yank Mode"));
        m_yankmode_choice->SetSelection(1);
    }
    else
    {
        m_pickermode_choice = new wxChoice(toolBar, int(WolfWxID::PICKERMODE), wxDefaultPosition, wxSize(100,-1) );
        m_pickermode_choice->Append(wxT("<Edit>"));
        m_pickermode_choice->Append(wxT("Wall"));
        m_pickermode_choice->Append(wxT("Floor"));
        m_pickermode_choice->Append(wxT("Ceiling"));
        m_pickermode_choice->Append(wxT("WallPatch"));
        m_pickermode_choice->Append(wxT("StatActor"));
        m_pickermode_choice->Append(wxT("EnemyActor"));
        m_pickermode_choice->Append(wxT("Door"));
        m_pickermode_choice->Append(wxT("Area"));
        m_pickermode_choice->Append(wxT("ColorIndex"));
        toolBar->AddControl(m_pickermode_choice, wxT("Picker Mode"));
        m_pickermode_choice->SetSelection(1);
    }

    toolBar->AddSeparator();

    toolBar->AddRadioTool(int(WolfWxID::PICKER_TEXTURE), wxT("Texture"),
                          toolBarBitmaps[Tool_save], wxNullBitmap,
                          wxT("Textures"),
                          wxT("Choose a texture"));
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

    toolBar->AddTool(wxID_EXIT, wxT("Close"),
                    toolBarBitmaps[Tool_save], wxNullBitmap, wxITEM_NORMAL,
                    wxT("Close picker"),
                    wxT("Click on this to close the picker"));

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

void MyFrame::OnClose(wxCommandEvent& WXUNUSED(event))
{
    // true is to force the frame to close
    Close(true);
}

void MyFrame::OnNewWindow( wxCommandEvent& WXUNUSED(event) )
{
    new MyFrame();
}

void MyFrame::OnToolLeftClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
    FlushToolWxEvents();
}

#if USE_SETTINGS_DIALOG
void MyFrame::OnPropertySheet(wxCommandEvent& event)
{
    SettingsDialog dialog(this, event.GetId());

    if(dialog.ShowModal() == wxID_OK)
    {
        auto& tool = ED_GetUwmfTool();

        auto thingSel = tool.selectedThing();
        if (thingSel.second)
        {
            dialog.ApplyThingChanges();
        }
    }
}
#endif // USE_SETTINGS_DIALOG

void MyFrame::OnResetConfig(wxCommandEvent& event)
{
    conf_gamedesc[0] = '\0';
    conf_gamepath[0] = '\0';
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
        ED_GetUwmfTool().handleWxEvent(events[n]);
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

void MyFrame::OnView3DControl(int n)
{
    static const std::vector<int> events =
    {
        int(WolfWxID::VIEW3D_NORTH),
        int(WolfWxID::VIEW3D_SOUTH),
        int(WolfWxID::VIEW3D_EAST),
        int(WolfWxID::VIEW3D_WEST),
    };
    ED_GetMapTool().handleWxEvent(events[n]);
    Refresh(false);
    HandleToolWxEvent(events[n]);
}

void MyFrame::OnView3DNorth(wxCommandEvent &event)
{
    OnView3DControl(0);
}

void MyFrame::OnView3DSouth(wxCommandEvent &event)
{
    OnView3DControl(1);
}

void MyFrame::OnView3DEast(wxCommandEvent &event)
{
    OnView3DControl(2);
}

void MyFrame::OnView3DWest(wxCommandEvent &event)
{
    OnView3DControl(3);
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
        int(WolfWxID::YANKMODE_TEXTURE),
    };
    auto sel = event.GetSelection();
    if (sel != wxNOT_FOUND && events[sel] != wxNOT_FOUND)
    {
        auto& tool = ED_GetUwmfTool();
        tool.handleWxEvent(events[sel]);
    }
    Refresh(false);
}

void MyFrame::OnPickermodeChoice(wxCommandEvent& event)
{
    static const std::vector<int> events =
    {
        wxNOT_FOUND,
        int(WolfWxID::PICKERMODE_WALL),
        int(WolfWxID::PICKERMODE_FLOOR),
        int(WolfWxID::PICKERMODE_CEILING),
        int(WolfWxID::PICKERMODE_WALLPATCH),
        int(WolfWxID::PICKERMODE_STATACTOR),
        int(WolfWxID::PICKERMODE_ENEMYACTOR),
        int(WolfWxID::PICKERMODE_DOOR),
        int(WolfWxID::PICKERMODE_AREA),
        int(WolfWxID::PICKERMODE_COLORINDEX),
    };
    auto sel = event.GetSelection();
    if (sel != wxNOT_FOUND && events[sel] != wxNOT_FOUND)
    {
        auto& tool = ED_GetPicker();
        tool.handleWxEvent(events[sel]);
    }
    Refresh(false);
}

void MyFrame::FlushToolWxEvents()
{
    for (int i = 0; i < int(ED_ToolID::ACTIVE); i++)
    {
        auto& tool = ED_GetActiveTool( static_cast<ED_ToolID>(i) );

        using lwlib::Tool;
        for (auto id : tool.flushPendingWxEvents( Tool::GENERAL_EVT ))
        {
            HandleToolWxEvent(id);
        }

        for (auto id : tool.flushPendingWxEvents( Tool::UI_ENABLED_EVT ))
        {
            m_ui_enabled[ id ] = !m_ui_enabled[ id ];
        }
    }

    using namespace lwlib;
    Img* p_img{};
    if( Tool::flushEventedProperty( p_img ) && p_img )
    {
        printf( "%p\n", p_img );
        m_custom_img = p_img;

        wxClientDC dc( this );
        DrawCustomBitmap( dc, p_img );
    }

    ToolProperty::TileName tilename;
    if( Tool::flushEventedProperty( tilename ) )
    {
        std::cerr << tilename.m_val << std::endl;
        m_tilename_st->SetLabel( tilename.m_val );
        m_tilename_st->GetParent()->Layout();
    }
}

void MyFrame::DrawCustomBitmap(wxDC& dc, lwlib::Img* p_img)
{
    auto rect = m_image_spacer->GetRect();

    wxImage image;
    p_img->toWx( image );

    wxBitmap bmp( image.Scale( rect.width,
        rect.width, wxIMAGE_QUALITY_NORMAL ) );

    image.Destroy();

    if (bmp.IsOk())
    {
        dc.SetBrush( *wxGREY_BRUSH );
        rect.height = rect.width;  
        dc.DrawRectangle( rect );

        dc.DrawBitmap( bmp, rect.x, rect.y );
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
            int(WolfWxID::YANKMODE_TEXTURE),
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
    auto pickermode_sel_update = [&]() {
        static const std::vector<int> events =
        {
            wxNOT_FOUND,
            int(WolfWxID::PICKERMODE_WALL),
            int(WolfWxID::PICKERMODE_FLOOR),
            int(WolfWxID::PICKERMODE_CEILING),
            int(WolfWxID::PICKERMODE_WALLPATCH),
            int(WolfWxID::PICKERMODE_STATACTOR),
            int(WolfWxID::PICKERMODE_ENEMYACTOR),
            int(WolfWxID::PICKERMODE_DOOR),
            int(WolfWxID::PICKERMODE_AREA),
            int(WolfWxID::PICKERMODE_COLORINDEX),
        };
        auto it = std::find(std::begin(events),
                            std::end(events), id);
        if (it != events.end())
        {
            auto n = it - std::begin(events);
            m_pickermode_choice->SetSelection(n);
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
    if (mapformat_useuwmf)
        yankmode_sel_update();
    else
        pickermode_sel_update();
    if (mapformat_useuwmf)
        tilemode_val_update();
    picker_category_update();
    if (mapformat_useuwmf)
        tilemode_update();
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

void MyFrame::OnNextClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
}

void MyFrame::OnPrevClick(wxCommandEvent& event)
{
    auto& tool = ED_GetActiveTool();
    tool.handleWxEvent(event.GetId());
    Refresh(false);
}

void MyFrame::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    if( m_custom_img )
    {
        wxPaintDC dc(this);
        DrawCustomBitmap( dc, m_custom_img );
    }
}

void MyFrame::OnResize(wxSizeEvent& event)
{
    Refresh(false);
    event.Skip();
}

void MyFrame::OnContextMenu(wxContextMenuEvent& event)
{
    wxPoint point = event.GetPosition();
    // If from keyboard
    if (point.x == -1 && point.y == -1) {
        wxSize size = GetSize();
        point.x = size.x / 2;
        point.y = size.y / 2;
    } else {
        point = ScreenToClient(point);
    }
    ShowContextMenu(point);
}

void MyFrame::ShowContextMenu(const wxPoint& pos)
{
    wxMenu menu;

    if ( wxGetKeyState(WXK_SHIFT) )
    {
        // when Shift is pressed, demonstrate the use of a simple function
        // returning the id of the item selected in the popup menu
        menu.SetTitle("Choose one of:");
        static const char *choices[] = { "Apple", "Banana", "Cherry" };
        for ( size_t n = 0; n < WXSIZEOF(choices); n++ )
            menu.Append(Menu_PopupChoice + n, choices[n]);

        const int rc = GetPopupMenuSelectionFromUser(menu, pos);
        if ( rc == wxID_NONE )
        {
            wxLogMessage("No selection");
        }
        else
        {
            wxLogMessage("You have selected \"%s\"",
                         choices[rc - Menu_PopupChoice]);
        }
    }
    else // normal case, shift not pressed
    {
        auto CreateEditMenu = []( wxString* title ) {
            wxMenu *menu = new wxMenu;
            menu->Append(int(WolfWxID::YANKMODE_TILE), wxT("T&ile\tI"));
            menu->Append(int(WolfWxID::YANKMODE_SECTOR), wxT("&Sector\tS"));
            menu->Append(int(WolfWxID::YANKMODE_ZONE), wxT("&Zone\tZ"));
            menu->Append(int(WolfWxID::YANKMODE_PREVIEW), wxT("Sp&ot\tO"));
            menu->Append(int(WolfWxID::YANKMODE_THING), wxT("&Thing\tT"));
            menu->Append(int(WolfWxID::YANKMODE_TRIGGER), wxT("T&rigger\tR"));
            menu->Append(int(WolfWxID::YANKMODE_TEXTURE), wxT("T&exture\tE"));
            //menu->AppendSeparator();

            if ( title )
            {
                static size_t m_countDummy;
                title->Printf(wxT("Edit menu &%u"), (unsigned)++m_countDummy);
            }

            return menu;
        };
        menu.Append(int(WolfWxID::YANKMODE), wxT("&Edit"),
                    CreateEditMenu(NULL));
        menu.Append(Menu_SettingsDialog, wxT("&Thing"));
        menu.Append(wxID_COPY, wxT("&Copy\tC"));
        menu.Append(wxID_EXIT, wxT("E&xit\tCtrl-Q"));

        auto& tool = ED_GetUwmfTool();
        if (!tool.selectedThing().second)
        {
            menu.Enable(Menu_SettingsDialog, false);
        }

        PopupMenu(&menu, pos);
    }
}
