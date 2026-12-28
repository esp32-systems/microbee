// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_keyboard.c
//      Purpose :   The two keyboards, and typing by itself
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The first has 64 keys and no port. Bits 4 to 9 of each address that the 6545 sends out choose one, and if it is down that is the
//      light pen's input. The 256TC's has its own processor, which sends a code when a key goes down (with bit 7) or up. They wait in a
//      queue of 9.
//
//      On the first, the keys that are pressed on the PC give the characters that they have, so some change SHIFT. But the digits have
//      what the MicroBee has above them : 2 is ", as on a British keyboard.
//
//          Pause, End BREAK        Home LINE FEED      Caps Lock LOCK      ` @ and `       # ^ and ~       Shift - _
//
//      It has no arrows. Those are CTRL with E, X, S and D, as WordStar has them, which is what the ROMs' menus look for. A Premium has
//      real ones, where the first has nothing. On the 256TC every key is where it is on a PC.
//

#include <string.h>
#include "common_module.h"
#include "microbee_module.h"
#include "keyboard_module.h"
#include "hid_module.h"
#include "usb_keycodes.h"

#define S               (0x80)                                                      // With SHIFT
#define CTL             (0x100)                                                     // With CTRL
#define LETTER(c)       ((c) - '@')                                                 // @ to ^
#define DIGIT(n)        (32 + (n))                                                  // 0 to 9, then : ; , - . /
#define K_DEL           (31)
#define K_ESC           (48)
#define K_BACK          (49)
#define K_TAB           (50)
#define K_LINEFEED      (51)
#define K_RETURN        (52)
#define K_LOCK          (53)
#define K_BREAK         (54)
#define K_SPACE         (55)
#define K_UP            (56)                                                        // The Premium's
#define K_CTRL          (57)
#define K_DOWN          (58)
#define K_LEFT          (59)
#define K_RIGHT         (62)
#define K_SHIFT         (63)
#define SAME            (0xFFF)                                                     // Shifted, it is the same key with SHIFT

static const struct { uint8_t key;uint16_t code,shifted; } keyMap[] = {
    { KEY_ENTER,K_RETURN,SAME },{ KEY_KPENTER,K_RETURN,SAME },{ KEY_SPACE,K_SPACE,SAME },{ KEY_ESC,K_ESC,SAME },{ KEY_TAB,K_TAB,SAME },
    { KEY_BACKSPACE,K_BACK,SAME },{ KEY_DELETE,K_DEL,SAME },{ KEY_HOME,K_LINEFEED,SAME },{ KEY_END,K_BREAK,SAME },{ KEY_PAUSE,K_BREAK,SAME },
    { KEY_CAPSLOCK,K_LOCK,SAME },
    { KEY_MINUS,DIGIT(13),K_DEL|S },{ KEY_EQUAL,DIGIT(13)|S,DIGIT(11)|S },{ KEY_COMMA,DIGIT(12),SAME },{ KEY_DOT,DIGIT(14),SAME },
    { KEY_SLASH,DIGIT(15),SAME },{ KEY_SEMICOLON,DIGIT(11),DIGIT(10) },{ KEY_APOSTROPHE,DIGIT(7)|S,DIGIT(2)|S },
    { KEY_LEFTBRACE,LETTER('['),SAME },{ KEY_RIGHTBRACE,LETTER(']'),SAME },{ KEY_BACKSLASH,LETTER('\\'),SAME },{ KEY_102ND,LETTER('\\'),SAME },
    { KEY_GRAVE,LETTER('@'),SAME },{ KEY_HASHTILDE,LETTER('^'),SAME },
    { KEY_KPASTERISK,DIGIT(10)|S,SAME },{ KEY_KPPLUS,DIGIT(11)|S,SAME },{ KEY_KPMINUS,DIGIT(13),SAME },{ KEY_KPSLASH,DIGIT(15),SAME },
    { KEY_KPDOT,DIGIT(14),SAME }
};

#define N_SHIFT         (0x67)                                                      // The 256TC's
#define N_CTRL          (0x6F)
#define N_ALT           (0x77)
#define N_CODES         (128)

