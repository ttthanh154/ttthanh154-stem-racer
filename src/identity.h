// The renderer, VERSIONINFO resource and installers use these same titles.
#define KEYBOARD_TITLE "Xe đua “Thông thái” (Bàn phím)"
#define GESTURE_TITLE "Xe đua “Thông thái” (Cử chỉ)"
#ifdef RACER_KEYS
#define GAME_TITLE KEYBOARD_TITLE
#define GAME_ID "vn.pytalents.stemracer"
#else
#define GAME_TITLE GESTURE_TITLE
#define GAME_ID "vn.pytalents.stemracer.motion"
#endif
#define GAME_VERSION "1.5.3"
#define GAME_VERSION_NUM 1,5,3,0
