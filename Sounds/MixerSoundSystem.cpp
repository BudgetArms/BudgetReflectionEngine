#include "MixerSoundSystem.hpp"

#if _DEBUG && __has_include(<vld.h>)
#include <vld.h>
#endif

#include <algorithm>
#include <cassert>
#include <condition_variable>
#include <filesystem>
#include <memory>
#include <ranges>
#include <stop_token>
#include <string>
#include <thread>
#include <unordered_map>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

#include "Core/HelperFunctions.hpp"
#include "Core/Logger.hpp"
#include "Core/RingBuffer.hpp"
#include "Core/ServiceLocator.hpp"
#include "Managers/ResourceManager.hpp"
#include "Sounds/AudioClip.hpp"
#include "Sounds/SdlAudioClip.hpp"
#include "Wrappers/Audio.hpp"


// Remove Window's macro
#ifdef PlaySound
#undef PlaySound
#endif


using namespace bae;


namespace
{
    // VLD Global RAII Disabler/Enabler 
    // Hides false positives for SDL's WASAPI/COM allocations while the audio device opens
    class VldPause
    {
    public:
        VldPause()
        {
            #if _DEBUG && __has_include(<vld.h>)
            VLDGlobalDisable();
            #endif
        }

        ~VldPause()
        {
            #if _DEBUG && __has_include(<vld.h>)
            VLDGlobalEnable();
            #endif
        }

        VldPause(const VldPause&)            = delete;
        VldPause& operator=(const VldPause&) = delete;
    };
}

namespace bae
{
    class AudioQueue;
}

class MixerSoundSystem::Impl
{
public:
    Impl();
    ~Impl();


    [[nodiscard]] SoundID LoadSound(const std::string& path);

    [[nodiscard]] ActiveSoundID Play(SoundID soundId) const;


    void Stop(ActiveSoundID activeSoundId) const;
    void Resume(ActiveSoundID activeSoundId) const;
    void Pause(ActiveSoundID activeSoundId) const;
    void Mute(ActiveSoundID activeSoundId) const;
    void UnMute(ActiveSoundID activeSoundId) const;
    void Loop(ActiveSoundID activeSoundId) const;
    void UnLoop(ActiveSoundID activeSoundId) const;


    void StopSounds(SoundID soundId) const;
    void ResumeSounds(SoundID soundId) const;
    void PauseSounds(SoundID soundId) const;
    void MuteSounds(SoundID soundId) const;
    void UnMuteSounds(SoundID soundId) const;


    [[nodiscard]] bool IsLoaded(SoundID soundId) const;
    [[nodiscard]] bool IsPlaying(ActiveSoundID activeSoundId) const;
    [[nodiscard]] bool IsPaused(ActiveSoundID activeSoundId) const;
    [[nodiscard]] bool IsMuted(ActiveSoundID activeSoundId) const;
    [[nodiscard]] float GetVolume(ActiveSoundID activeSoundId) const;
    void SetVolume(ActiveSoundID activeSoundId, float volume) const;


    void ResumeAllSounds() const;
    void PauseAllSounds() const;
    void StopAllSounds() const;
    void MuteAllSounds() const;
    void UnMuteAllSounds() const;

    void SetVolumeAllSounds(float volume) const;


    // Mixer Specific
    void SetShouldLogAudioDestruction(bool bShouldLog) const;

private:
    std::unordered_map<std::string, SoundID> m_LoadedSoundIDs{};
    std::unique_ptr<AudioQueue> m_AudioQueue{};

    int m_SoundIdValue{};
};

// To avoid internal leakage (due to translation unit), an anonymous namespace is used, One Definition Rule violation
// Even in .cpp file, the same struct/class name can still cause issue.
namespace
{
    enum class SoundEventType
    {
        PlaySound,
        StopSound,
        ResumeSound,
        PauseSound,
        MuteSound,
        UnMuteSound,
        LoopSound,
        UnLoopSound,
        SetVolumeSound,
        //
        StopSounds,
        ResumeSounds,
        PauseSounds,
        MuteSounds,
        UnMuteSounds,
        //
        StopAll,
        ResumeAll,
        PauseAll,
        MuteAll,
        UnMuteAll,
        SetVolumeAll,
    };

