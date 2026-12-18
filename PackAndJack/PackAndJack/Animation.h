#pragma once
class Animator;
class Animation
{
public:
	// 생성자
	Animation(Animator* animator, Texture* tex, Vec2 lt, Vec2 size, Vec2 step, int count, float frameTime, bool loop = true);
public:
	//void (*m_test)(); // 함수 포인터
	void Update();
	void Render(HDC hdc);
	void Render(HDC hdc, Vec2 pos, Vec2 size, float angle);
	void Reset();
public:
	// 프레임 사이즈 
	Vec2 GetFrameSize() const { return m_size; }
	bool IsFinished() const { return m_finished; }
	void SetStartEvent(std::function<void()> fn) { m_startEvent = std::move(fn); }
	void SetEndEvent(std::function<void()> fn) { m_endEvent = std::move(fn); }
	void AddFrameEvent(int frame, std::function<void()> fn);
public:
	void SetPlaybackSpeed(float speed)
	{
		m_playbackSpeed = std::max(speed, 0.f);
	}
private:
	void EnterFrame(int frame);
	bool IsCurrent() const;
private:
	Animator* m_animator = nullptr;
	Texture* m_tex = nullptr;
	Vec2 m_lt = {}; // Left Top
	Vec2 m_size = {}; // 한칸사이즈
	Vec2 m_step = {};  // 다음칸
	int m_count = 1; // 몇개 칸
	float m_frameTime = 0.1f;
	int m_frameIndex = 0;

	float m_timer = 0.f;
	float m_playbackSpeed = 1.f;

	bool m_finished = false;
	bool m_loop = true;
	std::function<void()> m_startEvent;
	std::function<void()> m_endEvent;
	vector< std::function<void()>> m_frameEvents;
};

