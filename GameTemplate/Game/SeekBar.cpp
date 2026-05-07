#include "stdafx.h"
#include "SeekBar.h"

void SeekBar::Init() {
    m_soundSource = FindGO<nsK2EngineLow::SoundSource>("gameMusic");

    // 背景バーの初期化
    m_backSprite.Init("Assets/sprite/white.DDS", BAR_WIDTH, BAR_HEIGHT);
    m_backSprite.SetMulColor({ 0.1f, 0.1f, 0.1f, 0.7f }); // 半透明の黒
    m_backSprite.SetPosition(BAR_POS);

    // 進行バーの初期化
    m_progressSprite.Init("Assets/sprite/white.DDS", BAR_WIDTH, BAR_HEIGHT);
    m_progressSprite.SetMulColor({ 1.0f, 0.4f, 0.0f, 1.0f }); // オレンジ
    m_progressSprite.SetPosition(BAR_POS);

    // 3. ✨キラキラスプライト
    // "star.DDS" は ✨ の画像パスに書き換えてください。無ければ一旦 white.DDS でサイズを小さく(30x30)して試せます。
    m_starSprite.Init("Assets/sprite/kirakira.DDS", 40, 40);
    m_starSprite.SetPosition(BAR_POS);

    m_isInitialized = true;
}

void SeekBar::Update() {
    // 安全装置：初期化未完了、または再生停止中は計算しない
    if (!m_isInitialized || m_soundSource == nullptr || !m_soundSource->IsPlaying()) {
        return;
    }

    // 進行度の取得
    float total = m_soundSource->GetTotalTime();
    float current = m_soundSource->GetPlayTime();
    float progress = (total > 0.0f) ? (current / total) : 0.0f;
    progress = std::clamp(progress, 0.0f, 1.0f); // 0.0~1.0に収める

    // --- 背景バーの更新 ---
    m_backSprite.Update();

    // --- 進行バーの更新 ---
    // 1. 横幅を progress 倍にする
    m_progressSprite.SetScale({ progress, 1.0f, 1.0f });

    // 2. 左端を固定する計算
    // スプライトは中心基準で縮むため、(1.0 - progress) 分の半分だけ左にずらす必要がある
    float offsetX = (BAR_WIDTH * (1.0f - progress)) * 0.5f;
    Vector3 progressPos = BAR_POS;
    progressPos.x -= offsetX;

    m_progressSprite.SetPosition(progressPos);

    // --- ✨キラキラの座標計算 ---
    // バーの左端の座標は (BAR_POS.x - BAR_WIDTH / 2)
    // そこに (BAR_WIDTH * progress) を足すと現在の先端位置になる
    float barLeftEdge = BAR_POS.x - (BAR_WIDTH * 0.5f);
    float starX = barLeftEdge + (BAR_WIDTH * progress);

    Vector3 starPos = BAR_POS;
    starPos.x = starX;

	m_starSprite.SetMulColor(Vector4(1.8f, 1.8f, 1.8f, 1.0f)); // 明るくする
    m_starSprite.SetPosition(starPos);

    m_starSprite.Update();
    m_progressSprite.Update();
}

void SeekBar::Draw(RenderContext& rc) {
    if (!m_isInitialized) return;

    m_backSprite.Draw(rc);
    m_progressSprite.Draw(rc);
    m_starSprite.Draw(rc); // 一番手前に描画
}