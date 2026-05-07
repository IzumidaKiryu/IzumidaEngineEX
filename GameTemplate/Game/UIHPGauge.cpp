#include "stdafx.h"
#include "UIHPGauge.h"
#include "UIGaugeArc.h"

UIHPGauge::UIHPGauge() {}

UIHPGauge::~UIHPGauge() {
    delete m_arc;
}

void UIHPGauge::Init() {

    m_backGrayArc = new UIGaugeArc();
    m_backGrayArc->Init("Assets/sprite/hanen.DDS", 400.0f, 400.0f);
    m_backGrayArc->SetPosition(Vector3(0.0f, -200.0f, 0.0f)); // 画面中央に配置

	m_backArc = new UIGaugeArc();
	m_backArc->Init("Assets/sprite/murasali.DDS", 400.0f, 400.0f);
	m_backArc->SetPosition(Vector3(0.0f, -200.0f, 0.0f)); // 画面中央に配置
    // ★インスタンスを new で生成
    m_arc = new UIGaugeArc();
    // 最新版のUIHPGaugeArc::Init(パス, 幅, 高さ) を呼ぶ
    m_arc->Init("Assets/sprite/murasali.DDS", 400.0f, 400.0f);
	m_arc->SetPosition(Vector3(0.0f, -200.0f,0.0f)); // 画面中央に配置

   

	m_heartSprite.Init("Assets/sprite/Heart.DDS", 30.0f, 30.0f);
    m_heartSprite.SetPosition(Vector3(-45.0f, -230.0f, 0.0f)); // HPゲージの左側に配置

	
  
}

void UIHPGauge::Update(float deltaTime) {
    // HPの割合計算と、滑らかなゲージの動き
    float targetRate = m_currentHP / m_maxHP;
    m_displayRate += (targetRate - m_displayRate) * 8.0f * deltaTime;

    // ダメージフラッシュ（白光り）の減衰
    m_damageFlash = max(0.0f, m_damageFlash - deltaTime * 3.0f);

	//背景の半円プレートの更新
    if (m_backGrayArc) {
        m_backGrayArc->Update(1.0f, -0.5f, 0.0f, 3.14159f, 0.0f, 0.5f);
    }

    if (m_backArc) {
		m_backArc->Update(1.0f, -0.5f, 1.9679f, 3.14159f, 0.4f, 0.47f);
    }

    // 描画部品に最新の値を送る
    if (m_arc) {
        m_arc->Update(m_displayRate, m_damageFlash, 1.9679f, 3.14159f, 0.4f, 0.47f);
    }
    if (m_displayRate < 0.3f)m_heartSprite.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 1.0f));
	else if (m_displayRate < 0.7f)m_heartSprite.SetMulColor(Vector4(1.0f, 1.0f, 0.0f, 1.0f));
	else m_heartSprite.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

    m_heartSprite.Update();
   
}

void UIHPGauge::Draw(RenderContext& rc) {

	// 背景の半円プレートを描画
    if (m_backGrayArc) {
        m_backGrayArc->Draw(rc);
    }
	// 背景のゲージを描画
	if (m_backArc) {
		m_backArc->Draw(rc);
	}
    // 描画部品に描画命令（g_renderingEngineへの登録）を出す
    if (m_arc) {
        m_arc->Draw(rc);
    }
	m_heartSprite.Draw(rc);//
}

void UIHPGauge::AddDamage(float value) {
    m_currentHP -= value;
    if (m_currentHP < 0) {
        m_currentHP = 0;
		is_gameOver = true; // HPが0以下になったらゲームオーバー
    }
    m_damageFlash = 1.0f; // ダメージを受けた瞬間にフラッシュ
}

void UIHPGauge::Heal(float value) {
    m_currentHP += value;
    if (m_currentHP > m_maxHP) m_currentHP = m_maxHP;
}