#pragma once
#include <array>
#include <cstddef>

struct StageInfo
{
    const wchar_t* title;
    const wchar_t* sceneKey;
    const wchar_t* previewTextureKey;
};

class StageSelectionManager
{
public:
    const StageInfo& GetSelectedStage() const
    {
        return STAGES[m_selectedIndex];
    }

    void SelectPrevious()
    {
        if (m_selectedIndex > 0)
            --m_selectedIndex;
    }

    void SelectNext()
    {
        if (m_selectedIndex + 1 < STAGES.size())
            ++m_selectedIndex;
    }

private:
    static constexpr std::array<StageInfo, 2> STAGES = { {
        { L"편의점", L"Store", L"Post_Store" },
        { L"은행", L"Bank", L"Post_Bank"}
    } };

    std::size_t m_selectedIndex = 0;
};