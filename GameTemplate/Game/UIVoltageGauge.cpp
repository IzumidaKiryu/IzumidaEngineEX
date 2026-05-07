#include "stdafx.h"
#include "UIVoltageGauge.h"
#include "UIGaugeArc.h"

UIVoltageGauge::UIVoltageGauge() {}

UIVoltageGauge::~UIVoltageGauge() {
    delete m_arc; // 忘れずに解放
}

void UIVoltageGauge::Init() {
    // 1. 背景（器）の初期化
    m_backArc = new nsK2EngineLow::UIGaugeArc();
    m_backArc->Init("Assets/sprite/murasali.DDS", 400.0f, 400.0f, "Assets/shader/VoltageGauge.fx");
    m_backArc->SetPosition(Vector3(0.0f, -200.0f, 0.0f));

    m_arc = new nsK2EngineLow::UIGaugeArc();
    // 第4引数に新しいシェーダーのパスを渡す！
    m_arc->Init("Assets/sprite/murasali.DDS", 400.0f, 400.0f, "Assets/shader/VoltageGauge.fx");

    // 右上に配置
    m_arc->SetPosition(Vector3(0.0f, -200.0f, 0.0f));
}

void UIVoltageGauge::Update(float deltaTime) {
    // ボルテージの割合計算
    float targetRate = m_currentVoltage / m_maxVoltage;

    // HPゲージと同様の滑らかな追従
    m_displayRate += (targetRate - m_displayRate) * 8.0f * deltaTime;

    if (m_backArc) {
        // 背景は常に 1.0 (満タン) の状態で、ダメージフラッシュもなし
        // 色を暗くするために、Updateに「背景モード」のようなフラグを送るか、
        // 簡易的に第2引数に負の値を送ってシェーダー側で暗くします
        m_backArc->Update(1.0f, -0.5f, 0.0f, 1.57079f, 0.4f, 0.47f);
    }

    if (m_arc) {
        // ★HP用とは別の、右上専用Updateを呼ぶか、引数を変える
        m_arc->Update(m_displayRate, 0.0f, 0.0f, 1.57079f, 0.4f, 0.47f);
    }
}

void UIVoltageGauge::Draw(RenderContext& rc) {
    if (m_backArc) m_backArc->Draw(rc);
    if (m_arc) {
        m_arc->Draw(rc);
    }
}

void UIVoltageGauge::AddVoltage(float value) {
    m_currentVoltage += value; // ボルテージは「加算」することが多い
    if (m_currentVoltage > m_maxVoltage) m_currentVoltage = m_maxVoltage;
    if (m_currentVoltage < 0.0f) m_currentVoltage = 0.0f;
}