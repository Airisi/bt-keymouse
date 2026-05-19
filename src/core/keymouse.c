/********** Bluetooth HID keyboard and mouse (virtual) **********

Based on btferret HID example - modified for virtual control
No physical /dev/input/mouse0 required.

Keys:
  = (ASCII 61)  = Run test sequence (2s delay, then keyboard + mouse test)
  ESC           = Stop server

*********************************/
#include "keymouse.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

static pthread_mutex_t keymouse_mutex = PTHREAD_MUTEX_INITIALIZER;

void keymouse_lock(void)   { pthread_mutex_lock(&keymouse_mutex); }
void keymouse_unlock(void) { pthread_mutex_unlock(&keymouse_mutex); }

int lecallback(int clientnode,int op,int cticn);
void run_test_sequence(void);

unsigned char reportmap[99] = {0x05,0x01,0x09,0x06,0xA1,0x01,0x85,0x01,0x05,0x07,0x19,0xE0,0x29,0xE7,0x15,0x00,
                               0x25,0x01,0x75,0x01,0x95,0x08,0x81,0x02,0x95,0x01,0x75,0x08,0x81,0x01,0x95,0x06,
                               0x75,0x08,0x15,0x00,0x25,0x65,0x05,0x07,0x19,0x00,0x29,0x65,0x81,0x00,0xC0,
                               0x05,0x01,0x09,0x02,0xA1,0x01,0x85,0x02,0x09,0x01,0xA1,0x00,0x05,0x09,0x19,0x01,
                               0x29,0x03,0x15,0x00,0x25,0x01,0x95,0x03,0x75,0x01,0x81,0x02,0x95,0x01,0x75,0x05,
                               0x81,0x01,0x05,0x01,0x09,0x30,0x09,0x31,0x15,0x81,0x25,0x7F,0x75,0x08,0x95,0x02,
                               0x81,0x06,0xC0,0xC0};

unsigned char report[8] = {0,0,0,0,0,0,0,0};
unsigned char *name = "HID";
unsigned char appear[2] = {0xC1,0x03};
unsigned char pnpinfo[7] = {0x02,0x6B,0x1D,0x46,0x02,0x37,0x05};
unsigned char protocolmode[1] = {0x01};
unsigned char hidinfo[4] = {0x01,0x11,0x00,0x02};

int keymouse_init()
  {
  unsigned char uuid[2],randadd[6];

  if(init_blue("keymouse.txt") == 0)
    return(0);

  if(localnode() != 1)
    {
    printf("ERROR - Edit keymouse.txt to set ADDRESS = %s\n",device_address(localnode()));
    return(0);
    }

  uuid[0] = 0x2A; uuid[1] = 0x00;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),name,3);

  uuid[0] = 0x2A; uuid[1] = 0x01;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),appear,0);

  uuid[0] = 0x2A; uuid[1] = 0x4E;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),protocolmode,0);

  uuid[0] = 0x2A; uuid[1] = 0x4A;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),hidinfo,0);

  uuid[0] = 0x2A; uuid[1] = 0x4B;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),reportmap,0);

  uuid[0] = 0x2A; uuid[1] = 0x4D;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),report,0);

  uuid[0] = 0x2A; uuid[1] = 0x50;
  write_ctic(localnode(),find_ctic_index(localnode(),UUID_2,uuid),pnpinfo,0);

  randadd[0] = 0xD3;
  randadd[1] = 0x56;
  randadd[2] = 0xD6;
  randadd[3] = 0x74;
  randadd[4] = 0x33;
  randadd[5] = 0x06;
  set_le_random_address(randadd);

  keys_to_callback(KEY_ON,0);
  set_le_wait(20000);

  le_pair(localnode(),JUST_WORKS,0);
  set_flags(FAST_TIMER,FLAG_ON);

  for (;;)
    {
    le_server(lecallback,20);
    save_pair_info();
    printf("BLE disconnected, restarting server...\n");
    sleep_ms(1000);
    }

  return(1);
  }


int lecallback(int clientnode,int op,int cticn)
  {
  if(op == LE_CONNECT)
    {
    printf("Connected OK.\n");
    save_pair_info();
    }

  if(op == LE_DISCONNECT)
    {
    printf("Client disconnected.\n");
    save_pair_info();
    }

  return(SERVER_CONTINUE);
  }


/*********** TEST SEQUENCE *********
  1. Wait 2 seconds
  2. Type "Hello btferret!\n"
  3. Mouse: move right, click left, move down, click right
********************************/

