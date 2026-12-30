#pragma once

#include "vendor/miniaudio/miniaudio.h"
#include "ffdep.h"
#include <iostream>

struct AudioTrack {
    std::vector<float> Samples;
    double Duration = -1.0;

    float Volume = 1;
    float Speed = 1;
    
    ma_engine Engine{};
    ma_audio_buffer Buffer{};
    ma_sound Sound;

    bool EngineInitialized = false;
    bool BufferInitialized = false;
    bool SoundInitialized = false;

    AudioTrack(const std::string& ffmpegPath, const std::string& audioPath){
        auto data = ffmpeg::DecodeAudio(ffmpegPath, audioPath);
        Samples = data.Samples;
        Duration = data.Duration;
        if (Duration < 0.0 || Samples.empty()){
            throw std::runtime_error("Failed to decode audio file: " + audioPath);
        }

        if (ma_engine_init(NULL, &Engine) != MA_SUCCESS) {
            throw std::runtime_error("Failed to initialize audio engine.\n");
        }
        EngineInitialized = true;

        const ma_uint64 frameCount = static_cast<ma_uint64>(Samples.size());
        auto bufferConfig = ma_audio_buffer_config_init(
            ma_format_f32, 1, frameCount, Samples.data(), NULL
        );
        bufferConfig.sampleRate = 44100;

        if (ma_audio_buffer_init(&bufferConfig, &Buffer) != MA_SUCCESS){
            Cleanup();
            throw std::runtime_error("Failed to initialize audio buffer.");
        }
        BufferInitialized = true;

        if (ma_sound_init_from_data_source(&Engine, &Buffer, MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, &Sound) != MA_SUCCESS){
            Cleanup();
            throw std::runtime_error("Failed to initialize audio track.");
        }
        SoundInitialized = true;
    }

    ~AudioTrack(){
        Cleanup();
    }

    AudioTrack(const AudioTrack&) = delete;
    AudioTrack& operator=(const AudioTrack&) = delete;
    AudioTrack(AudioTrack&&) = delete;
    AudioTrack& operator=(AudioTrack&&) = delete;

private:
    void Cleanup() noexcept{
        if (SoundInitialized){
            ma_sound_uninit(&Sound);
            SoundInitialized = false;
        }
        if (BufferInitialized){
            ma_audio_buffer_uninit(&Buffer);
            BufferInitialized = false;
        }
        if (EngineInitialized){
            ma_engine_uninit(&Engine);
            EngineInitialized = false;
        }
    }
};

namespace Audio {
    void Resume(AudioTrack& track){
        ma_sound_start(&track.Sound);
    }

    void Stop(AudioTrack& track){
        ma_sound_stop(&track.Sound);
    }

    void SeekTo(AudioTrack& track, double time){
        if (time > track.Duration) throw std::runtime_error("SeekTo time larger than duration.");
        ma_sound_seek_to_pcm_frame(&track.Sound, time * 44100);
    }

    void SetVolume(AudioTrack& track, float volume){
        track.Volume = volume;
        ma_sound_set_volume(&track.Sound, volume);
    }

    void SetSpeed(AudioTrack& track, float speed){
        track.Speed = speed;
        ma_sound_set_pitch(&track.Sound, speed);
    }

    float GetAbsProgress(AudioTrack& track){
        float cursorSeconds = 0.0f;
        auto result = ma_sound_get_cursor_in_seconds(&track.Sound, &cursorSeconds);
        return result == 0 ? cursorSeconds : 0.0f;
    }

    bool IsPlaying(AudioTrack& track){
        return ma_sound_is_playing(&track.Sound) == 1;
    }

    bool HasEnded(AudioTrack& track){
        return ma_sound_at_end(&track.Sound) == 1;
    }
}