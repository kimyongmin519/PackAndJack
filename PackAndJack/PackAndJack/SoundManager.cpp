#include "pch.h"
#include "SoundManager.h"
#include "fmod.hpp"
#include "fmod_errors.h"
#include "ResourceManager.h"
#pragma comment(lib, "fmod_vc.lib")

// 반환값 확인: 파일 이름이 틀리면 출력 창 디버깅
bool SoundManager::Check(FMOD_RESULT result, const std::string& what)
{
    if (result == FMOD_OK)
        return true;
    std::string msg = "[Sound] "
        + what + " 실패: " + FMOD_ErrorString(result) + "\n";
    ::OutputDebugStringA(msg.c_str());
    return false;
}

std::string SoundManager::ToFullPath(const std::wstring& relativePath)
{
    fs::path path = GET_SINGLE(ResourceManager)->GetResPath() / relativePath;
    std::u8string u8 = path.u8string(); // FMOD 는 char* 를 UTF-8 로 읽음
    return std::string(u8.begin(), u8.end());
}

void SoundManager::RegisterSound()
{
    Load("Pan_Hit", L"Sound\\Pan_Hit.mp3", false, 3);
    Load("BackPack", L"Sound\\BackPack.mp3", false, 5);
    Load("Emergency", L"Sound\\Emergency.mp3", false, 3);
    Load("Flashlight_On", L"Sound\\Flashlight_On.mp3", false, 5);
    Load("NoiseSwitch", L"Sound\\NoiseSwitch.mp3", false, 5);
    Load("Get", L"Sound\\Get.mp3", false, 5);
    Load("Button", L"Sound\\Button.mp3", false, 5);
    Load("Spotlight", L"Sound\\Spotlight.mp3", false, 2);

}

void SoundManager::Init()
{
    if (!Check(FMOD::System_Create(&m_system), "System_Create"))
        return;
    //  채널의 갯수
    if (!Check(m_system->init(32, FMOD_INIT_NORMAL, nullptr), "init"))
    {
        m_system->release();
        m_system = nullptr;
        return;
    }
    // 묶음: Master -BGM, SFX 
    m_system->getMasterChannelGroup(&m_master);
    m_system->createChannelGroup("BGM", &m_bgmGroup);
    m_system->createChannelGroup("SFX", &m_sfxGroup);
    RegisterSound();
}

//일정 시간이 실행되지 않으면 죽어버려서업데이트에서 계속 돌려줘야 함
void SoundManager::Update()
{
    if (m_system)
        m_system->update();
}

void SoundManager::Release()
{
    if (m_system == nullptr)
        return;
    StopBGM();
    StopAllSFX();
    for (auto& pair : m_sounds)
        pair.second.sound->release();
    m_sounds.clear();

    if (m_bgmGroup)
        m_bgmGroup->release();
    if (m_sfxGroup)
        m_sfxGroup->release();
    m_bgmGroup = nullptr;
    m_sfxGroup = nullptr;
    m_master = nullptr;

    m_system->close();
    m_system->release();
    m_system = nullptr;
}

void SoundManager::Load(const std::string& key, const std::wstring& relativePath, bool loop, int maxCount)
{
    if (m_system == nullptr)
        return;
    if (m_sounds.find(key) != m_sounds.end())
        return;

    FMOD_MODE mode = loop ? FMOD_LOOP_NORMAL : FMOD_DEFAULT;
    FMOD::Sound* sound = nullptr;
    std::string path = ToFullPath(relativePath);
    if (!Check(m_system->createSound(path.c_str(), mode, nullptr, &sound), "Load " + path))
        return;

    SoundInfo info;
    info.sound = sound;
    info.maxCount = std::max(maxCount, 1);
    m_sounds[key] = info;
}

void SoundManager::Play(const std::string& key, float volume)
{
    if (m_system == nullptr)
        return;

    auto it = m_sounds.find(key);
    if (it == m_sounds.end())
    {
        // 디벅깅 출력
        ::OutputDebugStringA(("[Sound] 없는 키: " + key + "\n").c_str());
        return;
    }
    SoundInfo& info = it->second;

    // 연사되면 macCount까지만, 꽉차면 오래된거 정리
    // 끝난 채널 포인터로 물어도 FMOD 는 터지지 않고 에러만 돌려준다 ,playing 이 false 로 남음
    std::erase_if(info.channels, [](FMOD::Channel* ch)
        {
            bool playing = false;
            ch->isPlaying(&playing);
            return !playing;
        });
    if ((int)info.channels.size() >= info.maxCount)
    {
        info.channels.front()->stop();
        info.channels.erase(info.channels.begin());
    }

    // 받아서 목록에 넣는다
    FMOD::Channel* ch = nullptr;
    // 멈춘 채로 틀고 , 볼륨 맞추고 , 풀기 (첫 순간 큰 소리가 튀지 않게)
    if (!Check(m_system->playSound(info.sound, m_sfxGroup, true, &ch), "Play " + key))
        return;
    ch->setVolume(std::clamp(volume, 0.f, 1.f));
    ch->setPaused(false);
    info.channels.push_back(ch);
}

void SoundManager::Stop(const std::string& key)
{
    auto it = m_sounds.find(key);
    if (it == m_sounds.end())
        return;
    for (FMOD::Channel* ch : it->second.channels)
        ch->stop();   // 이미 끝난 채널이어도 안전
    it->second.channels.clear();
}

void SoundManager::StopAllSFX()
{
    if (m_sfxGroup)
        m_sfxGroup->stop();
    for (auto& pair : m_sounds)
        pair.second.channels.clear();
}

void SoundManager::PlayBGM(const std::wstring& relativePath)
{
    if (m_system == nullptr)
        return;

    // 같은 곡이 이미 나오고 있으면 그대로 (씬마다 불러도 처음부터 안 나옴)
    bool playing = false;
    if (relativePath == m_bgmPath && m_bgmCh != nullptr && m_bgmCh->isPlaying(&playing) == FMOD_OK && playing)
        return;

    StopBGM();
    std::string path = ToFullPath(relativePath);
    if (!Check(m_system->createStream(path.c_str(), FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &m_bgm), "PlayBGM " + path))
        return;
    if (!Check(m_system->playSound(m_bgm, m_bgmGroup, false, &m_bgmCh), "PlayBGM " + path))
    {
        m_bgm->release();
        m_bgm = nullptr;
        return;
    }
    m_bgmPath = relativePath;
}

void SoundManager::StopBGM()
{
    if (m_bgmCh != nullptr)
    {
        m_bgmCh->stop();
        m_bgmCh = nullptr;
    }

    if (m_bgm != nullptr)
    {
        m_bgm->release();
        m_bgm = nullptr;
    }
    m_bgmPath.clear();
}

// 볼륨·음소거·일시정지는 묶음에 건다 → 지금 나오는 것, 앞으로 나올 것 전부 적용
void SoundManager::SetBGMVolume(float volume)
{
    if (m_bgmGroup)
        m_bgmGroup->setVolume(std::clamp(volume, 0.f, 1.f));
}

void SoundManager::SetSFXVolume(float volume)
{
    if (m_sfxGroup)
        m_sfxGroup->setVolume(std::clamp(volume, 0.f, 1.f));
}

void SoundManager::SetMute(bool mute)
{
    if (m_master)
        m_master->setMute(mute);
}

void SoundManager::SetPause(bool pause)
{
    if (m_master)
        m_master->setPaused(pause);
}