static const struct { uint8_t key,code; } newMap[] = {
    { KEY_F1,0x00 },{ KEY_ESC,0x01 },{ KEY_TAB,0x02 },{ KEY_END,0x03 },{ KEY_PAUSE,0x03 },{ KEY_KP0,0x05 },{ KEY_KPDOT,0x06 },{ KEY_SPACE,0x07 },
    { KEY_F2,0x08 },{ KEY_1,0x09 },{ KEY_Q,0x0A },{ KEY_A,0x0B },{ KEY_CAPSLOCK,0x0D },{ KEY_HOME,0x0E },{ KEY_INSERT,0x0F },
    { KEY_F3,0x10 },{ KEY_2,0x11 },{ KEY_W,0x12 },{ KEY_S,0x13 },{ KEY_KPPLUS,0x14 },{ KEY_KP2,0x15 },{ KEY_KP3,0x16 },{ KEY_Z,0x17 },
    { KEY_F4,0x18 },{ KEY_3,0x19 },{ KEY_E,0x1A },{ KEY_D,0x1B },{ KEY_KPMINUS,0x1C },{ KEY_KP5,0x1D },{ KEY_KP6,0x1E },{ KEY_X,0x1F },
    { KEY_F5,0x20 },{ KEY_4,0x21 },{ KEY_R,0x22 },{ KEY_F,0x23 },{ KEY_KPASTERISK,0x24 },{ KEY_KP8,0x25 },{ KEY_KP9,0x26 },{ KEY_C,0x27 },
    { KEY_F6,0x28 },{ KEY_5,0x29 },{ KEY_T,0x2A },{ KEY_G,0x2B },{ KEY_KP7,0x2C },{ KEY_KP1,0x2D },{ KEY_KP4,0x2E },{ KEY_V,0x2F },
    { KEY_F7,0x30 },{ KEY_6,0x31 },{ KEY_Y,0x32 },{ KEY_H,0x33 },{ KEY_KPSLASH,0x34 },{ KEY_DOWN,0x35 },{ KEY_RIGHT,0x36 },{ KEY_B,0x37 },
    { KEY_F8,0x38 },{ KEY_7,0x39 },{ KEY_U,0x3A },{ KEY_J,0x3B },{ KEY_LEFT,0x3D },{ KEY_N,0x3F },
    { KEY_F9,0x40 },{ KEY_8,0x41 },{ KEY_I,0x42 },{ KEY_K,0x43 },{ KEY_UP,0x46 },{ KEY_M,0x47 },
    { KEY_F10,0x48 },{ KEY_9,0x49 },{ KEY_O,0x4A },{ KEY_L,0x4B },{ KEY_BACKSPACE,0x4D },{ KEY_ENTER,0x4E },{ KEY_KPENTER,0x4E },{ KEY_COMMA,0x4F },
    { KEY_F11,0x50 },{ KEY_0,0x51 },{ KEY_P,0x52 },{ KEY_SEMICOLON,0x53 },{ KEY_DELETE,0x54 },{ KEY_GRAVE,0x55 },{ KEY_BACKSLASH,0x56 },
    { KEY_HASHTILDE,0x56 },{ KEY_DOT,0x57 },
    { KEY_F12,0x58 },{ KEY_MINUS,0x59 },{ KEY_LEFTBRACE,0x5A },{ KEY_APOSTROPHE,0x5B },{ KEY_EQUAL,0x5D },{ KEY_RIGHTBRACE,0x5E },{ KEY_SLASH,0x5F },
    { KEY_LEFTSHIFT,N_SHIFT },{ KEY_RIGHTSHIFT,N_SHIFT },{ KEY_LEFTCTRL,N_CTRL },{ KEY_RIGHTCTRL,N_CTRL },{ KEY_LEFTALT,N_ALT },{ KEY_RIGHTALT,N_ALT }
};

#define QUEUE           (9)
#define DEAD            (64)                                                        // A stick this near its middle is there

static uint64_t keys = 0;                                                           // What is down on the first keyboard
static bool isDown[N_CODES],wasDown[N_CODES];                                       // and on the 256TC's
static uint8_t queue[QUEUE];
static int waiting = 0;
static uint8_t latest = 0;

// *******************************************************************************************
//
//                                          Typing
//
// *******************************************************************************************

#define DOWN_FRAMES     (3)
#define KEY_FRAMES      (6)
#define LINE_FRAMES     (20)                                                        // After RETURN, for BASIC to do it

static char typing[4096];
static int typeAt = -1,typeFrame = 0;                                               // -1 : not typing

void KEYType(const char *text) {
    snprintf(typing,sizeof(typing),"%s",text);
    typeAt = typeFrame = 0;
}
bool KEYIsTyping(void) { return typeAt >= 0; }

/**
 * @brief      The first keyboard's key for a character. Control codes are typed with CTRL, but for those that have a key.
 */