    struct SoundEventData
    {
        SoundEventType Type{};
        SoundID SoundID{ -1 };
        ActiveSoundID ActiveSoundID{ -1 };
        float Volume{ 1.f };
    };
}

namespace bae
{
    class AudioQueue final
    {
    public:
        AudioQueue();
        ~AudioQueue();

        void SendSoundEvent(const SoundEventData& soundEvent);
        const AudioClip* GetAudioClipUnlocked(ActiveSoundID activeSoundId);

        bool IsAudioLoaded(SoundID soundId);
        void AddAudio(SoundID soundId, const std::string& path);

        [[nodiscard]] bool IsPlaying(ActiveSoundID activeSoundId);
        [[nodiscard]] bool IsPaused(ActiveSoundID activeSoundId);
        [[nodiscard]] bool IsMuted(ActiveSoundID activeSoundId);
        [[nodiscard]] float GetVolume(ActiveSoundID activeSoundId);

        bool m_bShouldLogAudioDestruction{ false };

    private:
        void AudioThreadLoop(const std::stop_token& stopToken);

        void ProcessSoundEvent(const SoundEventData& eventData);
        void CleanUpFinishedSounds();

        [[nodiscard]] static constexpr bool IsAudioClipNeededForSoundEventType(const SoundEventType& eventType);
        [[nodiscard]] static constexpr bool IsValidSoundIDNeededForSoundEventType(const SoundEventType& eventType);

        bool IsAudioLoadedUnLocked(SoundID soundId);

        Audio* GetAudio(SoundID soundId);

        RingBuffer<SoundEventData> m_SoundEventBuffer;
        std::unordered_map<ActiveSoundID, std::unique_ptr<SdlAudioClip>> m_ActiveAudio;

        std::jthread m_AudioThread;

        std::mutex m_LoadedAudioMutex{};
        std::mutex m_SoundBufferMutex{};
        std::mutex m_ActiveAudioMutex{};

        std::condition_variable m_ConditionVariable;
        bool m_bIsShuttingDown{ false };

        static constexpr int m_SoundEventBufferMaxSize{ 15 };
        bool m_bAreAllSoundsMuted{ false };

        std::unordered_map<SoundID, std::unique_ptr<Audio>> m_LoadedAudio{};

        MIX_Mixer* m_Mixer{};
    };
}


AudioQueue::AudioQueue() :
    m_SoundEventBuffer{ m_SoundEventBufferMaxSize }
{
    {
        const VldPause vldPause{};
        if(!MIX_Init())
        {
            Logger::LogWarning("Failed to initialize Mixer, Error: " + std::string(SDL_GetError()));
            return;
        }

        m_Mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    }


    if(!m_Mixer)
    {
        Logger::LogWarning("Failed to create mixer, Error: " + std::string(SDL_GetError()));
        return;
    }

    m_AudioThread = std::jthread([this](const std::stop_token& stopToken)
    {
        AudioThreadLoop(stopToken);
    });
}

AudioQueue::~AudioQueue()
{
    m_AudioThread.request_stop();
    m_ConditionVariable.notify_all();

    std::lock_guard soundBufferLock(m_SoundBufferMutex);
    std::lock_guard activeAudioLock(m_ActiveAudioMutex);
    std::lock_guard loadedAudioLock(m_LoadedAudioMutex);

    for(const auto& uAudioClip : m_ActiveAudio | std::views::values)
    {
        uAudioClip->Stop();
    }

    CleanUpFinishedSounds();


    m_ActiveAudio.clear();
    m_LoadedAudio.clear();

    MIX_DestroyMixer(m_Mixer);
    m_Mixer = nullptr;
}

