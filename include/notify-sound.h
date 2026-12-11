#ifndef NOTIFICATION_SOUND_PLAYER_H
#define NOTIFICATION_SOUND_PLAYER_H

#include <stdbool.h>

/** Plays notification sounds by starting a player program.
 *
 * The program, such as "pw-play --volume={volume}", gets the sound file as
 * its last argument: {volume} becomes the volume as a fraction such as
 * 0.70, no shell is involved, and the main loop never waits for the player.
 * One sound plays at a time, and sounds asked for sooner than the minimum
 * interval after the last one are skipped, so a burst of notifications
 * makes one sound.
 */

struct notification_sound_player;

/** Creates a sound player.
 *
 * \param player_command      the player program and its arguments; split into arguments
 *                            like a shell would, but never run by one
 * \param minimum_interval_ms sounds asked for sooner after the last one are skipped
 * \return the player, or NULL when player_command cannot be split
 */
struct notification_sound_player *notification_sound_player_create(const char *player_command, int minimum_interval_ms);

/** Frees player. NULL is ignored. */
void notification_sound_player_destroy(struct notification_sound_player *player);

/** Starts playing a sound file.
 *
 * \param player         the player
 * \param sound_path     the file to play
 * \param volume_percent the volume, 0 to 100
 * \return whether a player was started
 */
bool notification_sound_player_play(struct notification_sound_player *player, const char *sound_path, int volume_percent);

/** Finds the file to play for a notification.
 *
 * The "sound-file" hint when it is an existing file, else the "sound-name"
 * hint found in the freedesktop sound theme, else fallback_path.
 *
 * \param sound_file    the "sound-file" hint, or NULL
 * \param sound_name    the "sound-name" hint, or NULL
 * \param fallback_path the file used when neither hint gives one
 * \return the file to play; free with g_free()
 */
char *notification_sound_find(const char *sound_file, const char *sound_name, const char *fallback_path);

#endif
