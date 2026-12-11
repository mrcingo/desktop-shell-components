#ifndef LOGIN_GREETER_KEYBOARD_LAYOUT_H
#define LOGIN_GREETER_KEYBOARD_LAYOUT_H

#include "ipc.h"

/** Gives the login screen the system's keyboard layout.
 *
 * The layout set with "localectl set-x11-keymap" is applied by telling the
 * sway instance the greeter runs in to use it.
 *
 * \return the IPC connection to keep until the greeter exits, or NULL when
 *         there is no layout to apply or no sway to apply it to
 */
struct compositor_ipc_client *login_greeter_apply_system_keyboard_layout(void);

#endif
