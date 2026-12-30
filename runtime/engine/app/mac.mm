// app/mac.mm — what only a Mac has: the menu bar, and a true key press for the tests
#include <TargetConditionals.h>
#if TARGET_OS_OSX
#import <Cocoa/Cocoa.h>
#include <sstream>
#include <string>
#include "app.hpp"
#include "ui/menu.hpp"
#include "window.hpp"
#include "sokol_app.h"
// ---- the menu bar: what the keys do, where people look for it. An item's tag is the key it stands for (sokol's codes), 0 and below: see pick
@interface CityMenu : NSObject
- (void)pick:(NSMenuItem*)i;
@end
@implementation CityMenu
- (void)pick:(NSMenuItem*)i {
  if (i.tag == 0) app::openSettings(); else if (i.tag == -1) app::menu::openKeys(); else if (i.tag == -2) sapp_toggle_fullscreen(); else { app::rideKey((int)i.tag, true, 0); app::rideKey((int)i.tag, false, 0); }
}
@end
void app::window::macMenuBar() {
  if (NSApp.mainMenu.numberOfItems) return; static CityMenu* to = [CityMenu new]; NSMenu* bar = [NSMenu new];
  auto menu = [&](NSString* title) { NSMenuItem* h = [NSMenuItem new]; NSMenu* m = [[NSMenu alloc] initWithTitle:title]; h.submenu = m; [bar addItem:h]; return m; };
  auto item = [&](NSMenu* m, NSString* title, NSInteger tag, NSString* key = @"") { NSMenuItem* i = [[NSMenuItem alloc] initWithTitle:title action:@selector(pick:) keyEquivalent:key]; i.target = to; i.tag = tag; [m addItem:i]; return i; };
  NSMenu* m = menu(@"City Ride"); item(m, @"Settings\u2026", 0, @","); item(m, @"Keys", -1); [m addItem:NSMenuItem.separatorItem]; [m addItemWithTitle:@"Hide City Ride" action:@selector(hide:) keyEquivalent:@"h"]; [m addItemWithTitle:@"Quit City Ride" action:@selector(terminate:) keyEquivalent:@"q"];
  m = menu(@"Ride"); item(m, @"Pause and Look Round   (Space)", SAPP_KEYCODE_SPACE); item(m, @"Next Camera   (H)", SAPP_KEYCODE_H); item(m, @"Turn Round   (U)", SAPP_KEYCODE_U); item(m, @"Fly Around   (V)", SAPP_KEYCODE_V); [m addItem:NSMenuItem.separatorItem]; item(m, @"Map   (M)", SAPP_KEYCODE_M); item(m, @"Search\u2026", SAPP_KEYCODE_G, @"f");
  m = menu(@"View"); item(m, @"Show or Hide the Display   (K)", SAPP_KEYCODE_K); item(m, @"Frame Rate and Figures   (F3)", SAPP_KEYCODE_F3); item(m, @"Full Screen", -2, @"f").keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
  NSApp.mainMenu = bar;
}
void app::window::macKeyPress(const std::string& arg) {
    std::stringstream in(arg); int code = 0; std::string ch, m; in >> code >> ch; NSEventModifierFlags f = 0; while (in >> m) f |= m == "cmd" ? NSEventModifierFlagCommand : m == "ctrl" ? NSEventModifierFlagControl : m == "shift" ? NSEventModifierFlagShift : NSEventModifierFlagOption;
    NSString* t = ch == "-" ? @"" : [NSString stringWithUTF8String:(f & NSEventModifierFlagControl ? std::string(1, (char)(ch[0] & 31)) : ch).c_str()]; NSWindow* w = (__bridge NSWindow*)sapp_macos_get_window();
    for (NSEventType k : {NSEventTypeKeyDown, NSEventTypeKeyUp}) [NSApp sendEvent:[NSEvent keyEventWithType:k location:NSZeroPoint modifierFlags:f timestamp:0 windowNumber:w.windowNumber context:nil characters:t charactersIgnoringModifiers:t isARepeat:NO keyCode:(unsigned short)code]];
}
#endif
