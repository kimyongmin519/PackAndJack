#pragma once
#include "Scene.h"
#include "SceneManager.h"
#include <array>

class Texture;
class Button;
class Object;
class ResultScene : public Scene
{
public:
    void Init() override;

protected:
    void OnUpdate() override;
    void OnRender(HDC hdc) override;
    void OnRenderBackground(HDC hdc) override;
private:
    int m_starCount = 0;
    std::array<bool, 3> m_starConditions = {};
    std::array<float, 3> m_starElapsed = {};
    float m_starGroupMoveElapsed = 0.f;
    float m_resultTextFadeElapsed = 0.f;
    StageResult m_stageResult = {};
    const Texture* m_backgroundTex = nullptr;
    const Texture* m_filledStarTex = nullptr;
    const Texture* m_emptyStarTex = nullptr;
    const Texture* m_retryButtonTex = nullptr;
    const Texture* m_stageSelectButtonTex = nullptr;
    Object* m_retryButtonOwner = nullptr;
    Object* m_stageSelectButtonOwner = nullptr;
    Button* m_retryButton = nullptr;
    Button* m_stageSelectButton = nullptr;
};

