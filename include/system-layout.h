#ifndef SYSTEM_KEYBOARD_LAYOUT_H
#define SYSTEM_KEYBOARD_LAYOUT_H

/** The system's keyboard layout.
 *
 * As set with "localectl set-x11-keymap" and kept by systemd-localed. Login
 * screens such as GDM and SDDM use the same setting, so the login screen
 * types like the rest of the system.
 */

struct system_keyboard_layout {
    char *layout;  // such as "es"; NULL when unset
    char *model;   // NULL when unset
    char *variant; // NULL when unset
    char *options; // NULL when unset
};

/** Reads the layout from systemd-localed over the system bus.
 *
 * \return the layout, or NULL when systemd-localed cannot be reached; free
 *         it with system_keyboard_layout_destroy()
 */
struct system_keyboard_layout *system_keyboard_layout_read(void);

/** Frees layout. NULL is ignored. */
void system_keyboard_layout_destroy(struct system_keyboard_layout *layout);

/** Builds the sway command that applies the layout to every keyboard.
 *
 * \param layout the layout
 * \return the command, or NULL when no layout is set or a value holds
 *         characters an XKB name never has; free it with g_free()
 */
char *system_keyboard_layout_to_compositor_command(const struct system_keyboard_layout *layout);

#endif
