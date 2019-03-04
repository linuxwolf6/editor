//////////////////////////////////////
//
// Graphics .H file for .WL6
// IGRAB-ed on Wed Apr 13 06:58:44 1994
//
//////////////////////////////////////

typedef enum {
    // Lump Start
    //H_BJPIC=3,
    //H_CASTLEPIC,                         // 4
    //H_BLAZEPIC,                          // 5
    H_TOPWINDOWPIC=3,                    // 6
    H_LEFTWINDOWPIC,                     // 7
    H_RIGHTWINDOWPIC,                    // 8
    H_BOTTOMINFOPIC,                     // 9

    // Lump Start
    C_OPTIONSPIC,                        // 10
    C_CURSOR1PIC,                        // 11
    C_CURSOR2PIC,                        // 12
    C_NOTSELECTEDPIC,                    // 13
    C_SELECTEDPIC,                       // 14
    //C_FXTITLEPIC,                        // 15
    //C_DIGITITLEPIC,                      // 16
    //C_MUSICTITLEPIC,                     // 17
    C_MOUSELBACKPIC,                     // 18
    C_BABYMODEPIC,                       // 19
    C_EASYPIC,                           // 20
    C_NORMALPIC,                         // 21
    C_HARDPIC,                           // 22
    //C_LOADSAVEDISKPIC,                   // 23
    C_MENUBACKDROPPIC,
    C_DISKLOADING1PIC,                   // 24
    C_DISKLOADING2PIC,                   // 25
    C_CONTROLPIC,                        // 26
    C_CUSTOMIZEPIC,                      // 27
    C_LOADGAMEPIC,                       // 28
    C_SAVEGAMEPIC,                       // 29
    //C_EPISODE1PIC,                       // 30
    //C_EPISODE2PIC,                       // 31
    //C_EPISODE3PIC,                       // 32
    //C_EPISODE4PIC,                       // 33
    //C_EPISODE5PIC,                       // 34
    //C_EPISODE6PIC,                       // 35
    //C_CODEPIC,                           // 36
    //C_TIMECODEPIC,                       // 37
    //C_LEVELPIC,                          // 38
    //C_NAMEPIC,                           // 39
    //C_SCOREPIC,                          // 40
    //C_JOY1PIC,                           // 41
    //C_JOY2PIC,                           // 42

    // Lump Start
    L_GUYPIC,                            // 43
    L_COLONPIC,                          // 44
    L_NUM0PIC,                           // 45
    L_NUM1PIC,                           // 46
    L_NUM2PIC,                           // 47
    L_NUM3PIC,                           // 48
    L_NUM4PIC,                           // 49
    L_NUM5PIC,                           // 50
    L_NUM6PIC,                           // 51
    L_NUM7PIC,                           // 52
    L_NUM8PIC,                           // 53
    L_NUM9PIC,                           // 54
    L_PERCENTPIC,                        // 55
    L_APIC,                              // 56
    L_BPIC,                              // 57
    L_CPIC,                              // 58
    L_DPIC,                              // 59
    L_EPIC,                              // 60
    L_FPIC,                              // 61
    L_GPIC,                              // 62
    L_HPIC,                              // 63
    L_IPIC,                              // 64
    L_JPIC,                              // 65
    L_KPIC,                              // 66
    L_LPIC,                              // 67
    L_MPIC,                              // 68
    L_NPIC,                              // 69
    L_OPIC,                              // 70
    L_PPIC,                              // 71
    L_QPIC,                              // 72
    L_RPIC,                              // 73
    L_SPIC,                              // 74
    L_TPIC,                              // 75
    L_UPIC,                              // 76
    L_VPIC,                              // 77
    L_WPIC,                              // 78
    L_XPIC,                              // 79
    L_YPIC,                              // 80
    L_ZPIC,                              // 81
    L_EXPOINTPIC,                        // 82
    L_APOSTROPHEPIC,                     // 83
    L_GUY2PIC,                           // 84
    L_BJWINSPIC,                         // 85
    STATUSBARPIC,                        // 86
    TITLEPIC,                            // 87
    PG13PIC,                             // 88
    //CREDITSPIC,                          // 89
    HIGHSCORESPIC,                       // 90

    // Lump Start
    //KNIFEPIC,                            // 91
    //GUNPIC,                              // 92
    //MACHINEGUNPIC,                       // 93
    KEY0PIC,
    KEY1PIC,                             // 94
    KEY2PIC,                             // 95
    KEY3PIC,                             // 96
    KEY4PIC,                             // 97
    N_BLANKPIC,                          // 98
    N_0PIC,                              // 99
    N_1PIC,                              // 100
    N_2PIC,                              // 101
    N_3PIC,                              // 102
    N_4PIC,                              // 103
    N_5PIC,                              // 104
    N_6PIC,                              // 105
    N_7PIC,                              // 106
    N_8PIC,                              // 107
    N_9PIC,                              // 108
    FACE1APIC,                           // 109
    FACE1BPIC,                           // 110
    FACE1CPIC,                           // 111
    FACE2APIC,                           // 112
    FACE2BPIC,                           // 113
    FACE2CPIC,                           // 114
    FACE3APIC,                           // 115
    FACE3BPIC,                           // 116
    FACE3CPIC,                           // 117
    FACE4APIC,                           // 118
    FACE4BPIC,                           // 119
    FACE4CPIC,                           // 120
    FACE5APIC,                           // 121
    FACE5BPIC,                           // 122
    FACE5CPIC,                           // 123
    FACE6APIC,                           // 124
    FACE6BPIC,                           // 125
    FACE6CPIC,                           // 126
    FACE7APIC,                           // 127
    FACE7BPIC,                           // 128
    FACE7CPIC,                           // 129
    FACE8APIC,                           // 130
    GOTGATLINGPIC,                       // 131
    MUTANTBJPIC,                         // 132
    PAUSEDPIC,                           // 133
    GETPSYCHEDPIC,                       // 134
    SIGNONPIC,                           // 135
    MEDKITPIC,                           // 136
    WIRECUTTERSPIC,                      // 137
    ANTIDOTEPIC,                         // 138
    NOWIRECUTTERSPIC,                    // 139
    INFECTFACE1APIC,                     // 140
    INFECTFACE1BPIC,                     // 141
    INFECTFACE1CPIC,                     // 142
    INFECTFACE2APIC,                     // 143
    INFECTFACE2BPIC,                     // 144
    INFECTFACE2CPIC,                     // 145
    INFECTFACE3APIC,                     // 146
    INFECTFACE3BPIC,                     // 147
    INFECTFACE3CPIC,                     // 148
    INFECTFACE4APIC,                     // 149
    INFECTFACE4BPIC,                     // 150
    INFECTFACE4CPIC,                     // 151
    INFECTFACE5APIC,                     // 152
    INFECTFACE5BPIC,                     // 153
    INFECTFACE5CPIC,                     // 154
    INFECTFACE6APIC,                     // 155
    INFECTFACE6BPIC,                     // 156
    INFECTFACE6CPIC,                     // 157
    INFECTFACE7APIC,                     // 158
    INFECTFACE7BPIC,                     // 159
    INFECTFACE7CPIC,                     // 160
    INFECTFACE8APIC,                     // 161
    INFECTGOTGATLINGPIC,                 // 162
    MECHASTATUSBARPIC,                   // 163
    GUYKNIFE1PIC,                        // 164
    GUYKNIFE2PIC,                        // 165
    GUYKNIFE3PIC,                        // 166
    GUYKNIFE4PIC,                        // 167
    GUYKNIFE5PIC,                        // 168
    GUYKNIFE6PIC,                        // 169
    GUYKNIFE7PIC,                        // 170
    GUYKNIFE8PIC,                        // 171
    GUYWIRECUTTERS1PIC,                  // 172
    GUYWIRECUTTERS2PIC,                  // 173
    GUYWIRECUTTERS3PIC,                  // 174
    GUYWIRECUTTERS4PIC,                  // 175
    GUYWIRECUTTERS5PIC,                  // 176
    GUYWIRECUTTERS6PIC,                  // 177
    GUYWIRECUTTERS7PIC,                  // 178
    GUYWIRECUTTERS8PIC,                  // 179
    GUYLUGER1PIC,                        // 180
    GUYLUGER2PIC,                        // 181
    GUYLUGER3PIC,                        // 182
    GUYLUGER4PIC,                        // 183
    GUYLUGER5PIC,                        // 184
    GUYLUGER6PIC,                        // 185
    GUYLUGER7PIC,                        // 186
    GUYLUGER8PIC,                        // 187
    GUYKAR98K1PIC,                       // 188
    GUYKAR98K2PIC,                       // 189
    GUYKAR98K3PIC,                       // 190
    GUYKAR98K4PIC,                       // 191
    GUYKAR98K5PIC,                       // 192
    GUYKAR98K6PIC,                       // 193
    GUYKAR98K7PIC,                       // 194
    GUYKAR98K8PIC,                       // 195
    GUYSNIPER1PIC,                       // 196
    GUYSNIPER2PIC,                       // 197
    GUYSNIPER3PIC,                       // 198
    GUYSNIPER4PIC,                       // 199
    GUYSNIPER5PIC,                       // 200
    GUYSNIPER6PIC,                       // 201
    GUYSNIPER7PIC,                       // 202
    GUYSNIPER8PIC,                       // 203
    GUYMP401PIC,                         // 204
    GUYMP402PIC,                         // 205
    GUYMP403PIC,                         // 206
    GUYMP404PIC,                         // 207
    GUYMP405PIC,                         // 208
    GUYMP406PIC,                         // 209
    GUYMP407PIC,                         // 210
    GUYMP408PIC,                         // 211
    GUYSTG441PIC,                        // 212
    GUYSTG442PIC,                        // 213
    GUYSTG443PIC,                        // 214
    GUYSTG444PIC,                        // 215
    GUYSTG445PIC,                        // 216
    GUYSTG446PIC,                        // 217
    GUYSTG447PIC,                        // 218
    GUYSTG448PIC,                        // 219
    GUYSHOTGUN1PIC,                      // 220
    GUYSHOTGUN2PIC,                      // 221
    GUYSHOTGUN3PIC,                      // 222
    GUYSHOTGUN4PIC,                      // 223
    GUYSHOTGUN5PIC,                      // 224
    GUYSHOTGUN6PIC,                      // 225
    GUYSHOTGUN7PIC,                      // 226
    GUYSHOTGUN8PIC,                      // 227
    GUYFLAMETHROWER1PIC,                 // 228
    GUYFLAMETHROWER2PIC,                 // 229
    GUYFLAMETHROWER3PIC,                 // 230
    GUYFLAMETHROWER4PIC,                 // 231
    GUYFLAMETHROWER5PIC,                 // 232
    GUYFLAMETHROWER6PIC,                 // 233
    GUYFLAMETHROWER7PIC,                 // 234
    GUYFLAMETHROWER8PIC,                 // 235
    GUYCHAINGUN1PIC,                     // 236
    GUYCHAINGUN2PIC,                     // 237
    GUYCHAINGUN3PIC,                     // 238
    GUYCHAINGUN4PIC,                     // 239
    GUYCHAINGUN5PIC,                     // 240
    GUYCHAINGUN6PIC,                     // 241
    GUYCHAINGUN7PIC,                     // 242
    GUYCHAINGUN8PIC,                     // 243
    GUYPANZERSCHRECK1PIC,                // 244
    GUYPANZERSCHRECK2PIC,                // 245
    GUYPANZERSCHRECK3PIC,                // 246
    GUYPANZERSCHRECK4PIC,                // 247
    GUYPANZERSCHRECK5PIC,                // 248
    GUYPANZERSCHRECK6PIC,                // 249
    GUYPANZERSCHRECK7PIC,                // 250
    GUYPANZERSCHRECK8PIC,                // 251
    GUYCYRINGE1PIC,                      // 252
    GUYCYRINGE2PIC,                      // 253
    GUYCYRINGE3PIC,                      // 254
    GUYCYRINGE4PIC,                      // 255
    GUYCYRINGE5PIC,                      // 256
    GUYCYRINGE6PIC,                      // 257
    GUYCYRINGE7PIC,                      // 258
    GUYCYRINGE8PIC,                      // 259
    GUYMECHA1PIC,                        // 260
    GUYMECHA2PIC,                        // 261
    GUYMECHA3PIC,                        // 262
    GUYMECHA4PIC,                        // 263
    GUYMECHA5PIC,                        // 264
    GUYMECHA6PIC,                        // 265
    GUYMECHA7PIC,                        // 266
    GUYMECHA8PIC,                        // 267
    ENDCREDITS1PIC,                      // 268
    ENDCREDITS2PIC,                      // 269
    ENDCREDITS3PIC,                      // 270
    ENDCREDITS4PIC,                      // 271
    ENDCREDITS5PIC,                      // 272
    ENDCREDITS6PIC,                      // 273
    ENDCREDITS7PIC,                      // 274
    ENDCREDITS8PIC,                      // 275
    LASTPIC,                             // 276

    ORDERSCREEN,
    ERRORSCREEN,                         // 137
    T_HELPART,                           // 138
    T_DEMO0,                             // 139
    T_DEMO1,                             // 140
    T_DEMO2,                             // 141
    T_DEMO3,                             // 142
    T_ENDART1,                           // 143
    T_ENDART2,                           // 144
    T_ENDART3,                           // 145
    T_ENDART4,                           // 146
    T_ENDART5,                           // 147
    T_ENDART6,                           // 148
    ENUMEND,
} graphicnums;

