#include "audio.h"

#include <math.h>
#include <stddef.h>

#include "raylib.h"

/* Optional custom music paths (if present, played instead of built-in synth) */
static const char *CUSTOM_MUSIC_PATHS[] = {
    "assets/calm_music.ogg",
    "assets/calm_music.mp3",
    "assets/calm_music.wav"
};

#define CUSTOM_MUSIC_COUNT 3
#define SAMPLE_RATE 44100
#define STREAM_BUFFER_FRAMES 4096
#define LOOP_DURATION 16.0          /* 4 chords x 4.0 seconds each */
#define CHORD_DURATION 4.0
#define CHORD_COUNT 4
#define NOTE_INTERVAL 2.0
#define NOTE_COUNT 8

static const double TWO_PI = 6.28318530717958647692;

/* Audio runtime state (private to this module) */
static bool g_audio_ready = false;
static bool g_music_enabled = true;
static bool g_using_file_music = false;
static Music g_file_music;
static AudioStream g_synth_stream;
static short g_sample_buf[STREAM_BUFFER_FRAMES];
static unsigned long long g_sample_index = 0;
static float g_current_gain = 1.0f;

/* Warm ambient chord progression: Cmaj7 -> Am7 -> Fmaj7 -> G6 (Hz) */
static const double CHORDS[CHORD_COUNT][4] = {
    {130.81, 196.00, 246.94, 329.63},   /* Cmaj7 */
    {110.00, 164.81, 196.00, 261.63},   /* Am7   */
    { 87.31, 130.81, 164.81, 220.00},   /* Fmaj7 */
    { 98.00, 146.83, 164.81, 246.94}    /* G6    */
};

/* Gentle sparse melody over the 16-second loop (Hz) */
static const double MELODY_NOTES[NOTE_COUNT] = {
    329.63, /* E4 */
    392.00, /* G4 */
    493.88, /* B4 */
    440.00, /* A4 */
    523.25, /* C5 */
    392.00, /* G4 */
    329.63, /* E4 */
    293.66  /* D4 */
};

/* Smooth fade-in / sustain / fade-out envelope for each 4-second chord. */
static double chord_envelope(double local_t) {
    const double fade_time = 0.85;
    if (local_t < fade_time) {
        double x = local_t / fade_time;
        return 0.5 - 0.5 * cos(x * (TWO_PI * 0.5));
    }
    if (local_t > CHORD_DURATION - fade_time) {
        double x = (CHORD_DURATION - local_t) / fade_time;
        return 0.5 - 0.5 * cos(x * (TWO_PI * 0.5));
    }
    return 1.0;
}

/* Soft felt-piano / chime envelope for melody notes. */
static double note_envelope(double local_t) {
    const double attack = 0.035;
    if (local_t < attack) {
        return local_t / attack;
    }
    return exp(-(local_t - attack) * 1.45);
}

/* Generates one chunk of calm ambient stereo-safe mono PCM samples. */
static void fill_calm_buffer(short *buffer, int frames) {
    const float target_gain = g_music_enabled ? 1.0f : 0.0f;
    const float gain_step = 0.0003f; /* Smooth ~75ms fade on toggle (no click) */

    for (int i = 0; i < frames; i++) {
        if (g_current_gain < target_gain) {
            g_current_gain += gain_step;
            if (g_current_gain > target_gain) {
                g_current_gain = target_gain;
            }
        } else if (g_current_gain > target_gain) {
            g_current_gain -= gain_step;
            if (g_current_gain < target_gain) {
                g_current_gain = target_gain;
            }
        }

        double t = (double)g_sample_index / (double)SAMPLE_RATE;
        double loop_t = fmod(t, LOOP_DURATION);

        /* Pad chord layer */
        int chord_idx = (int)(loop_t / CHORD_DURATION);
        if (chord_idx >= CHORD_COUNT) {
            chord_idx = CHORD_COUNT - 1;
        }
        double chord_t = fmod(loop_t, CHORD_DURATION);
        double pad_env = chord_envelope(chord_t);
        double shimmer = 0.88 + 0.12 * sin(TWO_PI * 0.25 * loop_t);

        double pad = 0.0;
        for (int v = 0; v < 4; v++) {
            pad += sin(TWO_PI * CHORDS[chord_idx][v] * t);
        }
        pad = (pad * 0.25) * pad_env * shimmer * 0.42;

        /* Soft melody note layer */
        int note_idx = (int)(loop_t / NOTE_INTERVAL);
        if (note_idx >= NOTE_COUNT) {
            note_idx = NOTE_COUNT - 1;
        }
        double note_t = fmod(loop_t, NOTE_INTERVAL);
        double freq = MELODY_NOTES[note_idx];
        double env = note_envelope(note_t);
        double bell = (sin(TWO_PI * freq * t) +
                       0.16 * sin(TWO_PI * freq * 2.0 * t)) * env * 0.28;

        double sample = (pad + bell) * (double)g_current_gain;
        if (sample > 1.0) {
            sample = 1.0;
        } else if (sample < -1.0) {
            sample = -1.0;
        }

        buffer[i] = (short)(sample * 12000.0); /* Gentle, relaxing volume */
        g_sample_index++;
    }
}

/* Initializes audio device and loads custom music file or built-in calm synth. */
void audio_init(void) {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        g_audio_ready = false;
        return;
    }

    g_audio_ready = true;
    g_music_enabled = true;
    g_current_gain = 1.0f;
    g_using_file_music = false;

    /* Prefer a user-supplied calm track in assets/ if one exists */
    for (int i = 0; i < CUSTOM_MUSIC_COUNT; i++) {
        if (FileExists(CUSTOM_MUSIC_PATHS[i])) {
            g_file_music = LoadMusicStream(CUSTOM_MUSIC_PATHS[i]);
            if (g_file_music.stream.buffer != NULL) {
                g_file_music.looping = true;
                SetMusicVolume(g_file_music, 0.35f);
                PlayMusicStream(g_file_music);
                g_using_file_music = true;
                return;
            }
        }
    }

    /* Default fallback: built-in calm looping ambient synthesizer */
    SetAudioStreamBufferSizeDefault(STREAM_BUFFER_FRAMES);
    g_synth_stream = LoadAudioStream(SAMPLE_RATE, 16, 1);
    SetAudioStreamVolume(g_synth_stream, 0.55f);
    PlayAudioStream(g_synth_stream);
}

/* Keeps the music stream fed each frame (safe to call even if muted). */
void audio_update(void) {
    if (!g_audio_ready) {
        return;
    }

    if (g_using_file_music) {
        UpdateMusicStream(g_file_music);
    } else if (IsAudioStreamProcessed(g_synth_stream)) {
        fill_calm_buffer(g_sample_buf, STREAM_BUFFER_FRAMES);
        UpdateAudioStream(g_synth_stream, g_sample_buf, STREAM_BUFFER_FRAMES);
    }
}

/* Turns background music smoothly on or off. */
void audio_set_enabled(bool enabled) {
    if (g_music_enabled == enabled) {
        return;
    }

    g_music_enabled = enabled;

    if (!g_audio_ready) {
        return;
    }

    if (g_using_file_music) {
        if (enabled) {
            ResumeMusicStream(g_file_music);
        } else {
            PauseMusicStream(g_file_music);
        }
    }
}

/* Releases audio streams and closes the audio device cleanly. */
void audio_cleanup(void) {
    if (!g_audio_ready) {
        return;
    }

    if (g_using_file_music) {
        UnloadMusicStream(g_file_music);
    } else {
        UnloadAudioStream(g_synth_stream);
    }

    CloseAudioDevice();
    g_audio_ready = false;
}
