#pragma once

// 前方宣言

class UIHPGauge : public IGameObject {
public:
    UIHPGauge();
    ~UIHPGauge();
    void Init();  
    void Update(float deltaTime);
    void Draw(RenderContext& rc);

    void AddDamage(float value);
	void Heal(float value);

	void SetMaxHP(float maxHP) { 
        m_maxHP = maxHP; 
		m_currentHP = maxHP;
    } 

	bool IsGameOver() const { return is_gameOver; }

private:
    float m_currentHP = 100.0f;
    float m_maxHP = 100.0f;
    float m_displayRate = 1.0f;
    float m_damageFlash = 0.0f;
	bool is_gameOver = false;

    // ★ポインタとして宣言する（これでdeleteやif(m_arc)が通るようになります）
    nsK2EngineLow::UIGaugeArc* m_arc = nullptr;
	nsK2EngineLow::UIGaugeArc* m_backArc = nullptr;
	nsK2EngineLow::UIGaugeArc* m_backGrayArc = nullptr;
	SpriteRender m_heartSprite;
};