//
// Data LUMPs
//
#define README_LUMP_START		H_TOPWINDOWPIC
#define README_LUMP_END			H_BOTTOMINFOPIC

#define CONTROLS_LUMP_START		C_OPTIONSPIC
#define CONTROLS_LUMP_END		C_SAVEGAMEPIC

#define LEVELEND_LUMP_START		L_GUYPIC
#define LEVELEND_LUMP_END		L_BJWINSPIC

#define LATCHPICS_LUMP_START		KEY0PIC
#define LATCHPICS_LUMP_END		(LASTPIC - 1)

#define STARTPICS    3


//
// Amount of each data item
//
#define NUMCHUNKS    ENUMEND
#define NUMFONT      2
#define NUMFONTM     0
#define NUMPICS      (LASTPIC-STARTPICS)
#define NUMPICM      0
#define NUMSPRITES   0
#define NUMTILE8     72
#define NUMTILE8M    0
#define NUMTILE16    0
#define NUMTILE16M   0
#define NUMTILE32    0
#define NUMTILE32M   0
#define NUMEXTERNS   13
//
// File offsets for data items
//
#define STRUCTPIC    0

#define STARTFONT    1
#define STARTFONTM   3
//#define STARTPICS    3
#define STARTPICM    LASTPIC
#define STARTSPRITES LASTPIC
#define STARTTILE8   LASTPIC
#define STARTTILE8M  (LASTPIC+1)
#define STARTTILE16  (LASTPIC+1)
#define STARTTILE16M (LASTPIC+1)
#define STARTTILE32  (LASTPIC+1)
#define STARTTILE32M (LASTPIC+1)
#define STARTEXTERNS (LASTPIC+1)

//
// Thank you for using IGRAB!
//
