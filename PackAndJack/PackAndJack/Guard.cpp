#include "pch.h"
#include "Guard.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "Utils.h"
#include "SightBuilder.h"
#include "CircleCollider.h"
#include "CollisionManager.h"
#include "Rigidbody.h"

Guard::Guard()
{
    m_texture = GET_SINGLE(ResourceManager)->GetTexture(L"Guard");
    m_collider = AddComponent<CircleCollider>(GetSize().x / 2.f);
    m_collider->SetOwner(this);
    AddComponent<Rigidbody>();
}

void Guard::Render(HDC hdc)
{
    if (m_camera == nullptr || m_texture == nullptr)
        return;

    const Vec2 screenPosition = m_camera->WorldToScreen(GetPos());
    const Vec2 screenSize = GetSize() * m_camera->GetZoom() * 3.5f;

    RenderSight(hdc);
    Utils::DrawTextureRotated(hdc, m_texture, screenPosition, screenSize, GetAngle());
}

void Guard::SetPath(const std::vector<Vec2>& path, bool loop)
{
    m_path = path;
    m_loopPath = loop;
    m_nextPointIndex = 0;
    FaceNextPoint();
    UpdateSight();
}

bool Guard::CanSeePlayer(const Object& player) const
{
    const Vec2 origin = GetPos();
    const Vec2 toPlayer = player.GetPos() - origin;
    const float distance = toPlayer.Length();

    if (distance > SIGHT_DISTANCE)
        return false;

    if (distance <= FLT_EPSILON)
        return true;

    const Vec2 direction = toPlayer / distance;
    const float lookAngle = GetAngle() + 90.f;
    const Vec2 forward = Vec2::FromAngle(DegToRad(lookAngle));
    const float minDot = std::cos(DegToRad(SIGHT_ANGLE * 0.5f));

    if (forward.Dot(direction) < minDot)
        return false;

    const UINT targetLayerMask =
        (1u << static_cast<UINT>(Layer::Obstacle)) |
        (1u << static_cast<UINT>(Layer::Enemy)) |
        (1u << static_cast<UINT>(Layer::Player));

    RaycastHit hit{};
    const bool didHit = GET_SINGLE(CollisionManager)->Raycast(
        origin, direction, distance, hit, targetLayerMask, m_collider);

    return didHit && hit.collider->GetOwner() == &player;
}
void Guard::FaceNextPoint()
{
    for (std::size_t checked = 0; checked < m_path.size(); ++checked)
    {
        if (m_nextPointIndex == m_path.size())
        {
            if (!m_loopPath)
                return;

            m_nextPointIndex = 0;
        }

        const Vec2 direction = m_path[m_nextPointIndex] - GetPos();
        if (direction.x != 0.f || direction.y != 0.f)
        {
            constexpr float textureForwardAngle = 90.f;
            SetAngle(RadToDeg(direction.Angle()) - textureForwardAngle);
            return;
        }

        ++m_nextPointIndex;
    }

    m_nextPointIndex = m_path.size();
}

void Guard::RenderSight(HDC hdc) const
{
    const Vec2 origin = GetPos();
    const std::vector<Vec2>& worldPoints = m_sightPoints;
    if (worldPoints.empty())
        return;

    const Vec2 screenOrigin = m_camera->WorldToScreen(origin);
    const POINT start = {
        static_cast<LONG>(screenOrigin.x),
        static_cast<LONG>(screenOrigin.y)
    };

    std::vector<POINT> points;
    points.reserve(worldPoints.size() + 2);
    points.push_back(start);

    for (const Vec2& worldPoint : worldPoints)
    {
        const Vec2 screenPoint = m_camera->WorldToScreen(worldPoint);
        points.push_back({
            static_cast<LONG>(screenPoint.x),
            static_cast<LONG>(screenPoint.y)
            });
    }

    points.push_back(start);

    if (points.size() < 3)
        return;

    HRGN sightRegion = ::CreatePolygonRgn(
        points.data(), static_cast<int>(points.size()), WINDING);

    if (sightRegion == nullptr)
        return;

    const int savedDC = ::SaveDC(hdc);
    if (savedDC != 0)
    {
        const int clipResult = ::ExtSelectClipRgn(hdc, sightRegion, RGN_AND);

        if (clipResult != ERROR && clipResult != NULLREGION)
        {
            constexpr BYTE sightAlpha = 150;
            const Vec2 screenSize = { WINDOW_WIDTH, WINDOW_HEIGHT };

            Utils::DrawAlpha(hdc, screenSize / 2.f, screenSize,
                RGB(255, 0, 0), sightAlpha);
        }

        ::RestoreDC(hdc, savedDC);
    }

    ::DeleteObject(sightRegion);
}
void Guard::UpdateSight()
{
    const Vec2 origin = GetPos();
    if (m_camera != nullptr)
    {
        const Vec2 viewLeftTop = m_camera->GetViewLeftTopWorld();
        const Vec2 viewSize = m_camera->GetViewSize();
        if (origin.x < viewLeftTop.x - SIGHT_DISTANCE ||
            origin.x > viewLeftTop.x + viewSize.x + SIGHT_DISTANCE ||
            origin.y < viewLeftTop.y - SIGHT_DISTANCE ||
            origin.y > viewLeftTop.y + viewSize.y + SIGHT_DISTANCE)
        {
            m_sightPoints.clear();
            return;
        }
    }

    const float lookAngle = GetAngle() + 90.f;

    m_sightPoints = SightBuilder::Build(
        origin,
        lookAngle,
        SIGHT_ANGLE,
        SIGHT_DISTANCE,
        SIGHT_STEPS,
        m_collider);
}

void Guard::Update()
{
    if (m_nextPointIndex < m_path.size())
    {
        const Vec2 target = m_path[m_nextPointIndex];
        const Vec2 toTarget = target - GetPos();
        const float distance = toTarget.Length();
        const float moveDistance = m_moveSpeed * fDT;

        if (distance <= moveDistance)
        {
            Translate(toTarget);
            ++m_nextPointIndex;
            FaceNextPoint();
        }
        else
        {
            Translate(toTarget.Normalized() * moveDistance);
        }
    }

    UpdateSight();
}
