#include "stdafx.h"
#include "GameAudio.h"

#include <Windows.h>
#include <xaudio2.h>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace Audio
{
    namespace
    {
        constexpr unsigned SampleRate = 22050;
        constexpr unsigned MaxClipBytes = 8 * 1024 * 1024;
        constexpr float MasterVolume = .8f;

        std::filesystem::path VolumeSettingsPath()
        {
            wchar_t directory[32768]{};
            const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, 32768);
            if (length == 0 || length >= 32768)
            {
                return {};
            }
            return std::filesystem::path(directory) / L"Haedong" / L"audio.cfg";
        }

        constexpr std::array<const wchar_t*, static_cast<std::size_t>(Cue::Count)> EffectFiles{
            L"step_road.wav",
            L"step_grass.wav",
            L"swing.wav",
            L"hit.wav",
            L"hurt.wav",
            L"dodge.wav",
            L"loot.wav",
            L"potion.wav",
            L"trade.wav",
            L"dialogue.wav"};

        WAVEFORMATEX PcmFormat(WORD channels)
        {
            const WORD blockSize = channels * 2;
            return {WAVE_FORMAT_PCM, channels, SampleRate, SampleRate * blockSize, blockSize, 16, 0};
        }

        bool ReadWave(const std::filesystem::path& path, WORD channels, std::vector<unsigned char>& samples)
        {
            std::ifstream file(path, std::ios::binary);
            char riff[12] = {};
            if (!file.read(riff, sizeof(riff)) || std::memcmp(riff, "RIFF", 4) != 0 ||
                std::memcmp(riff + 8, "WAVE", 4) != 0)
            {
                return false;
            }
            DWORD riffSize = 0;
            std::memcpy(&riffSize, riff + 4, sizeof(riffSize));
            if (riffSize < 4 || riffSize > MaxClipBytes)
            {
                return false;
            }

            DWORD remaining = riffSize - 4;
            bool formatFound = false;
            bool dataFound = false;
            while (remaining >= 8 && !(formatFound && dataFound))
            {
                char id[4] = {};
                DWORD bytes = 0;
                if (!file.read(id, sizeof(id)) || !file.read(reinterpret_cast<char*>(&bytes), sizeof(bytes)))
                {
                    return false;
                }
                remaining -= 8;
                const DWORD padded = bytes + (bytes & 1);
                if (bytes > remaining || padded > remaining)
                {
                    return false;
                }
                const auto nextChunk = file.tellg() + static_cast<std::streamoff>(padded);
                if (std::memcmp(id, "fmt ", 4) == 0)
                {
                    WAVEFORMATEX actual = {};
                    const auto expected = PcmFormat(channels);
                    constexpr int PcmHeaderBytes = 16;
                    if (bytes < PcmHeaderBytes ||
                        !file.read(reinterpret_cast<char*>(&actual), PcmHeaderBytes) ||
                        std::memcmp(&actual, &expected, PcmHeaderBytes) != 0)
                    {
                        return false;
                    }
                    formatFound = true;
                }
                else if (std::memcmp(id, "data", 4) == 0)
                {
                    if (bytes == 0 || bytes % PcmFormat(channels).nBlockAlign != 0)
                    {
                        return false;
                    }
                    samples.resize(bytes);
                    if (!file.read(reinterpret_cast<char*>(samples.data()), bytes))
                    {
                        return false;
                    }
                    dataFound = true;
                }
                file.seekg(nextChunk);
                remaining -= padded;
            }
            return formatFound && dataFound;
        }

        HRESULT Submit(IXAudio2SourceVoice& voice, const std::vector<unsigned char>& samples, bool loop)
        {
            XAUDIO2_BUFFER buffer{};
            buffer.Flags = XAUDIO2_END_OF_STREAM;
            buffer.AudioBytes = static_cast<UINT32>(samples.size());
            buffer.pAudioData = samples.data();
            buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
            return voice.SubmitSourceBuffer(&buffer);
        }
    } // namespace

    Mixer::~Mixer()
    {
        Shutdown();
    }

    void Mixer::Initialize()
    {
        if (engine)
        {
            return;
        }
        std::ifstream settings{VolumeSettingsPath()};
        int savedMusic = 100;
        int savedEffects = 100;
        if (settings >> savedMusic >> savedEffects)
        {
            SetVolumes(savedMusic, savedEffects);
        }
        wchar_t executable[32768] = {};
        const DWORD length = GetModuleFileNameW(nullptr, executable, 32768);
        if (!length || length >= 32768)
        {
            return;
        }
        const auto directory = std::filesystem::path(executable).parent_path() / L"Audio";
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        comInitialized = SUCCEEDED(com);
        if ((!comInitialized && com != RPC_E_CHANGED_MODE) || FAILED(XAudio2Create(&engine)) ||
            FAILED(engine->CreateMasteringVoice(&master)))
        {
            std::cerr << "[audio] output_unavailable\n";
            Shutdown();
            return;
        }
        master->SetVolume(muted ? 0.0f : MasterVolume);

        const auto startLoop = [&](Loop& loop, const wchar_t* file)
        {
            const auto format = PcmFormat(2);
            if (!ReadWave(directory / file, format.nChannels, loop.samples))
            {
                loop.samples.clear();
                std::wcerr << L"[audio] invalid_asset=" << file << L'\n';
                return;
            }
            if (FAILED(engine->CreateSourceVoice(&loop.voice, &format)))
            {
                return;
            }
            if (FAILED(loop.voice->SetVolume(0)) || FAILED(Submit(*loop.voice, loop.samples, true)) ||
                FAILED(loop.voice->Start()))
            {
                loop.voice->DestroyVoice();
                loop.voice = nullptr;
            }
        };
        startLoop(music, L"muyeon_theme.wav");
        startLoop(harbor, L"harbor.wav");
        startLoop(countryside, L"countryside.wav");

        const auto effectFormat = PcmFormat(1);
        for (std::size_t i = 0; i < clips.size(); ++i)
        {
            if (!ReadWave(directory / EffectFiles[i], effectFormat.nChannels, clips[i]))
            {
                clips[i].clear();
                std::wcerr << L"[audio] invalid_asset=" << EffectFiles[i] << L'\n';
            }
        }
        for (auto& voice : effects)
        {
            if (FAILED(engine->CreateSourceVoice(&voice, &effectFormat, 0, 1.25f)))
            {
                break;
            }
            if (FAILED(voice->SetVolume(effectsVolume * .01f)) || FAILED(voice->Start()))
            {
                voice->DestroyVoice();
                voice = nullptr;
                break;
            }
        }
    }

    void Mixer::Shutdown()
    {
        const auto destroyVoice = [](auto*& voice)
        {
            if (voice)
            {
                voice->DestroyVoice();
                voice = nullptr;
            }
        };
        for (auto& voice : effects)
        {
            destroyVoice(voice);
        }
        for (Loop* loop : {&music, &harbor, &countryside})
        {
            destroyVoice(loop->voice);
            loop->samples.clear();
            loop->volume = 0;
        }
        for (auto& clip : clips)
        {
            clip.clear();
        }
        destroyVoice(master);
        if (engine)
        {
            engine->Release();
            engine = nullptr;
        }
        if (comInitialized)
        {
            CoUninitialize();
            comInitialized = false;
        }
        suspended = false;
    }

    void Mixer::Loop::FadeTo(float target, float maxChange)
    {
        if (!voice || volume == target)
        {
            return;
        }
        const float next = volume + std::clamp(target - volume, -maxChange, maxChange);
        if (next != volume && SUCCEEDED(voice->SetVolume(next)))
        {
            volume = next;
        }
    }

    void Mixer::Update(float dt, bool atHarbor, bool worldPaused)
    {
        const float ambience = (worldPaused ? .20f : .53f) * effectsVolume * .01f;
        music.FadeTo((worldPaused ? .32f : .47f) * musicVolume * .01f, dt * .75f);
        harbor.FadeTo(atHarbor ? ambience : 0, dt * .33f);
        countryside.FadeTo(atHarbor ? 0 : ambience, dt * .33f);
    }

    void Mixer::Play(Cue cue, float pitch)
    {
        const auto& samples = clips[static_cast<std::size_t>(cue)];
        if (muted || suspended || effectsVolume == 0 || samples.empty())
        {
            return;
        }
        for (auto* voice : effects)
        {
            if (!voice)
            {
                break;
            }
            XAUDIO2_VOICE_STATE state{};
            voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if (state.BuffersQueued == 0)
            {
                voice->SetFrequencyRatio(pitch);
                Submit(*voice, samples, false);
                return;
            }
        }
    }

    void Mixer::SetVolumes(int musicPercent, int effectsPercent)
    {
        musicVolume = std::clamp(musicPercent, 0, 100);
        effectsVolume = std::clamp(effectsPercent, 0, 100);
        for (auto* voice : effects)
        {
            if (voice)
            {
                voice->SetVolume(effectsVolume * .01f);
            }
        }
    }

    bool Mixer::SaveVolumes() const
    {
        const auto path = VolumeSettingsPath();
        if (path.empty())
        {
            return false;
        }
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error)
        {
            std::cerr << "[audio] settings_directory_failed\n";
            return false;
        }
        auto temporary = path;
        temporary += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        std::ofstream output(temporary, std::ios::trunc);
        output << musicVolume << ' ' << effectsVolume << '\n';
        output.close();
        if (!output || !MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        {
            std::cerr << "[audio] settings_write_failed\n";
            DeleteFileW(temporary.c_str());
            return false;
        }
        return true;
    }

    void Mixer::ToggleMute()
    {
        muted = !muted;
        if (master)
        {
            master->SetVolume(muted ? 0.0f : MasterVolume);
        }
    }

    void Mixer::SetSuspended(bool suspend)
    {
        if (!engine || suspended == suspend)
        {
            return;
        }
        if (suspend)
        {
            engine->StopEngine();
            suspended = true;
        }
        else if (SUCCEEDED(engine->StartEngine()))
        {
            suspended = false;
        }
    }
} // namespace Audio
