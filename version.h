#ifndef _VERSION_H_
#define _VERSION_H_

#ifndef VERSIONALREADYCHOSEN              // used for batch compiling

/* Defines used for different versions */

//#define SPEAR
//#define SPEARDEMO
//#define UPLOAD
#define GOODTIMES
#define CARMACIZED
//#define APOGEE_1_0
//#define APOGEE_1_1
//#define APOGEE_1_2

#define SEAMLESSLEVELS
#define VIEASM
//#define GAMEFILEEXT "sod"

/*
    Wolf3d Full v1.1 Apogee (with ReadThis)   - define CARMACIZED and APOGEE_1_1
    Wolf3d Full v1.4 Apogee (with ReadThis)   - define CARMACIZED
    Wolf3d Full v1.4 GT/ID/Activision         - define CARMACIZED and GOODTIMES
    Wolf3d Shareware v1.0                     - define UPLOAD and APOGEE_1_0
    Wolf3d Shareware v1.1                     - define CARMACIZED and UPLOAD and APOGEE_1_1
    Wolf3d Shareware v1.2                     - define CARMACIZED and UPLOAD and APOGEE_1_2
    Wolf3d Shareware v1.4                     - define CARMACIZED and UPLOAD
    Spear of Destiny Full and Mission Disks   - define CARMACIZED and SPEAR
                                                (and GOODTIMES for no FormGen quiz)
    Spear of Destiny Demo                     - define CARMACIZED and SPEAR and SPEARDEMO
*/

#endif

//#define USE_FEATUREFLAGS    // Enables the level feature flags (see bottom of wl_def.h)
#define USE_SHADING         // Enables shading support (see wl_shade.cpp)
#define USE_DIR3DSPR        // Enables directional 3d sprites (see wl_dir3dspr.cpp)
//#define USE_FLOORCEILINGTEX // Enables floor and ceiling textures stored in the third mapplane (see wl_floorceiling.cpp)
#define USE_FLOORCEILINGRENDER
//#define USE_HIRES           // Enables high resolution textures/sprites (128x128)
//#define USE_PARALLAX 16     // Enables parallax sky with 16 textures per sky (see wl_parallax.cpp)
//#define USE_CLOUDSKY        // Enables cloud sky support (see wl_cloudsky.cpp)
#define USE_STARSKY         // Enables star sky support (see wl_atmos.cpp)
#define USE_RAIN            // Enables rain support (see wl_atmos.cpp)
//#define USE_SNOW            // Enables snow support (see wl_atmos.cpp)
#define USE_READTHIS        // Enables help text in the main menu
#define USE_RAND            // Enables the C++ random number generator
#define USE_SOUNDDIR        // Enables separate directories for sounds and music
#define AUTOINTER           // Enables BrotherTank's intermission text (see wl_text.cpp)
#define MAPNAME             // Enables map names being displayed on the "GET PSYCHED!" screen
#define USE_WALLPATCHES     // Enables wall patches support
#define WEAPONBOBBLE        // Weapon bobbing feature
//#define USE_ELEVATORS       // Elevator support
//#define USE_BIGMAPS         // Enables 128x128 maps
#define USE_NOELEVATORS     // Disables tile offset for elevators

#define DEBUGKEYS             // Comment this out to compile without the Tab debug keys
//#define ARTSEXTERN
#define DEMOSEXTERN
#define PLAYDEMOLIKEORIGINAL  // When playing or recording demos, several bug fixes do not take
                              // effect to let the original demos work as in the original Wolf3D v1.4
                              // (actually better, as the second demo rarely worked)
//#define USE_LIVES

//#define LOADGAME_CONFIRMATION

// nb format
//#define USE_NBDOORS
//#define USE_NBHEIGHTS // Enables floor and ceiling heights using an extra plane.
//#define USE_NBFLOORS // Enables floor/ceil tile drawing for nb

#endif
