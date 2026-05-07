#pragma once

class RhythmGame;
class UISPGauge : public IGameObject
{
public:
    UISPGauge();
    ~UISPGauge();

    void Init();
    void Update(float deltaTime) ;
    void Draw(RenderContext& rc);

    void AddSP(float value);

    void ActivationSP();//SPを発動する。

private:
    float m_currentSP = 0.0f;
    float m_maxSP = 6000.0f;
    float m_displayRate = 1.0f;
    float m_damageFlash = 0.0f;
    float m_auraTime = 0.0f; // ★追加：オーラのアニメーション時間
    bool m_isMaxSP = false;

    // ゲージ本体と背景
    nsK2EngineLow::UIGaugeArc* m_arc = nullptr;
    nsK2EngineLow::UIGaugeArc* m_backArc = nullptr;
    nsK2EngineLow::UIGaugeArc* m_auraArc = nullptr; // ★追加：オーラ専用の板
	RhythmGame* m_rhythmGame = nullptr;

    // キャラクターパネル用
    SpriteRender m_charSprites[3]; // 左・中・右の3枚
};