#pragma once
#include "fmod.hpp"
struct SoundInfo
{
    FMOD::Sound* sound = nullptr;
    int maxCount = 4;
    std::vector<FMOD::Channel*> channels;   // 지금 나오고 있는 것들
};

class SoundManager
{
    DECLARE_SINGLE(SoundManager);
public:
    void Init();
    void Update();
    void Release();

    // loop: 반복 효과음(엔진 소리 등). maxCount: 동시에 몇 겹까지
    void Load(const std::string& key, const std::wstring& relativePath, bool loop = false, int maxCount = 4);
    void Play(const std::string& key, float volume = 1.f);
    void Stop(const std::string& key);   // 이 키로 나오고 있는 것 전부
    void StopAllSFX();

    void PlayBGM(const std::wstring& relativePath);
    void StopBGM();

    // 0 ~ 1
    void SetBGMVolume(float volume);
    void SetSFXVolume(float volume);
    void SetMute(bool mute);     // 전체
    void SetPause(bool pause);   // 전체 (일시정지 메뉴, 창 포커스 잃었을 때)
private:
    void RegisterSound();
    // FMOD 함수 결과 확인. 실패하면 출력 창에 이유를 남기고 false
    static bool Check(FMOD_RESULT result, const std::string& what);
    static std::string ToFullPath(const std::wstring& relativePath);
private:
    FMOD::System* m_system = nullptr; // 커멘드 센터
    FMOD::ChannelGroup* m_master = nullptr;   // FMOD 가 만든 것 (release 안 함)
    FMOD::ChannelGroup* m_bgmGroup = nullptr; // 볼륨을 묶음 단위로
    FMOD::ChannelGroup* m_sfxGroup = nullptr;
    FMOD::Channel* m_bgmCh = nullptr;
    FMOD::Sound* m_bgm = nullptr;
    std::wstring m_bgmPath;                    // 지금 나오는 곡 (같은 곡이면 다시 안 틂)
    std::map<std::string, SoundInfo> m_sounds;
};
