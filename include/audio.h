#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* Audio subsystem lifecycle (call after render_init_window / before close) */
void audio_init(void);
void audio_update(void);
void audio_set_enabled(bool enabled);
void audio_cleanup(void);

#endif /* AUDIO_H */
