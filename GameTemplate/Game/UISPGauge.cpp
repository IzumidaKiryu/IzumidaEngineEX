#include "stdafx.h"
#include "UISPGauge.h"
#include "RhythmGame.h"

UISPGauge::UISPGauge() {}

UISPGauge::~UISPGauge()
{
    delete m_arc;
    delete m_backArc;
}

void UISPGauge::Init()
{
    // 1. 半円ゲージの初期化 (少し大きめにするイメージ)
    m_arc = new nsK2EngineLow::UIGaugeArc();
	m_arc->Init("Assets/sprite/hanen.DDS", 400.0f, 400.0f, "Assets/shader/SPGauge.fx");//SPゲージ用にシェーダーを変更

    m_backArc = new nsK2EngineLow::UIGaugeArc();
	m_backArc->Init("Assets/sprite/white.DDS", 400.0f, 400.0f, "Assets/shader/HPGauge.fx");//背景は白い半円で、HPゲージと同じシェーダーを使う（描画方法はSPゲージ側で調整）

    // 1.5倍くらいのサイズでオーラを初期化
    m_auraArc = new nsK2EngineLow::UIGaugeArc();
	m_auraArc->Init("Assets/sprite/white.DDS", 600.0f, 600.0f, "Assets/shader/SPAura.fx");// オーラ専用のシェーダーを使用（SPAura.fx）して、描画方法を調整します
    // ★追加：ピボットを中心にする（UIGaugeArcにSetPivotがない場合は作成するか、m_pivotをpublicにしてください）
    m_auraArc->SetPivot({ 0.5f, 0.5f });

    // 座標設定 (画面下中央に配置する例)
    Vector3 basePos = { 0.0f, -200.0f, 0.0f };
    m_arc->SetPosition(basePos);
    m_backArc->SetPosition(basePos);
    Vector3 auraPos = { 0.0f, -400.0f, 0.0f }; // この値を調整して位置を合わせます
    m_auraArc->SetPosition(auraPos);
    // 2. キャラクター画像3枚の初期化
    // 画像パスは適宜修正してください
    const char* charPaths[3] = {
        "Assets/sprite/sprite/AppEndless.DDS",
        "Assets/sprite/sprite/AppSekai.DDS",
        "Assets/sprite/sprite/AppFes.DDS"
    };

    for (int i = 0; i < 3; i++) {
        // 長方形のサイズを設定 (例: 横180, 縦280)
		m_charSprites[i].Init(charPaths[i], 96, 144, "Assets/shader/SPCharClip.fx");//キャラの画像を初期化。シェーダーはSPCharClip.fxを使用して、枠内で切り取ります。
    }

	m_rhythmGame = FindGO<RhythmGame>("ryGame");
}

void UISPGauge::Update(float deltaTime)
{
	// SP量はMaxを超えない。
    if(m_currentSP>m_maxSP)
    {
        m_currentSP = m_maxSP;
	}
    if (m_currentSP == m_maxSP) {
        m_isMaxSP = true;
    }
    else{
        m_isMaxSP = false;
	}

    if (m_isMaxSP == true && g_pad[0]->IsTrigger(enButtonX)) {
        ActivationSP();
    }

    // 100%の時だけ時間を進める
    if (m_isMaxSP) {
        m_auraTime += g_gameTime->GetFrameDeltaTime();
    }
    else {
        m_auraTime = 0.0f;
    }
    // 1. SPレートの更新（追いかけっこ）
    float targetRate = m_currentSP / m_maxSP;
    m_displayRate += (targetRate - m_displayRate) * 5.0f * deltaTime;

    // 2. 角度の計算（左から右へ）
    // 開始角度：3.14159f (左端) 固定
    float sAngle = 3.14159f;

    // 終了角度：左端から SP の割合分だけ右（マイナス方向）へ進む
    // 割合が 0% なら 3.14、100% なら 0.0 になります
    float eAngle = 3.14159f - (3.14159f * m_displayRate);

    // 3. ゲージの更新
    // 背景（backArc）は左から右までの全開状態で固定
    if (m_backArc) m_backArc->Update(1.0f, 0.0f, 0.0f, 3.14159f, 0.0f, 0.39f);

    // --- キャラクターパネルの配置計算（ここは変更なし） ---
    Vector3 centerPos = { 0.0f, -400.0f, 0.0f };
    float radius = 140.0f;
    float angles[3] = { 2.356f, 1.570f, 0.785f };

    for (int i = 0; i < 3; i++) {
        Vector3 pos = centerPos;
        pos.x += cosf(angles[i]) * radius;
        pos.y += 78;
        m_charSprites[i].SetPosition(pos);
        m_charSprites[i].Update();
    }

    // ★オーラの更新 (innerRadius=0.39f, auraRange=0.2f 程度)
    // damageFlash の代わりに m_auraTime を渡すようにシェーダー側と合わせます
    if (m_auraArc) {
        m_auraArc->Update(m_displayRate, m_auraTime, 3.14159f, 0.0f, 0.2f, 0.3f);
    }

    // ★動く方のゲージ（m_arc）に計算した角度を渡す
    // sAngle(3.14) から eAngle(減少していく値) までが描画されます
    if (m_arc) m_arc->Update(m_displayRate, m_damageFlash, sAngle, eAngle, 0.0f, 0.39f);
}
void UISPGauge::Draw(RenderContext& rc)
{

    // 1. オーラを一番後ろに描画
    if (m_isMaxSP && m_auraArc) {
        m_auraArc->Draw(rc);
    }
    // 背景 -> ゲージ -> キャラの順で描画
    if (m_backArc) m_backArc->Draw(rc);

    for (int i = 0; i < 3; i++) {
        m_charSprites[i].Draw(rc);
    }
    if (m_arc)     m_arc->Draw(rc);

}

void UISPGauge::AddSP(float value)
{
    m_currentSP = fminf(m_maxSP, fmaxf(0.0f, m_currentSP + value));
}

void UISPGauge::ActivationSP()
{
	//ここにSP使用時の処理を追加する
	//SPを0にする、メインの3人のアピール値合計をスコア加算、RythmGame側のisSPActiveをtrueにする等
    m_rhythmGame->AddSPVoltage();
    m_rhythmGame->SPAct();
	m_currentSP = 0.0f;
}