static int _Code(char c) {
    static const char plain[] = "0123456789:;,-./",over[] = " !\"#$%&'()*+<=>?";
    const char *p = (c == '\0') ? NULL : strchr(plain,c);
    if (p != NULL) return DIGIT(p - plain);
    if (c == ' ') return K_SPACE;
    p = (c == '\0') ? NULL : strchr(over,c);
    if (p != NULL) return DIGIT(p - over) | S;
    if (c >= 'a' && c <= 'z') return LETTER(c - 32);
    if (c >= 'A' && c <= 'Z') return LETTER(c) | S;
    if (c >= '@' && c <= '^') return LETTER(c);
    if (c == '_') return K_DEL | S;
    if (c >= '`' && c <= '~') return (c - '`') | S;
    if (c == '\n' || c == '\r') return K_RETURN;
    if (c == '\t') return K_TAB;
    if (c == 27) return K_ESC;
    if (c == 8) return K_BACK;
    if (c == 127) return K_DEL;
    return (c > 0 && c < 27) ? c | CTL : -1;
}

/**
 * @brief      The 256TC's key, as the PC's American one.
 */
static int _NewCode(char c) {
    static const char plain[] = "1234567890-=[];'`\\,./",over[] = "!@#$%^&*()_+{}:\"~|<>?";
    static const uint8_t codes[] = { 0x09,0x11,0x19,0x21,0x29,0x31,0x39,0x41,0x49,0x51,0x59,0x5D,0x5A,0x5E,0x53,0x5B,0x55,0x56,0x4F,0x57,0x5F };
    static const uint8_t letters[] = { 0x0B,0x37,0x27,0x1B,0x1A,0x23,0x2B,0x33,0x42,0x3B,0x43,0x4B,0x47,0x3F,0x4A,0x52,0x0A,0x22,0x13,0x2A,0x3A,0x2F,0x12,0x1F,0x32,0x17 };
    const char *p = (c == '\0') ? NULL : strchr(plain,c);
    if (p != NULL) return codes[p - plain];
    p = (c == '\0') ? NULL : strchr(over,c);
    if (p != NULL) return codes[p - over] | S;
    if (c >= 'a' && c <= 'z') return letters[c - 'a'];
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'] | S;
    if (c == ' ') return 0x07;
    if (c == '\n' || c == '\r') return 0x4E;
    if (c == '\t') return 0x02;
    if (c == 27) return 0x01;
    if (c == 8) return 0x4D;
    return (c > 0 && c < 27) ? letters[c - 1] | CTL : -1;
}

/**
 * @return     The key that is being typed, or -1
 */
static int _Typed(void) {
    if (typeAt < 0) return -1;
    const char c = typing[typeAt];
    if (c == '\0') { typeAt = -1;return -1; }
    const int code = (typeFrame >= DOWN_FRAMES) ? -1 : (bee.has & HAS_NEW_KEYS) ? _NewCode(c) : _Code(c);
    if (++typeFrame >= ((c == '\n') ? LINE_FRAMES : KEY_FRAMES)) { typeFrame = 0;typeAt++; }
    return code;
}

// *******************************************************************************************
//
//                                      What is pressed
//
// *******************************************************************************************

static void _Press(int key) { keys |= 1ULL << (key & 63); }

#define KEYS            (256)
static bool isOld[KEYS];                                                            // Down since before a restart

/**
 * @brief      What is down now isn't for the MicroBee, until it is let go. It may be what chose "Restart" in the menu.
 */
void KEYIgnoreDown(void) { for (int i = 0;i < KEYS;i++) isOld[i] = KBDIsUSBKeyDown(i); }

enum { PAD_UP = 1,PAD_DOWN = 2,PAD_LEFT = 4,PAD_RIGHT = 8,PAD_FIRE = 16 };
static int pad = 0;                                                                 // The first gamepad : the arrows and the space bar, and the joystick
static int stick = 0;                                                               // From KEYSetStick

static bool _IsDown(int key) {
    static const uint8_t pads[5] = { KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT,KEY_SPACE };
    for (int i = 0;i < 5 && pad != 0;i++) if (pads[i] == key && (pad & (1 << i))) return true;
    return !isOld[key] && KBDIsUSBKeyDown(key);
}

static void _ReadPad(void) {
    const HIDGAMEPAD *p = HIDReadGamepad(0);
    pad = 0;
    if (p == NULL || !p->connected) return;
    const int x = (p->dx != 0) ? p->dx * 128 : p->lx,y = (p->dy != 0) ? p->dy * 128 : p->ly;
    pad = ((y < -DEAD) ? PAD_UP : 0) | ((y > DEAD) ? PAD_DOWN : 0) | ((x < -DEAD) ? PAD_LEFT : 0) | ((x > DEAD) ? PAD_RIGHT : 0) |
          ((p->a || p->b || p->x || p->y) ? PAD_FIRE : 0);
}

