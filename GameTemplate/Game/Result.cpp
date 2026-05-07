#include "stdafx.h"
#include "Result.h"
#include "SelectMusical.h"
#include "RhythmGame.h"
#include "Loading.h"

// 便利な関数: HSV(色相, 彩度, 明度) を RGB に変換する
// h: 0.0～1.0 (色), s: 0.0～1.0 (鮮やかさ), v: 0.0～1.0 (明るさ)
Vector4 HSVtoRGB(float h, float s, float v)
{
    float r, g, b;
    int i = (int)(h * 6);
    float f = h * 6 - i;
    float p = v * (1 - s);
    float q = v * (1 - f * s);
    float t = v * (1 - (1 - f) * s);

    switch (i % 6) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    case 5: r = v; g = p; b = q; break;
    default: r = v; g = t; b = p; break;
    }
    return Vector4(r, g, b, 1.0f); // アルファは1.0
}

Result::Result()
{
}
Result::~Result()
{
}

void Result::Init(int perfect, int great, int good, int miss,int combo ,std::string rank ,int score )
{
    //メンバ変数に代入
	m_perfect = perfect;
	m_great = great;
	m_good = good;
	m_miss = miss;  
    m_combo = combo;      //一旦未実装なのでコメントアウト
	m_rank = rank;
    m_finalScore = score;

    //他のメンバ変数を初期化
       // タイトル
    m_titleFont.SetText(L"RESULT");
    m_titleFont.SetPosition(-640, 100, 0);
    m_titleFont.SetScale(1.5f);

    // スコア
    m_scoreFont.SetText(L"SCORE: 0");
    m_scoreFont.SetPosition(120, 350, 0);

    // 判定数
    m_perfectFont.SetPosition(100, -120, 0);
    m_greatFont.SetPosition(100, -160, 0);
    m_goodFont.SetPosition(100, -200, 0);
    m_missFont.SetPosition(100, -240, 0);
    m_comboFont.SetPosition(100, -280, 0);

    // ランク
    m_rankFont.SetPosition(320, 400, 0);
    m_rankFont.SetScale(0.0f);

    // メニュー
    m_menuFont.SetText(L"Next");
    m_menuFont.SetPosition(-640, -440, 0);

    //背景
	m_backSprite.Init("Assets/sprite/ResultBackKari.DDS", 1920, 1080);
	m_backSprite.SetMulColor(Vector4(0.7, 0.7, 0.7, 1));

    // 演出制御
    m_fadeAlpha = 1.0f;
    m_displayScore = 0;
    m_step = Step::FadeIn;
    m_stepTimer = 0.0f;

	//m_pmxLoader.LoadFromFile("Assets/MMD/Nozomiver.pmx",m_model);
 //   auto& mainRT = g_renderingEngine->GetMainRenderTarget();
 //   m_pmxRender.Init(m_model, mainRT.GetColorBufferFormat(), mainRT.GetDepthBufferFormat());
 //   g_renderingEngine->AddPMXObject(&m_pmxRender);

    g_camera3D->SetPosition(Vector3(40.0f, 18.0f, -50.0f));
    g_camera3D->SetTarget(Vector3(40.0f, 18.0f, 0.0f));
    g_camera3D->Update();

    // ---------------------------------------------------
    // ★1. UI背景プレート（半透明の黒帯）を作る
    // ---------------------------------------------------
    // 白い画像を読み込む
    m_uiBackPlate.Init("Assets/sprite/white.DDS", 100, 100);

    // 色を「黒」で「半透明(0.5)」にする
    m_uiBackPlate.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.6f));

    // 位置とサイズ調整（画面右側を覆うように）
    // ※座標系によりますが、例えば画面右半分に置くなら
    m_uiBackPlate.SetPosition(Vector3(300.0f, 0.0f, 0.0f));
    m_uiBackPlate.SetScale(Vector3(6.0f, 8.0f, 1.0f)); // 縦横に引き伸ばす！


    // ---------------------------------------------------
    // ★2. ランク画像を読み込む
    // ---------------------------------------------------
    std::string rankPath = "Assets/sprite/Rank_" + m_rank + ".DDS";
    // 例: m_rankが"S"なら "Assets/sprite/Rank_S.dds" を読みに行く

    // もしファイルが無くてエラーになるのが怖い場合は、if文で分岐してもOK
    // if (m_rank == "S") rankPath = "...";

    m_rankImage.Init(rankPath.c_str(), 300, 300); // 大きめのサイズで！

    // 位置設定（右上の目立つところ）
    m_rankImage.SetPosition(Vector3(450.0f, 200.0f, 0.0f));

    // 最初は隠しておく（スケール0）
    m_rankImage.SetScale(Vector3(0.0f, 0.0f, 0.0f));

    // ---------------------------------------------------
    // ★3. スコアゲージを作る
    // ---------------------------------------------------
    // (A) 背景バー（グレー）
    m_gaugeBack.Init("Assets/sprite/white.DDS", 100, 100); // 元は100x100と仮定
    m_gaugeBack.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 0.8f)); // 暗いグレー

    // サイズ設定 (100pxの画像を何倍すればいいか計算)
    // 幅 600px にしたいなら 6.0倍
    m_gaugeBack.SetScale(Vector3(GAUGE_MAX_WIDTH / 100.0f, GAUGE_HEIGHT / 100.0f, 1.0f));
    m_gaugeBack.SetPosition(GAUGE_POS);


    // (B) 中身バー（ピンクとか水色とか）
    m_gaugeFill.Init("Assets/sprite/white.DDS", 100, 100);
    // スクスタっぽいグラデーションは難しいので、とりあえず綺麗なピンク色に！
    m_gaugeFill.SetMulColor(Vector4(1.0f, 0.4f, 0.7f, 1.0f));

    // 最初は長さ0にしておく
    m_gaugeFill.SetScale(Vector3(0.0f, GAUGE_HEIGHT / 100.0f, 1.0f));

    // 位置の初期化（左端に合わせておく計算）
    // 左端 = 中心X - (最大幅 / 2)
    m_gaugeFill.SetPosition(Vector3(GAUGE_POS.x - GAUGE_MAX_WIDTH / 2.0f, GAUGE_POS.y, 0.0f));
}