void AudioQueue::SendSoundEvent(const SoundEventData& soundEvent)
{
    // ignore request if audio is shutting down
    if(m_bIsShuttingDown)
    {
        return;
    }

    std::unique_lock soundBufferLock(m_SoundBufferMutex);
    m_SoundEventBuffer.Push(soundEvent);
    soundBufferLock.unlock();

    m_ConditionVariable.notify_one();
}

const AudioClip* AudioQueue::GetAudioClipUnlocked(const ActiveSoundID activeSoundId)
{
    if(const auto it = m_ActiveAudio.find(activeSoundId); it != m_ActiveAudio.end())
    {
        if(!it->second)
        {
            Logger::LogError("Invalid AudioClip");
            return nullptr;
        }
        return it->second.get();
    }

    return nullptr;
}

bool AudioQueue::IsAudioLoaded(const SoundID soundId)
{
    std::lock_guard lock(m_LoadedAudioMutex);
    return IsAudioLoadedUnLocked(soundId);
}

void AudioQueue::AddAudio(SoundID soundId, const std::string& path)
{
    std::lock_guard lock(m_LoadedAudioMutex);
    m_LoadedAudio.insert({ soundId, std::make_unique<Audio>(path, m_Mixer) });
}

bool AudioQueue::IsPlaying(const ActiveSoundID activeSoundId)
{
    std::lock_guard lock(m_ActiveAudioMutex);
    const AudioClip* audioClip = GetAudioClipUnlocked(activeSoundId);
    if(!audioClip)
    {
        Logger::LogError("AudioClip Not Found/Invalid");
        return false;
    }

    return audioClip->IsPlaying();
}

bool AudioQueue::IsPaused(const ActiveSoundID activeSoundId)
{
    std::lock_guard lock(m_ActiveAudioMutex);
    const AudioClip* audioClip = GetAudioClipUnlocked(activeSoundId);
    if(!audioClip)
    {
        Logger::LogError("AudioClip Not Found/Invalid");
        return false;
    }

    return audioClip->IsPaused();
}

bool AudioQueue::IsMuted(const ActiveSoundID activeSoundId)
{
    std::lock_guard lock(m_ActiveAudioMutex);
    const AudioClip* audioClip = GetAudioClipUnlocked(activeSoundId);
    if(!audioClip)
    {
        Logger::LogError("AudioClip Not Found/Invalid");
        return false;
    }

    return audioClip->IsMuted();
}

float AudioQueue::GetVolume(const ActiveSoundID activeSoundId)
{
    std::lock_guard lock(m_ActiveAudioMutex);
    const AudioClip* audioClip = GetAudioClipUnlocked(activeSoundId);
    if(!audioClip)
    {
        Logger::LogError("AudioClip Not Found/Invalid");
        return -1.f;
    }

    return audioClip->GetVolume();
}

void AudioQueue::AudioThreadLoop(const std::stop_token& stopToken)
{
    // While AudioQueue Exists
    while(!stopToken.stop_requested())
    {
        // Get Sound Event
        SoundEventData eventData{};
        std::unique_lock soundBufferLock(m_SoundBufferMutex);

        m_ConditionVariable.wait(soundBufferLock, [this, stopToken]
        {
            return stopToken.stop_requested() || !m_SoundEventBuffer.IsEmpty();
        });

        if(stopToken.stop_requested())
        {
            return;
        }

        m_SoundEventBuffer.Pop(eventData);
        soundBufferLock.unlock();


        // Process sound event
        std::unique_lock activeAudioLock(m_ActiveAudioMutex);
        ProcessSoundEvent(eventData);
        activeAudioLock.unlock();


        // After All Queued Audio Events Processed, Try Cleanup Sounds
        soundBufferLock.lock();
        if(m_SoundEventBuffer.IsEmpty())
        {
            activeAudioLock.lock();
            CleanUpFinishedSounds();
        }
        soundBufferLock.unlock();
    }
}