void run_test_sequence(void)
  {
  int i;
  const char *text = "Hello btferret!";
  int len = strlen(text);

  // Wait 2 seconds before starting
  printf("  Waiting 2s...\n");
  sleep_ms(2000);

  // --- Keyboard test: type text then Enter ---
  printf("  Typing: %s\n", text);
  for(i = 0; i < len; i++)
    {
    send_key(text[i]);
    sleep_ms(50);
    }
  send_key(10);  // Enter
  sleep_ms(500);

  // --- Mouse test ---
  printf("  Mouse test: move + click\n");

  // Move mouse right (50 pixels), left click
  for(i = 0; i < 50; i += 5)
    {
    send_mouse(5, 0, 0);
    sleep_ms(20);
    }
  sleep_ms(100);
  send_mouse(0, 0, 1);  // left click down
  sleep_ms(50);
  send_mouse(0, 0, 0);  // release
  sleep_ms(300);

  // Move mouse down (50 pixels), right click
  for(i = 0; i < 50; i += 5)
    {
    send_mouse(0, 5, 0);
    sleep_ms(20);
    }
  sleep_ms(100);
  send_mouse(0, 0, 2);  // right click down
  sleep_ms(50);
  send_mouse(0, 0, 0);  // release
  sleep_ms(300);

  // Move mouse left (50 pixels) then up (50 pixels) — return to roughly start
  for(i = 0; i < 50; i += 5)
    {
    send_mouse(-5, 0, 0);
    sleep_ms(20);
    }
  sleep_ms(100);
  for(i = 0; i < 50; i += 5)
    {
    send_mouse(0, -5, 0);
    sleep_ms(20);
    }

  printf("  Test sequence done.\n");
  }

/*********** SEND KEY *****************

send_key(key code);

key code = ASCII code of character (e.g a=97) OR one of the
           following btferret custom codes:

1 = Pause     8 = Backspace  17 = F4     24 = F11
2 = Insert    9 = Tab        18 = F5     25 = F12
3 = Del      10 = Enter      19 = F6     27 = Esc
4 = Home     11 = Pound (^3) 20 = F7     28 = Right arrow
5 = End      14 = F1         21 = F8     29 = Left arrow
6 = PgUp     15 = F2         22 = F9     30 = Down arrow
7 = PgDn     16 = F3         23 = F10    31 = Up arrow

ASCII codes                    'a' = 97               (valid range 32-126)
CTRL add 128 (0x80)         CTRL a = 'a' + 128 = 225  (valid range 225-255)
Left ALT add 256 (0x100)     ALT a = 'a' + 256 = 353  (valid range 257-382)
Right ALT add 384 (0x180)  AltGr a = 'a' + 384 = 481  (valid range 481-516)

SHIFT F1-F8 codes SHIFT F1 = 471  (valid range 471-478)

Note CTRL i = same as Tab  CTRL m = same as Enter
Some ALT keys generate ASCII codes

To send k: send_key('k')
To send F1: send_key(14)
To send CTRL b:  send_key(226) same as send_key('b' | 0x80)
To send AltGr t: send_key(500) same as send_key('t' | 0x180)

These key codes are also listed in the
keys_to_callback() section in documentation

Modifier bits, hex values:
01=Left CTL  02=Left Shift  04=Left Alt  08=Left GUI
10=Right CTL 20=Right Shift 40=Right Alt 80=Right GUI

**************************************/
//
//int send_key(int key)
//  {
//  int n,hidcode;
//  unsigned char buf[8];
//  static int reportindex = -1;
//
//  // convert btferret code (key) to HID code
//  hidcode = hid_key_code(key);
//  if(hidcode == 0)
//    return(0);
//
//  if(reportindex < 0)
//    {  // look up Report1 index
//    buf[0] = 0x2A;
//    buf[1] = 0x4D;
//    reportindex = find_ctic_index(localnode(),UUID_2,buf);
//    if(reportindex < 0)
//      {
//      printf("Failed to find Report characteristic\n");
//      return(0);
//      }
//    }
//
//  for(n = 0 ; n < 8 ; ++n)
//    buf[n] = 0;
//
//  // send key press to Report1
//  buf[0] = (hidcode >> 8) & 0xFF;  // modifier
//  buf[2] = hidcode & 0xFF;         // key code
//  write_ctic(localnode(),reportindex,buf,0);
//  // send no key pressed - all zero
//  buf[0] = 0;
//  buf[2] = 0;
//  write_ctic(localnode(),reportindex,buf,0);
//  return(1);
//  }

/*********** SEND MOUSE *********
x,y = mouse movement -127 to 127

but  1 = Left button click
     2 = Right button click
     4 = Middle button click

  For a single click these button presses are followed
  by a buf[0]=0 send which indicates button up.
********************************/

int send_mouse(char x,char y,char but)
  {
  unsigned char buf[3];
  static int reportindex = -1;

  if(reportindex < 0)
    {  // look up Report 1 index
    buf[0] = 0x2A;
    buf[1] = 0x4D;
    reportindex = find_ctic_index(localnode(),UUID_2,buf);
    if(reportindex < 0)
      {
      printf("Failed to find Report characteristic\n");
      return(0);
      }
    ++reportindex;  // Mouse is Report 2
    }

  buf[0] = but;
  buf[1] = x;
  buf[2] = y;

  write_ctic(localnode(),reportindex,buf,0);

  return(1);
  }

/*!
 * mouse click with delay (press + release)
 * interval_ms: 按下与抬起间隔
 */
