#pragma once
class UIVoltageGauge : public IGameObject
{
public:
	UIVoltageGauge();
	~UIVoltageGauge();
	void Init();
	void Update(float deltaTime);
	void Draw(RenderContext& rc);
	void AddVoltage(float voltage);

	void SetMaxVoltage(float maxVoltage) { m_maxVoltage = maxVoltage; }

private:
	float m_currentVoltage = 0.0f;
	float m_maxVoltage = 100.0f;//SetMaxVoltage()で曲の目標スコアをぶちこんでね
	float m_displayRate = 1.0f;
	float m_damageFlash = 0.0f;
	

	// ★ポインタとして宣言する（これでdeleteやif(m_arc)が通るようになります）
	nsK2EngineLow::UIGaugeArc* m_arc = nullptr;      // 表のゲージ
	nsK2EngineLow::UIGaugeArc* m_backArc = nullptr;  // ★背景（器）用を追加
};

