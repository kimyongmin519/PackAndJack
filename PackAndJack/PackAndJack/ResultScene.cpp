#include "pch.h"
#include "ResultScene.h"
#include "SceneManager.h"
#include "ResourceManager.h"
#include "Texture.h"
#include "Utils.h"
#include "GDISelector.h"
#include "Button.h"
#include "SoundManager.h"
#include "Core.h"
#include <iomanip>
#include <sstream>

void ResultScene::Init()
{
    m_starElapsed = {};
    m_starGroupMoveElapsed = 0.f;
    m_resultTextFadeElapsed = 0.f;
    m_backgroundTex = GET_SINGLE(ResourceManager)->GetTexture(L"GameClearCut");
    m_filledStarTex =GET_SINGLE(ResourceManager)->GetTexture(L"Star_Fill");
    m_emptyStarTex = GET_SINGLE(ResourceManager)->GetTexture(L"Star_Empty");
    m_retryButtonTex = GET_SINGLE(ResourceManager)->GetTexture(L"Retry_Btn");
    m_stageSelectButtonTex = GET_SINGLE(ResourceManager)->GetTexture(L"Stage_Select_Btn");

    m_starCount = 0;
    m_starConditions = {};

    SceneManager* sceneManager = GET_SINGLE(SceneManager);
    const StageResult result = sceneManager->GetStageResult();
    m_stageResult = result;
    if (result.totalMoney > 0)
    {
        const int requiredMoney = result.totalMoney / 2 + result.totalMoney % 2;
        m_starConditions[0] = result.collectedMoney >= requiredMoney;
        m_starConditions[1] = result.collectedMoney >= result.totalMoney;
        m_starConditions[2] = result.elapsedSeconds <= result.timeStarLimitSeconds;

        for (bool earned : m_starConditions)
        {
            if (earned)
                ++m_starCount;
        }
    }
    if (!sceneManager->GetRetryScene().empty())
        sceneManager->RecordStageBestStars(sceneManager->GetRetryScene(), m_starCount);

    m_retryButtonOwner = AddObject<Object>(Layer::Default);
    m_retryButtonOwner->SetPos({ WINDOW_WIDTH * 0.4f, WINDOW_HEIGHT * 0.82f });
    m_retryButtonOwner->SetSize({ 250.f, 82.f });
    m_retryButton = m_retryButtonOwner->AddComponent<Button>();
    m_retryButton->SetInputWindow(GET_SINGLE(Core)->GetHwnd());
    m_retryButton->SetInteractable(false);
    m_retryButton->SetClickCallback([]()
    {
        GET_SINGLE(SceneManager)->TransitionTo(
            GET_SINGLE(SceneManager)->GetRetryScene());
    });

    m_stageSelectButtonOwner = AddObject<Object>(Layer::Default);
    m_stageSelectButtonOwner->SetPos({ WINDOW_WIDTH * 0.6f, WINDOW_HEIGHT * 0.82f });
    m_stageSelectButtonOwner->SetSize({ 250.f, 82.f });
    m_stageSelectButton = m_stageSelectButtonOwner->AddComponent<Button>();
    m_stageSelectButton->SetInputWindow(GET_SINGLE(Core)->GetHwnd());
    m_stageSelectButton->SetInteractable(false);
    m_stageSelectButton->SetClickCallback([]()
    {
        GET_SINGLE(SceneManager)->TransitionTo(L"StageScene");
    });

    GET_SINGLE(SoundManager)->PlayBGM(L"Sound\\Result_Bgm.mp3");
}