void AudioQueue::ProcessSoundEvent(const SoundEventData& eventData)
{
    SdlAudioClip* audioClip{};

    const auto it = std::ranges::find_if(m_ActiveAudio, [&eventData](auto& activeAudio)
    {
        const auto& [activeSoundID, uAudioClip] = activeAudio;
        if(activeSoundID.ID == eventData.ActiveSoundID.ID && uAudioClip)
        {
            return true;
        }

        return false;
    });
    if(it != m_ActiveAudio.end())
    {
        audioClip = it->second.get();
    }

    const bool isAudioClipNeeded = IsAudioClipNeededForSoundEventType(eventData.Type);
    if(isAudioClipNeeded && !audioClip)
    {
        Logger::LogError("AudioClip Not Found but needed in SoundEvent: ActiveSoundID: "
            + std::to_string(eventData.ActiveSoundID.ID));
        return;
    }

    if(eventData.SoundID.ID == -1 && IsValidSoundIDNeededForSoundEventType(eventData.Type))
    {
        Logger::LogError("SoundID is invalid but needed for this SoundEvent");
        return;
    }

    switch(eventData.Type)
    {
        case SoundEventType::PlaySound:
        {
            // SoundClip already loaded, it shouldn't be loaded, bc Play shouldn't have an ActiveSoundID
            if(audioClip)
            {
                Logger::LogError("Play Sound: already playing a sound with this ActiveSoundID: "
                    + std::to_string(eventData.ActiveSoundID.ID));
                return;
            }

            if(eventData.SoundID.ID == -1)
            {
                Logger::LogError("Play Sound: No SoundID given");
                return;
            }

            const Audio* audio = GetAudio(eventData.SoundID);
            auto uAudioClip    = std::make_unique<SdlAudioClip>(eventData.ActiveSoundID, eventData.SoundID,
                                                                m_Mixer, audio);

            if(!uAudioClip->Play())
            {
                Logger::LogError("Play Sound: Invalid SoundID given");
                return;
            }

            uAudioClip->SetVolume(eventData.Volume);

            if(m_bAreAllSoundsMuted)
            {
                uAudioClip->Mute();
            }

            m_ActiveAudio.insert(std::pair(eventData.ActiveSoundID, std::move(uAudioClip)));
        }
        break;
        case SoundEventType::StopSound:
        {
            if(!audioClip)
            {
                Logger::LogError("Stop Sound: AudioClip invalid");
                return;
            }
            audioClip->Stop();
        }
        break;
        case SoundEventType::ResumeSound:
        {
            if(!audioClip)
            {
                Logger::LogError("Resume Sound: AudioClip invalid");
                return;
            }
            audioClip->Resume();
        }
        break;
        case SoundEventType::PauseSound:
        {
            if(!audioClip)
            {
                Logger::LogError("Pause Sound: AudioClip invalid");
                return;
            }
            audioClip->Pause();
        }
        break;
        case SoundEventType::MuteSound:
        {
            if(!audioClip)
            {
                Logger::LogError("Mute Sound: AudioClip invalid");
                return;
            }
            audioClip->Mute();
        }
        break;
        case SoundEventType::UnMuteSound:
        {
            if(!audioClip)
            {
                Logger::LogError("UnMute Sound: AudioClip invalid");
                return;
            }
            audioClip->UnMute();
        }
        break;
        case SoundEventType::LoopSound:
        {
            if(!audioClip)
            {
                Logger::LogError("Loop Sound: AudioClip invalid");
                return;
            }
            audioClip->Loop();
        }
        break;
        case SoundEventType::UnLoopSound:
        {
            if(!audioClip)
            {
                Logger::LogError("UnLoop Sound: AudioClip invalid");
                return;
            }
            audioClip->UnLoop();
        }
        break;
        case SoundEventType::SetVolumeSound:
        {
            if(!audioClip)
            {
                Logger::LogError("SetVolume Sound: AudioClip invalid");
                return;
            }
            audioClip->SetVolume(eventData.Volume);
        }
        break;

        case SoundEventType::StopSounds:
        {
            std::ranges::for_each(m_ActiveAudio | std::views::values, [&](const auto& currentAudioClip)
            {
                if(currentAudioClip->GetSoundId() == eventData.SoundID)
                {
                    currentAudioClip->Stop();
                }
            });
        }
        break;
        case SoundEventType::ResumeSounds:
        {
            std::ranges::for_each(m_ActiveAudio | std::views::values, [&](const auto& currentAudioClip)
            {
                if(currentAudioClip->GetSoundId() == eventData.SoundID)
                {
                    currentAudioClip->Resume();
                }
            });
        }
        break;
        case SoundEventType::PauseSounds:
        {
            std::ranges::for_each(m_ActiveAudio | std::views::values, [&](const auto& currentAudioClip)
            {
                if(currentAudioClip->GetSoundId() == eventData.SoundID)
                {
                    currentAudioClip->Pause();
                }
            });
        }
        break;
        case SoundEventType::MuteSounds:
        {
            std::ranges::for_each(m_ActiveAudio | std::views::values, [&](const auto& currentAudioClip)
            {
                if(currentAudioClip->GetSoundId() == eventData.SoundID)
                {
                    currentAudioClip->Mute();
                }
            });
        }
        break;
        case SoundEventType::UnMuteSounds:
        {
            std::ranges::for_each(m_ActiveAudio | std::views::values, [&](const auto& currentAudioClip)
            {
                if(currentAudioClip->GetSoundId() == eventData.SoundID)
                {
                    currentAudioClip->UnMute();
                }
            });
        }
        break;


        case SoundEventType::StopAll:
        {
            std::ranges::for_each(m_ActiveAudio, [](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->Stop();
            });
        }
        break;
        case SoundEventType::ResumeAll:
        {
            std::ranges::for_each(m_ActiveAudio, [](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->Resume();
            });
        }
        break;
        case SoundEventType::PauseAll:
        {
            std::ranges::for_each(m_ActiveAudio, [](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->Pause();
            });
        }
        break;
        case SoundEventType::MuteAll:
        {
            m_bAreAllSoundsMuted = true;

            std::ranges::for_each(m_ActiveAudio, [](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->Mute();
            });
        }
        break;
        case SoundEventType::UnMuteAll:
        {
            m_bAreAllSoundsMuted = false;

            std::ranges::for_each(m_ActiveAudio, [](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->UnMute();
            });
        }
        break;
        case SoundEventType::SetVolumeAll:
        {
            std::ranges::for_each(m_ActiveAudio, [&eventData](auto& activeAudio)
            {
                if(!activeAudio.second)
                {
                    return;
                }

                activeAudio.second->SetVolume(eventData.Volume);
            });
        }
        break;
    }
}