/**
 * @brief      The joystick, on the parallel port. Each line is low when it is on : bits 0 to 3 up, down, left and right, and 7 to fire.
 */
uint8_t KEYReadStick(void) { const int all = pad | stick;return ~((all & 15) | ((all & PAD_FIRE) ? 0x80 : 0)); }
void KEYSetStick(int bits) { stick = bits; }

/**
 * @brief      The 256TC's : put what has changed in its queue.
 */
static void _UpdateNew(int typed) {
    memset(isDown,0,sizeof(isDown));
    for (unsigned i = 0;i < sizeof(newMap) / sizeof(newMap[0]);i++) if (_IsDown(newMap[i].key)) isDown[newMap[i].code] = true;
    if (typed >= 0) {
        isDown[typed & 0x7F] = true;
        if (typed & S) isDown[N_SHIFT] = true;
        if (typed & CTL) isDown[N_CTRL] = true;
    }
    for (int i = N_CODES - 1;i >= 0;i--) {                                          // (SHIFT and CTRL first)
        if (isDown[i] == wasDown[i] || waiting == QUEUE) continue;
        wasDown[i] = isDown[i];
        queue[waiting++] = i | (isDown[i] ? 0x80 : 0);
    }
}

static void _Update(int typed) {
    const bool wasShift = _IsDown(KEY_LEFTSHIFT) || _IsDown(KEY_RIGHTSHIFT);
    bool isShift = wasShift;
    keys = 0;
    for (int i = 0;i < 26;i++) if (_IsDown(KEY_A + i)) _Press(LETTER('A' + i));
    for (int i = 0;i < 10;i++) if (_IsDown(KEY_1 + i) || _IsDown(KEY_KP1 + i)) _Press(DIGIT((i + 1) % 10));
    for (unsigned i = 0;i < sizeof(keyMap) / sizeof(keyMap[0]);i++) if (_IsDown(keyMap[i].key)) {
        if (wasShift && keyMap[i].shifted == SAME) { _Press(keyMap[i].code);continue; }
        const int code = wasShift ? keyMap[i].shifted : keyMap[i].code;
        _Press(code);
        isShift = (code & S) != 0;
    }
    static const struct { uint8_t key,real;char letter; } arrows[4] = { { KEY_UP,K_UP,'E' },{ KEY_DOWN,K_DOWN,'X' },{ KEY_LEFT,K_LEFT,'S' },{ KEY_RIGHT,K_RIGHT,'D' } };
    for (int i = 0;i < 4;i++) if (_IsDown(arrows[i].key)) {
        if (bee.has & HAS_PREMIUM) _Press(arrows[i].real); else { _Press(LETTER(arrows[i].letter));_Press(K_CTRL); }
    }
    if (_IsDown(KEY_LEFTCTRL) || _IsDown(KEY_RIGHTCTRL)) _Press(K_CTRL);
    if (typed >= 0) { _Press(typed);isShift |= (typed & S) != 0;if (typed & CTL) _Press(K_CTRL); }
    if (isShift) _Press(K_SHIFT);
}

void KEYUpdate(void) {
    for (int i = 0;i < KEYS;i++) if (!KBDIsUSBKeyDown(i)) isOld[i] = false;
    _ReadPad();
    const int typed = _Typed();
    if (bee.has & HAS_NEW_KEYS) { keys = 0;_UpdateNew(typed); } else _Update(typed);
}

void KEYReset(void) {
    keys = 0;waiting = 0;latest = 0;
    memset(wasDown,0,sizeof(wasDown));
}

// *******************************************************************************************
//
//                                  What the machine sees
//
// *******************************************************************************************

bool KEEPINRAM(KEYIsAny)(void) { return keys != 0; }
bool KEEPINRAM(KEYSeen)(uint16_t address) { return (keys >> ((address >> 4) & 63)) & 1; }
bool KEEPINRAM(KEYHasNew)(void) { return waiting != 0; }

/**
 * @brief      The port keeps the last code when there are no more. The 256TC's self test reads it 256 times, and looks at what is left.
 */
uint8_t KEYReadNew(void) {
    if (waiting > 0) { latest = queue[0];waiting--;memmove(queue,queue + 1,QUEUE - 1); }
    return latest;
}
