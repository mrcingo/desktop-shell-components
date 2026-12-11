#ifndef AUDIO_VOLUME_CONTROL_H
#define AUDIO_VOLUME_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

/** The volume and mute state of the default audio output.
 *
 * Followed through the PulseAudio protocol (served by PipeWire on most
 * systems): changes are reported as they happen, with no polling. While the
 * sound server is missing, a connection is tried again every few seconds.
 */

struct audio_volume_state {
    bool is_connected;   // false while no sound server or output is known
    int  volume_percent; // average of the channels; may exceed 100
    bool is_muted;
};

struct audio_volume_control_handler {
    /** The state changed; called only when it differs from the last one reported. */
    void (*handle_volume_changed)(void *user_data, const struct audio_volume_state *state);
};

/** Starts following the default audio output, on the default GLib main context.
 *
 * \param handler   the callbacks; not copied, must outlive the control
 * \param user_data passed to every callback
 * \return the control; free it with audio_volume_control_destroy()
 */
struct audio_volume_control *audio_volume_control_create(const struct audio_volume_control_handler *handler, void *user_data);

/** Frees control. NULL is ignored. */
void audio_volume_control_destroy(struct audio_volume_control *control);

/** Returns the current state, owned by control. */
const struct audio_volume_state *audio_volume_control_get_state(const struct audio_volume_control *control);

/** Mutes or unmutes the default output; does nothing while it is unknown. */
void audio_volume_control_toggle_mute(struct audio_volume_control *control);

/** Raises (positive) or lowers the volume by percent_points; raising stops at 100. */
void audio_volume_control_change_volume(struct audio_volume_control *control, int percent_points);

/** Conversions between PulseAudio volume levels and percentages, where 100% is the normal level. */
int      audio_volume_percent_from_level(uint32_t volume_level);
uint32_t audio_volume_level_from_percent(int percent);

#endif