void AudioQueue::CleanUpFinishedSounds()
{
    std::erase_if(m_ActiveAudio, [&](const auto& activeAudio)
    {
        const auto& [activeSoundID, uAudioClip] = activeAudio;
        if(uAudioClip->IsStopped())
        {
            if(m_bShouldLogAudioDestruction)
            {
                Logger::LogNormal("Cleaning up ActiveSoundID: " + std::to_string(activeSoundID.ID));
            }
            return true;
        }
        return false;
    });
}


constexpr bool AudioQueue::IsAudioClipNeededForSoundEventType(const SoundEventType& eventType)
{
    switch(eventType)
    {
        case SoundEventType::PlaySound:
            return false;

        case SoundEventType::StopSound:
        case SoundEventType::ResumeSound:
        case SoundEventType::PauseSound:
        case SoundEventType::MuteSound:
        case SoundEventType::UnMuteSound:
        case SoundEventType::LoopSound:
        case SoundEventType::UnLoopSound:
        case SoundEventType::SetVolumeSound:
            return true;

        case SoundEventType::StopSounds:
        case SoundEventType::ResumeSounds:
        case SoundEventType::PauseSounds:
        case SoundEventType::MuteSounds:
        case SoundEventType::UnMuteSounds:

        case SoundEventType::StopAll:
        case SoundEventType::ResumeAll:
        case SoundEventType::PauseAll:
        case SoundEventType::MuteAll:
        case SoundEventType::UnMuteAll:
        case SoundEventType::SetVolumeAll:
            return false;
    }

    const std::string errorMessage = "This line should never be reached";
    Logger::LogError(errorMessage);
    assert(false && (FUNCTION_NAME + errorMessage).c_str());

    return true;
}

