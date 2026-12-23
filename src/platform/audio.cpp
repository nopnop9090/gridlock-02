#include "platform/audio.h"

#include <SDL3/SDL.h>

#include <algorithm>

struct AudioOut {
  SDL_AudioStream *stream = nullptr;
  void (*fill)(void *, float *, float *, int) = nullptr;
  void *self = nullptr;
  static constexpr int N = 512;
  float l[N], r[N], both[2 * N];

  static void SDLCALL more(void *me, SDL_AudioStream *s, int need, int) {
    AudioOut &a = *(AudioOut *)me;
    for (int left = need / (int)(2 * sizeof(float)) + (need % (int)(2 * sizeof(float)) != 0); left > 0;) {
      const int n = std::min<int>(left, N);
      a.fill(a.self, a.l, a.r, n);
      for (int i = 0; i < n; i++) {
        a.both[2 * i] = a.l[i];
        a.both[2 * i + 1] = a.r[i];
      }
      SDL_PutAudioStreamData(s, a.both, n * 2 * (int)sizeof(float));
      left -= n;
    }
  }
};

AudioOut *audioStart(float rate, void (*fill)(void *, float *, float *, int), void *self) {
  SDL_SetHint(SDL_HINT_AUDIO_DEVICE_STREAM_ROLE, "Game");
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return nullptr;
  AudioOut *a = new AudioOut;
  a->fill = fill;
  a->self = self;
  const SDL_AudioSpec want = {SDL_AUDIO_F32, 2, (int)rate};
  a->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &want, AudioOut::more, a);  // also follows the player to another device
  if (!a->stream || !SDL_ResumeAudioStreamDevice(a->stream)) {
    audioStop(a);
    return nullptr;
  }
  return a;
}
void audioStop(AudioOut *a) {
  if (!a) return;
  if (a->stream) SDL_DestroyAudioStream(a->stream);
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
  delete a;
}
