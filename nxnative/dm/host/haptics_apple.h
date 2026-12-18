// Shared Core Haptics output for the Mac and iOS front ends. Configure routes before guest boot.
#pragma once
#import <GameController/GameController.h>
#include "hle_haptics.h"
void dm_haptics_apple_init(void);
void dm_haptics_apple_controller(int player, GCController *controller);
void dm_haptics_apple_controller_at(int player, GCController *controller, NSString *locality);   // only that locality of the controller (one Joy-Con of a joined pair); nil controller: none
#if !TARGET_OS_IPHONE
#import <IOKit/hid/IOHIDDevice.h>
void dm_haptics_apple_joycon(int player, IOHIDDeviceRef dev);   // a Joy-Con half read over HID (joycon_split_mac.h): rumble through its own report; NULL: none
#endif
void dm_haptics_apple_shutdown(void);