void ResultScene::OnUpdate()
{
    constexpr float starDelay = 0.35f;
    constexpr float starDuration = 0.45f;

    for (int i = 0; i < m_starCount; ++i)
    {
        m_starElapsed[i] = std::min(
            m_starElapsed[i] + Time::GetUnscaledDT(),
            starDelay * i + starDuration);
    }

    bool starsFinished = true;
    for (int i = 0; i < m_starCount; ++i)
    {
        if (m_starElapsed[i] < starDelay * i + starDuration)
        {
            starsFinished = false;
            break;
        }
    }

    if (starsFinished)
        m_starGroupMoveElapsed = std::min(
            m_starGroupMoveElapsed + Time::GetUnscaledDT(), 0.35f);

    if (m_starGroupMoveElapsed >= 0.35f)
        m_resultTextFadeElapsed = std::min(
            m_resultTextFadeElapsed + Time::GetUnscaledDT(), 0.5f);

    const bool buttonsVisible = m_resultTextFadeElapsed >= 0.5f;
    if (m_retryButton != nullptr)
        m_retryButton->SetInteractable(buttonsVisible);
    if (m_stageSelectButton != nullptr)
        m_stageSelectButton->SetInteractable(buttonsVisible);
}
void ResultScene::OnRender(HDC hdc)
{
    constexpr int starTotal = 3;
    constexpr float starSize = 150.f;
    constexpr float starGap = 150.f;

    const float centerX = WINDOW_WIDTH * 0.5;
    constexpr float starMoveDistance = 50.f;
    const float moveProgress = std::clamp(m_starGroupMoveElapsed / 0.35f, 0.f, 1.f);
    const float centerY = WINDOW_HEIGHT * 0.25f - starMoveDistance * moveProgress;
    const float firstStarX = centerX - starGap;

    for (int i = 0; i < starTotal; ++i)
    {
        const Texture* texture = i < m_starCount
            ? m_filledStarTex
            : m_emptyStarTex;

        if (texture == nullptr)
            continue;

        constexpr float starDelay = 0.35f;
        constexpr float starDuration = 0.45f;
        const float progress = std::clamp(
            (m_starElapsed[i] - i * starDelay) / starDuration,
            0.f, 1.f);
        const float bounce = std::sin(
            progress * std::numbers::pi_v<float> * 3.f) * (1.f - progress);
        const float animatedSize = starSize * progress * (1.f + bounce * 0.45f);

        Utils::DrawTexture(
            hdc,
            texture,
            { firstStarX + i * starGap, centerY },
            { animatedSize, animatedSize });
    }

    if (m_resultTextFadeElapsed > 0.f)
    {
        GDISelector font(hdc, FontType::DefaultSmall);
        std::wostringstream elapsedStream;
        elapsedStream << std::fixed << std::setprecision(1)
            << m_stageResult.elapsedSeconds;
        std::wstring elapsedValue = elapsedStream.str();
        std::wstring elapsedText = L"총 걸린 시간: " + elapsedValue + L"초";

        int requiredMoney = m_stageResult.totalMoney / 2
            + m_stageResult.totalMoney % 2;
        std::wstring collectedMoney = std::to_wstring(m_stageResult.collectedMoney);
        std::wstring moneyText = L"총 획득 금액: " + collectedMoney
            + L"원 / " + std::to_wstring(m_stageResult.totalMoney) + L"원";
        const std::wstring timeLimitLabel = std::to_wstring(static_cast<int>(m_stageResult.timeStarLimitSeconds)) + L"초 안에 탈출";
        std::wstring criteriaLabels[] = {
            L"목표 금액의 절반 이상 채우기",
            L"목표 금액 전부 채우기",
            timeLimitLabel
        };
        std::wstring criteriaRecords[] = {
            L"- 모은 금액: " + collectedMoney + L"원 / " + std::to_wstring(requiredMoney) + L"원",
            L"- 모은 금액: " + collectedMoney + L"원 / " + std::to_wstring(m_stageResult.totalMoney) + L"원",
            L"- 걸린 시간: " + elapsedValue + L"초"
        };
        const float fade = std::clamp(m_resultTextFadeElapsed / 0.5f, 0.f, 1.f);
        const auto fadeColor = [fade](COLORREF background, COLORREF target)
        {
            const int red = static_cast<int>(GetRValue(background) +
                (GetRValue(target) - GetRValue(background)) * fade);
            const int green = static_cast<int>(GetGValue(background) +
                (GetGValue(target) - GetGValue(background)) * fade);
            const int blue = static_cast<int>(GetBValue(background) +
                (GetBValue(target) - GetBValue(background)) * fade);
            return RGB(red, green, blue);
        };

        const int textX = static_cast<int>(WINDOW_WIDTH * 0.5f);
        const int elapsedY = static_cast<int>(centerY + 50.f);
        const int moneyY = static_cast<int>(centerY + 150.f);
        const COLORREF elapsedBackground = ::GetPixel(hdc, textX, elapsedY);
        const COLORREF moneyBackground = ::GetPixel(hdc, textX, moneyY);

        Utils::DrawTextColorBox(hdc,
            { WINDOW_WIDTH * 0.5f, centerY + 105.f },
            { WINDOW_WIDTH * 0.8f, 36.f }, elapsedText,
            fadeColor(elapsedBackground, RGB(0, 0, 0)));
        Utils::DrawTextColorBox(hdc,
            { WINDOW_WIDTH * 0.5f, centerY + 150.f },
            { WINDOW_WIDTH * 0.8f, 36.f }, moneyText,
            fadeColor(moneyBackground, RGB(0, 0, 0)));
        constexpr float criteriaRowSpacing = 25.f;
        const Vec2 criteriaStarSize = { 30.f, 30.f };
        for (int i = 0; i < 3; ++i)
        {
            const float rowY = centerY + 205.f + i * criteriaRowSpacing;
            const Vec2 labelPos = { WINDOW_WIDTH * 0.35f, rowY };
            const Vec2 starPos = { WINDOW_WIDTH * 0.5f, rowY };
            const Vec2 recordPos = { WINDOW_WIDTH * 0.65f, rowY };
            const int labelX = static_cast<int>(labelPos.x);
            const int recordX = static_cast<int>(recordPos.x);
            const int rowPixelY = static_cast<int>(rowY);
            const COLORREF labelBackground = ::GetPixel(hdc, labelX, rowPixelY);
            const COLORREF recordBackground = ::GetPixel(hdc, recordX, rowPixelY);

            Utils::DrawTextColorBox(hdc, labelPos, { 400.f, 36.f },
                criteriaLabels[i], fadeColor(labelBackground, RGB(0, 0, 0)));
            Utils::DrawTextureAlpha(hdc,
                m_starConditions[i] ? m_filledStarTex : m_emptyStarTex,
                starPos, criteriaStarSize, static_cast<BYTE>(fade * 255.f));
            Utils::DrawTextColorBox(hdc, recordPos, { 400.f, 36.f },
                criteriaRecords[i], fadeColor(recordBackground, RGB(0, 0, 0)));
        }
    }
    if (m_resultTextFadeElapsed >= 0.5f &&
        m_retryButtonTex != nullptr && m_stageSelectButtonTex != nullptr)
    {
        const Vec2 retryPos = m_retryButtonOwner->GetPos();
        const Vec2 retrySize = m_retryButtonOwner->GetSize() * m_retryButton->GetVisualScale();
        const Vec2 stagePos = m_stageSelectButtonOwner->GetPos();
        const Vec2 stageSize = m_stageSelectButtonOwner->GetSize() * m_stageSelectButton->GetVisualScale();

        Utils::DrawTexture(hdc, m_retryButtonTex, retryPos, retrySize);
        Utils::DrawTexture(hdc, m_stageSelectButtonTex, stagePos, stageSize);

    }
}

void ResultScene::OnRenderBackground(HDC hdc)
{
    Utils::DrawTexture(hdc,
        m_backgroundTex,
        { WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2 }, { WINDOW_WIDTH, WINDOW_HEIGHT });
}