constexpr bool AudioQueue::IsValidSoundIDNeededForSoundEventType(const SoundEventType& eventType)
{
    switch(eventType)
    {
        case SoundEventType::PlaySound:
            return true;

        case SoundEventType::StopSound:
        case SoundEventType::ResumeSound:
        case SoundEventType::PauseSound:
        case SoundEventType::MuteSound:
        case SoundEventType::UnMuteSound:
        case SoundEventType::LoopSound:
        case SoundEventType::UnLoopSound:
        case SoundEventType::SetVolumeSound:
            return false;

        case SoundEventType::StopSounds:
        case SoundEventType::ResumeSounds:
        case SoundEventType::PauseSounds:
        case SoundEventType::MuteSounds:
        case SoundEventType::UnMuteSounds:
            return true;

        case SoundEventType::StopAll:
        case SoundEventType::ResumeAll:
        case SoundEventType::PauseAll:
        case SoundEventType::MuteAll:
        case SoundEventType::UnMuteAll:
        case SoundEventType::SetVolumeAll:
            return false;
    }

    const std::string errorMessage = "This line should never be reached";
    Logger::LogError(errorMessage);
    assert(false && (FUNCTION_NAME + errorMessage).c_str());

    return true;
}


bool AudioQueue::IsAudioLoadedUnLocked(const SoundID soundId)
{
    const auto it = m_LoadedAudio.find(soundId);
    if(it == m_LoadedAudio.end())
    {
        return false;
    }

    if(const auto& audio = it->second; !audio)
    {
        return false;
    }

    return true;
}

Audio* AudioQueue::GetAudio(const SoundID soundId)
{
    std::lock_guard lock(m_LoadedAudioMutex);
    if(!IsAudioLoadedUnLocked(soundId))
    {
        return nullptr;
    }

    const auto it = m_LoadedAudio.find(soundId);
    if(it == m_LoadedAudio.end())
    {
        return nullptr;
    }

    return it->second.get();
}


#pragma region SdlSoundSystem | NOT PIMPL


MixerSoundSystem::MixerSoundSystem() :
    m_Pimpl{ std::make_unique<Impl>() }
{
}

MixerSoundSystem::~MixerSoundSystem() = default;


SoundID MixerSoundSystem::LoadSound(const std::string& path)
{
    return m_Pimpl->LoadSound(path);
}


ActiveSoundID MixerSoundSystem::Play(const SoundID soundId)
{
    return m_Pimpl->Play(soundId);
}

void MixerSoundSystem::Stop(const ActiveSoundID activeSoundId)
{
    m_Pimpl->Stop(activeSoundId);
}


void MixerSoundSystem::Resume(const ActiveSoundID activeSoundId)
{
    m_Pimpl->Resume(activeSoundId);
}

void MixerSoundSystem::Pause(const ActiveSoundID activeSoundId)
{
    m_Pimpl->Pause(activeSoundId);
}


void MixerSoundSystem::Mute(const ActiveSoundID activeSoundId)
{
    m_Pimpl->Mute(activeSoundId);
}

void MixerSoundSystem::UnMute(const ActiveSoundID activeSoundId)
{
    m_Pimpl->UnMute(activeSoundId);
}

void MixerSoundSystem::Loop(const ActiveSoundID activeSoundId)
{
    m_Pimpl->Loop(activeSoundId);
}

void MixerSoundSystem::UnLoop(const ActiveSoundID activeSoundId)
{
    m_Pimpl->UnLoop(activeSoundId);
}


void MixerSoundSystem::StopSounds(const SoundID soundId)
{
    m_Pimpl->StopSounds(soundId);
}