int send_mouse_click(char x, char y, char but, int interval_ms)
{
  keymouse_lock();

  if (!send_mouse(x, y, but))
    {
    keymouse_unlock();
    return 0;
    }

  if (interval_ms > 0)
    usleep(interval_ms * 1000);

  if (!send_mouse(0, 0, 0))
    {
    keymouse_unlock();
    return 0;
    }

  keymouse_unlock();
  return 1;
}

#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* =========================================================
 * HID Keyboard Report
 *
 * Byte0 : modifier
 * Byte1 : reserved
 * Byte2~7 : keycode (最多6键无冲)
 * ========================================================= */

static int keyboard_reportindex = -1;

/* 当前键盘状态 */
static unsigned char keyboard_report[8] = {0};

/* =========================================================
 * 初始化 keyboard report characteristic
 * ========================================================= */
static int ensure_keyboard_report(void)
{
    unsigned char buf[2];

    if (keyboard_reportindex >= 0)
        return 1;

    /*
     * 查找 Report1
     * 0x2A4D = Report characteristic
     */
    buf[0] = 0x2A;
    buf[1] = 0x4D;

    keyboard_reportindex =
            find_ctic_index(localnode(), UUID_2, buf);

    if (keyboard_reportindex < 0)
    {
        printf("Failed to find keyboard report characteristic\n");
        return 0;
    }

    return 1;
}

/* =========================================================
 * 发送当前 keyboard report
 * ========================================================= */
static int flush_keyboard_report(void)
{
    if (!ensure_keyboard_report())
        return 0;

    write_ctic(localnode(),
               keyboard_reportindex,
               keyboard_report,
               0);

    return 1;
}

/* =========================================================
 * 是否 modifier
 *
 * HID:
 * E0 LeftCtrl
 * E1 LeftShift
 * E2 LeftAlt
 * E3 LeftGUI
 * E4 RightCtrl
 * E5 RightShift
 * E6 RightAlt
 * E7 RightGUI
 * ========================================================= */
static int is_modifier(unsigned char keycode)
{
    return (keycode >= 0xE0 &&
            keycode <= 0xE7);
}

/* =========================================================
 * 清空全部按键
 * ========================================================= */
int release_all_keys(void)
{
    keymouse_lock();
    memset(keyboard_report, 0, sizeof(keyboard_report));
    int ret = flush_keyboard_report();
    keymouse_unlock();
    return ret;
}

/* =========================================================
 * 按下按键
 * ========================================================= */
int send_key_down(int key)
{
    int hidcode;

    unsigned char modifier;
    unsigned char keycode;

    int i;

    hidcode = hid_key_code(key);

    if (hidcode == 0)
    {
        printf("Invalid key: %d\n", key);
        return 0;
    }

    modifier = (hidcode >> 8) & 0xFF;
    keycode  = hidcode & 0xFF;

    /* ================= modifier ================= */
    if (modifier)
    {
        keyboard_report[0] |= modifier;
    }

    /* ================= normal key ================= */
    if (keycode)
    {
        /* 已存在 */
        for (i = 2; i < 8; i++)
        {
            if (keyboard_report[i] == keycode)
            {
                return flush_keyboard_report();
            }
        }

        /* 找空位 */
        for (i = 2; i < 8; i++)
        {
            if (keyboard_report[i] == 0)
            {
                keyboard_report[i] = keycode;
                return flush_keyboard_report();
            }
        }

        /*
         * HID 标准最多6键
         * 超过则失败
         */
        printf("Keyboard report full\n");
        return 0;
    }

    return flush_keyboard_report();
}

/* =========================================================
 * 松开按键
 * ========================================================= */
int send_key_up(int key)
{
    int hidcode;

    unsigned char modifier;
    unsigned char keycode;

    int i;

    hidcode = hid_key_code(key);

    if (hidcode == 0)
    {
        printf("Invalid key: %d\n", key);
        return 0;
    }

    modifier = (hidcode >> 8) & 0xFF;
    keycode  = hidcode & 0xFF;

    /* ================= modifier ================= */
    if (modifier)
    {
        keyboard_report[0] &= ~modifier;
    }

    /* ================= normal key ================= */
    if (keycode)
    {
        for (i = 2; i < 8; i++)
        {
            if (keyboard_report[i] == keycode)
            {
                keyboard_report[i] = 0;
            }
        }
    }

    return flush_keyboard_report();
}

/* =========================================================
 * 单击
 * ========================================================= */
int send_key(int key)
{
    keymouse_lock();
    if (!send_key_down(key))
        {
        keymouse_unlock();
        return 0;
        }

    usleep(30000);

    int ret = send_key_up(key);
    keymouse_unlock();
    return ret;
}

/* =========================================================
 * 组合键
 * ========================================================= */
int send_key_combo(int modifier_key,
                   int normal_key,
                   int interval_ms)
{
    keymouse_lock();

    if (!send_key_down(modifier_key))
        {
        keymouse_unlock();
        return 0;
        }

    if (!send_key_down(normal_key))
    {
        send_key_up(modifier_key);
        keymouse_unlock();
        return 0;
    }

    if (interval_ms > 0)
        usleep(interval_ms * 1000);

    send_key_up(normal_key);
    send_key_up(modifier_key);

    keymouse_unlock();
    return 1;
}