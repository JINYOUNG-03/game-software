#pragma once

#include <array>
#include <cstddef>
#include <vector>

struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;

namespace Audio
{
    enum class Cue
    {
        RoadStep,
        GrassStep,
        Swing,
        Hit,
        Hurt,
        Dodge,
        Loot,
        Potion,
        Trade,
        Dialogue,
        Count
    };

    class Mixer
    {
      public:
        Mixer() = default;
        ~Mixer();
        Mixer(const Mixer&) = delete;
        Mixer& operator=(const Mixer&) = delete;

        void Initialize();
        void Shutdown();
        void Update(float dt, bool atHarbor, bool worldPaused);
        void Play(Cue cue, float pitch = 1);
        void ToggleMute();
        void SetSuspended(bool suspend);
        void SetVolumes(int musicPercent, int effectsPercent);
        bool SaveVolumes() const;

        int MusicVolume() const
        {
            return musicVolume;
        }

        int EffectsVolume() const
        {
            return effectsVolume;
        }

        bool Muted() const
        {
            return muted;
        }

      private:
        struct Loop
        {
            IXAudio2SourceVoice* voice = nullptr;
            std::vector<unsigned char> samples;
            float volume = 0;

            void FadeTo(float target, float maxChange);
        };

        IXAudio2* engine = nullptr;
        IXAudio2MasteringVoice* master = nullptr;
        Loop music;
        Loop harbor;
        Loop countryside;
        std::array<IXAudio2SourceVoice*, 6> effects{};
        std::array<std::vector<unsigned char>, static_cast<std::size_t>(Cue::Count)> clips;
        bool comInitialized = false;
        int musicVolume = 100;
        int effectsVolume = 100;
        bool muted = false;
        bool suspended = false;
    };
} // namespace Audio