void MixerSoundSystem::ResumeSounds(const SoundID soundId)
{
    m_Pimpl->ResumeSounds(soundId);
}

void MixerSoundSystem::PauseSounds(const SoundID soundId)
{
    m_Pimpl->PauseSounds(soundId);
}

void MixerSoundSystem::MuteSounds(const SoundID soundId)
{
    m_Pimpl->MuteSounds(soundId);
}

void MixerSoundSystem::UnMuteSounds(const SoundID soundId)
{
    m_Pimpl->UnMuteSounds(soundId);
}


void MixerSoundSystem::ResumeAllSounds()
{
    m_Pimpl->ResumeAllSounds();
}

void MixerSoundSystem::PauseAllSounds()
{
    m_Pimpl->PauseAllSounds();
}

void MixerSoundSystem::StopAllSounds()
{
    m_Pimpl->StopAllSounds();
}

void MixerSoundSystem::MuteAllSounds()
{
    m_Pimpl->MuteAllSounds();
}

void MixerSoundSystem::UnMuteAllSounds()
{
    m_Pimpl->UnMuteAllSounds();
}

void MixerSoundSystem::SetVolumeAllSounds(const float volume)
{
    m_Pimpl->SetVolumeAllSounds(volume);
}


bool MixerSoundSystem::IsLoaded(const SoundID soundId)
{
    return m_Pimpl->IsLoaded(soundId);
}

bool MixerSoundSystem::IsPlaying(const ActiveSoundID activeSoundId)
{
    return m_Pimpl->IsPlaying(activeSoundId);
}


bool MixerSoundSystem::IsPaused(const ActiveSoundID activeSoundId)
{
    return m_Pimpl->IsPaused(activeSoundId);
}

bool MixerSoundSystem::IsMuted(const ActiveSoundID activeSoundId)
{
    return m_Pimpl->IsMuted(activeSoundId);
}


float MixerSoundSystem::GetVolume(const ActiveSoundID activeSoundId)
{
    return m_Pimpl->GetVolume(activeSoundId);
}

void MixerSoundSystem::SetVolume(const ActiveSoundID activeSoundId, const float volume)
{
    m_Pimpl->SetVolume(activeSoundId, volume);
}

void MixerSoundSystem::SetShouldLogAudioDestruction(const bool bShouldLog) const
{
    m_Pimpl->SetShouldLogAudioDestruction(bShouldLog);
}


#pragma endregion


#pragma region SdlSoundSystem | PIMPL


MixerSoundSystem::Impl::Impl() :
    m_AudioQueue{ std::make_unique<AudioQueue>() }
{
}

MixerSoundSystem::Impl::~Impl()
{
    m_AudioQueue = nullptr;

    m_LoadedSoundIDs.clear();

    MIX_Quit();
}


SoundID MixerSoundSystem::Impl::LoadSound(const std::string& path)
{
    const std::filesystem::path soundPath = ResourceManager::GetInstance().GetResourcesPath() / path.c_str();
    if(!std::filesystem::exists(soundPath))
    {
        Logger::LogWarning("File not Found, Path: " + soundPath.string());
        return SoundID{};
    }

    // if already loaded
    if(const auto it = m_LoadedSoundIDs.find(soundPath.string()); it != m_LoadedSoundIDs.end())
    {
        return it->second;
    }

    // Set before inserting so the soundId starts from 0, and not from 1
    SoundID soundId{ .ID = m_SoundIdValue };
    ++m_SoundIdValue;

    // load audio chunk
    m_LoadedSoundIDs.insert(std::pair(soundPath.string(), soundId));
    m_AudioQueue->AddAudio(soundId, soundPath.string());

    return soundId;
}


