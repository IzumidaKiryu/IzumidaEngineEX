#pragma once
class SelectMusical;
class RhythmGame;
class Result:public IGameObject
{
public:
	Result();
	~Result();
	// 初期化(表示する値たちをRhythmGameクラスから貰い自分のメンバ変数に代入)
    void Init(int perfect, int greate, int good, int miss,int combo, std::string rank, int score );
    void Update() override;
    void Render(RenderContext&rc) override;

private:
    enum class Step {
        FadeIn,
        ShowTitle,
        ScoreCount,
        ShowPerfect,
        ShowGreat,
        ShowGood,
        ShowMiss,
        ShowCombo,
        ShowRank,
        ShowMenu
    };

    Step m_step = Step::FadeIn;
    float m_stepTimer = 0.0f;

    // スコア関係
    int m_finalScore = 0;
    int m_displayScore = 0;

    // 判定数
    int m_perfect=0, m_great=0, m_good=0, m_miss=0,m_combo=0;
	std::string m_rank="None";

    // ランク演出
    float m_rankScale = 0.0f;

    // フェード制御
    float m_fadeAlpha = 1.0f;

    // メニュー用
    int m_selectedIndex = 0;
    bool m_menuActive = false;

    // ジャケット画像
    SpriteRender m_backSprite;

    FontRender m_titleFont;
    FontRender m_scoreFont;
    FontRender m_perfectFont;
    FontRender m_greatFont;
    FontRender m_goodFont;
    FontRender m_missFont;
    FontRender m_comboFont;
    FontRender m_rankFont;
    FontRender m_menuFont;

    // ★追加: 文字の下に敷くプレート（背景）
    SpriteRender m_uiBackPlate;

    // ★追加: ランク表示用の画像（フォントはやめる）
    SpriteRender m_rankImage;

	SelectMusical* m_selectMusical = nullptr;
	RhythmGame* m_rhythmGame = nullptr;


    // ★追加: スコアゲージ
    SpriteRender m_gaugeBack; // 後ろの暗いバー
    SpriteRender m_gaugeFill; // 伸びる中身のバー

    // ゲージの最大サイズ（計算用）
    const float GAUGE_MAX_WIDTH = 600.0f;
    const float GAUGE_HEIGHT = 20.0f;

    // ゲージの基準位置（中心座標）
    const Vector3 GAUGE_POS = Vector3(100.0f, 300.0f, 0.0f);

    // 目標スコア（この値でゲージがMAXになる）
    int m_targetScore = 7122000; // 仮の値（Sランクボーダーなど）
};