void Result::Update()
{
    auto& mainRTR = g_renderingEngine->GetMainRenderTarget();


    if (this->IsActive() == false) {
		DeleteGO(this);
    }

    switch (m_step) {
    case Step::FadeIn:
        m_fadeAlpha -= 0.02f;
        if (m_fadeAlpha <= 0) {
            m_step = Step::ShowTitle;
            m_stepTimer = 0.0f;
        }
        break;

    case Step::ShowTitle:
        if (m_stepTimer > 1.0f) {
            m_step = Step::ScoreCount;
            m_stepTimer = 0.0f;
        }
        break;

    case Step::ScoreCount:
        if (m_displayScore < m_finalScore) {
            m_displayScore += (int)(m_finalScore * 0.02f);
            if (m_displayScore > m_finalScore) m_displayScore = m_finalScore;
            std::wstring scoreText = L"SCORE: " + std::to_wstring(m_displayScore);
            m_scoreFont.SetText(scoreText.c_str());

            // ★追加: ゲージの長さを更新する計算

            // 1. 進捗率 (0.0 ～ 1.0) を計算
            float rate = (float)m_displayScore / (float)m_targetScore;
            if (rate > 1.0f) rate = 1.0f; // 飛び出し防止

            // 2. 現在の幅 (px)
            float currentWidth = GAUGE_MAX_WIDTH * rate;

            // 3. スケールに適用 (元の画像が100pxなので /100.0f)
            m_gaugeFill.SetScale(Vector3(currentWidth / 100.0f, GAUGE_HEIGHT / 100.0f, 1.0f));

            // 4. 位置ズレ補正（ここが大事！）
            // 「左端」を基準に、「現在の幅の半分」だけ右にずらした場所が、新しい中心
            float leftEdge = GAUGE_POS.x - (GAUGE_MAX_WIDTH / 2.0f);
            float newCenterX = leftEdge + (currentWidth / 2.0f);

            m_gaugeFill.SetPosition(Vector3(newCenterX, GAUGE_POS.y, 0.0f));
        }
        else if (m_stepTimer > 0.5f) {
            m_step = Step::ShowPerfect;
            m_stepTimer = 0.0f;
        }
        break;

    case Step::ShowPerfect:
        if (m_stepTimer <= 0.02f) {
            std::wstring text = L"PERFECT: " + std::to_wstring(m_perfect);
            m_perfectFont.SetText(text.c_str());
        }
        if (m_stepTimer > 0.5f) { m_step = Step::ShowGreat; m_stepTimer = 0.0f; }
        break;

    case Step::ShowGreat:
        if (m_stepTimer <= 0.02f) {
            std::wstring text = L"GREAT: " + std::to_wstring(m_great);
            m_greatFont.SetText(text.c_str());
        }
        if (m_stepTimer > 0.5f) { m_step = Step::ShowGood; m_stepTimer = 0.0f; }
        break;

    case Step::ShowGood:
        if (m_stepTimer <= 0.02f) {
            std::wstring text = L"GOOD: " + std::to_wstring(m_good);
            m_goodFont.SetText(text.c_str());
        }
        if (m_stepTimer > 0.5f) { m_step = Step::ShowMiss; m_stepTimer = 0.0f; }
        break;

    case Step::ShowMiss:
        if (m_stepTimer <= 0.02f) {
            std::wstring text = L"MISS: " + std::to_wstring(m_miss);
            m_missFont.SetText(text.c_str());
        }
        if (m_stepTimer > 0.5f) { m_step = Step::ShowCombo; m_stepTimer = 0.0f; }
        break;

    case Step::ShowCombo:
        if (m_stepTimer <= 0.02f) {
            std::wstring text = L"MAX COMBO: " + std::to_wstring(m_combo);
            m_comboFont.SetText(text.c_str());
        }
        if (m_stepTimer > 0.5f) { m_step = Step::ShowRank; m_stepTimer = 0.0f; }
        break;

    case Step::ShowRank:
    {
        // アニメーション時間（0.25秒でドーン！と出す）
        float duration = 0.25f;

        if (m_stepTimer < duration) {
            // 0.0(開始) ～ 1.0(終了) の進行度を作る
            float t = m_stepTimer / duration;

            // ★イージング関数: EaseOutQuart (急速に変化して、最後はゆっくり)
            // t が増えるにつれて、急激に 1.0 に近づくカーブ
            float ease = 1.0f - pow(1.0f - t, 4.0f);

            // ★計算式: 「5倍」から「1倍」へ変化させる
            // Scale = 開始サイズ - (変化量 * イージング)
            // 5.0 から 4.0 分だけ減らして 1.0 にする
            m_rankScale = 5.0f - (4.0f * ease);

            // ★コツ: 巨大なときは少し透明にしておくと、目に優しい＆上品になります
            // (最初 0.0 -> 最後 1.0)
            m_rankImage.SetMulColor(Vector4(1, 1, 1, ease));
        }
        else {
            // アニメ終了後は正規サイズ
            m_rankScale = 1.0f;
            m_rankImage.SetMulColor(Vector4(1, 1, 1, 1)); // 不透明に戻す

            // ★ここで「ドン！」という着地音(SE)を鳴らすと完璧です！
            // PlaySE("Impact.wav");
        }

        // ★修正: フォントではなく、画像にスケールを適用
        m_rankImage.SetScale(Vector3(m_rankScale, m_rankScale, 1.0f));

        // タイマーが進んだら次へ
        if (m_stepTimer > 1.0f) {
            m_step = Step::ShowMenu;
            m_menuActive = true;
        }
        break;
    }
    case Step::ShowMenu:
        // ここで入力を受け付けてシーン遷移
        break;
    }
    m_stepTimer += g_gameTime->GetFrameDeltaTime();
    if (m_step == Step::ShowMenu && g_pad[0]->IsTrigger(enButtonA)) {
		// ローディングシーンを挟んでセレクトシーンへ移動
        auto* loading = NewGO<Loading>(1, "loading");
        loading->Init([=]()
            {
                m_rhythmGame = FindGO<RhythmGame>("ryGame");
                DeleteGO(m_rhythmGame);
                m_selectMusical = NewGO<SelectMusical>(0,"music");
				m_selectMusical->Init();

            }, 
            nullptr,
            this
                );// ★ここ！「私を消すのは任せます」と渡す

		
        
    }

    // ゲージが表示されている間はずっと実行する
    if (m_step > Step::ScoreCount)
    {
        float time = g_gameTime->GetTotalTime();
        float hue = fmod(time * 0.2f, 1.0f);
        Vector4 rainbowColor = HSVtoRGB(hue, 0.6f, 1.0f);
        m_gaugeFill.SetMulColor(rainbowColor);
    }

	m_rankImage.Update();
	m_uiBackPlate.Update();
    m_gaugeBack.Update();
    m_gaugeFill.Update();
}

void Result::Render(RenderContext&rc)
{
	//背景
	//m_backSprite.Draw(rc);

    m_uiBackPlate.Draw(rc);
    // ★追加: ゲージ描画
    m_gaugeBack.Draw(rc); // 背景が先
    if (m_step >= Step::ScoreCount) {
        m_gaugeFill.Draw(rc); // 中身が後
    }
    if (m_step >= Step::ShowTitle)   m_titleFont.Draw(rc);
    if (m_step >= Step::ScoreCount)  m_scoreFont.Draw(rc);
    if (m_step >= Step::ShowPerfect) m_perfectFont.Draw(rc);
    if (m_step >= Step::ShowGreat)   m_greatFont.Draw(rc);
    if (m_step >= Step::ShowGood)    m_goodFont.Draw(rc);
    if (m_step >= Step::ShowMiss)    m_missFont.Draw(rc);
    if (m_step >= Step::ShowCombo)   m_comboFont.Draw(rc);
	if (m_step >= Step::ShowRank)    m_rankImage.Draw(rc);
    if (m_step >= Step::ShowMenu)    m_menuFont.Draw(rc);

}