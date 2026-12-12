#pragma once
#include "RaycastHit.h"

class Collider;
// 충돌 검사 담당. 콜라이더 명단과 레이어 표를 든다
struct Contact
{
	Collider* a;
	Collider* b;
	bool isTouch;    // 이번 프레임에도 닿았나
};
class CollisionManager
{
	DECLARE_SINGLE(CollisionManager);
public:
	void Update();
	void Clear();
	void Resolve(Collider* a, Collider* b);
	// 어느 레이어끼리 검사할지 (씬 Init 에서)
	void SetLayerCollision(Layer a, Layer b, bool on); // 체크표시하기
	bool IsLayerCollision(Layer a, Layer b) const; // 체크되었는지 확인
	void Register(Collider* collider); // 콜라이더 등록
	void Unregister(Collider* collider); // 콜라이더 해제
	
	bool Raycast(Vec2 origin, Vec2 dir, float maxDistacne, RaycastHit& hit, UINT layerMask, const Collider* ignore = nullptr) const;
private:
	static ULONGLONG MakeKey(const Collider* a, const Collider* b);
	bool IsOverlap(const Collider* a, const Collider* b) const;
	void CollisionLayerUpdate(Layer left, Layer right);      // 레이어 쌍 하나
	void CollisionColliderUpdate(Collider* a, Collider* b);  // 콜라이더 쌍 하나 ,Enter / Stay
	void ProcessExit();                                    // 이번에 안 닿은 쌍, Exit

private:
	// 레이어별 통
	vector<Collider*> m_byLayer[(UINT)Layer::END];
	// 지금 닿아 있는 쌍
	std::unordered_map<ULONGLONG, Contact> m_contacts;
	// 레이어 a 와 부딪히는 레이어들 (비트 하나 = 레이어 하나)
	UINT m_layerMask[(UINT)Layer::END] = {};
	// 명단 (빌린 포인터)
	vector<Collider*> m_colliders;

	inline static float CONTACT_SLOP = 0.5f; // 떨림 방지로 0.5픽셀 ㅓㅎ용
	inline static float CORRECTION = 0.8f;   // 튐 방지로 한번에 빼지말고 80%씩 빼기
	inline static float BOUNCE_MIN_SPEED = 50.f; // 이보다 느리게 부딪히면 튕기지 않게해서 바닥 진동안하도록

};