ActiveSoundID MixerSoundSystem::Impl::Play(const SoundID soundId) const
{
    if(!m_AudioQueue->IsAudioLoaded(soundId))
    {
        return ActiveSoundID{ -1 };
    }

    // this also gives an error if not in the correct initialization order :D
    const SoundEventData data
    {
        .Type          = SoundEventType::PlaySound,
        .SoundID       = soundId,
        .ActiveSoundID = ActiveSoundID(Random::GetRandomNumber()),
        .Volume        = 1.f,
    };


    m_AudioQueue->SendSoundEvent(data);

    return data.ActiveSoundID;
}

void MixerSoundSystem::Impl::Stop(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::StopSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}


void MixerSoundSystem::Impl::Resume(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::ResumeSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::Pause(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::PauseSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}


void MixerSoundSystem::Impl::Mute(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::MuteSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::UnMute(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::UnMuteSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::Loop(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::LoopSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::UnLoop(const ActiveSoundID activeSoundId) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::UnLoopSound,
        .ActiveSoundID = activeSoundId,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::StopSounds(const SoundID soundId) const
{
    const SoundEventData data
    {
        .Type    = SoundEventType::StopSounds,
        .SoundID = soundId
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::ResumeSounds(const SoundID soundId) const
{
    const SoundEventData data
    {
        .Type    = SoundEventType::ResumeSounds,
        .SoundID = soundId
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::PauseSounds(const SoundID soundId) const
{
    const SoundEventData data
    {
        .Type    = SoundEventType::PauseSounds,
        .SoundID = soundId
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::MuteSounds(const SoundID soundId) const
{
    const SoundEventData data
    {
        .Type    = SoundEventType::MuteSounds,
        .SoundID = soundId
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::UnMuteSounds(const SoundID soundId) const
{
    const SoundEventData data
    {
        .Type    = SoundEventType::UnMuteSounds,
        .SoundID = soundId
    };

    m_AudioQueue->SendSoundEvent(data);
}


bool MixerSoundSystem::Impl::IsLoaded(const SoundID soundId) const
{
    return m_AudioQueue->IsAudioLoaded(soundId);
}

bool MixerSoundSystem::Impl::IsPlaying(const ActiveSoundID activeSoundId) const
{
    return m_AudioQueue->IsPlaying(activeSoundId);
}


bool MixerSoundSystem::Impl::IsPaused(const ActiveSoundID activeSoundId) const
{
    return m_AudioQueue->IsPaused(activeSoundId);
}

bool MixerSoundSystem::Impl::IsMuted(const ActiveSoundID activeSoundId) const
{
    return m_AudioQueue->IsMuted(activeSoundId);
}


float MixerSoundSystem::Impl::GetVolume(const ActiveSoundID activeSoundId) const
{
    return m_AudioQueue->GetVolume(activeSoundId);
}

void MixerSoundSystem::Impl::SetVolume(const ActiveSoundID activeSoundId, const float volume) const
{
    const SoundEventData data
    {
        .Type          = SoundEventType::SetVolumeSound,
        .ActiveSoundID = activeSoundId,
        .Volume        = volume
    };

    m_AudioQueue->SendSoundEvent(data);
}


void MixerSoundSystem::Impl::ResumeAllSounds() const
{
    const SoundEventData data
    {
        .Type = SoundEventType::ResumeAll,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::PauseAllSounds() const
{
    const SoundEventData data
    {
        .Type = SoundEventType::PauseAll,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::StopAllSounds() const
{
    const SoundEventData data
    {
        .Type = SoundEventType::StopAll,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::MuteAllSounds() const
{
    const SoundEventData data
    {
        .Type = SoundEventType::MuteAll,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::UnMuteAllSounds() const
{
    const SoundEventData data
    {
        .Type = SoundEventType::UnMuteAll,
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::SetVolumeAllSounds(const float volume) const
{
    const SoundEventData data
    {
        .Type   = SoundEventType::SetVolumeAll,
        .Volume = volume
    };

    m_AudioQueue->SendSoundEvent(data);
}

void MixerSoundSystem::Impl::SetShouldLogAudioDestruction(const bool bShouldLog) const
{
    m_AudioQueue->m_bShouldLogAudioDestruction = bShouldLog;
}


#pragma endregion
