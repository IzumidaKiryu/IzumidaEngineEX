#pragma once
#include"SongData.h"
//楽曲選択画面のプログラム用クラス。

enum Difficulty
{
    EASY = 0,
    NORMAL = 1,
    HARD = 2
};
class RhythmGame;
class SelectMusical:public IGameObject
{
public:
    SelectMusical() = default;
    ~SelectMusical() = default;
    void Init();      // 初期化（JSON読み込み、テクスチャロード）
    void Update();    // 入力受付（左右移動・決定ボタン）
    void Render(RenderContext&rc);    // ジャケット・曲名の描画
    void Finalize();  // 終了処理（リソース解放など）

    SongData LoadSong(const std::string& filePath);
private:
    std::vector<SongData> m_songList;//楽曲データを保持。
    int m_currentIndex = 0;   // 選択中の曲番号

    // 内部処理
    void UpdateScroll();      // ←→入力によるスクロール処理
    void DrawUI();            // ジャケットとテキスト描画
    void OnDecide();          // 決定時の処理（シーン遷移）
    static const int DISPLAY_SLOT_NUM = 11; // 画面に同時に出す数
	SpriteRender m_2Dm_jacketSprite[DISPLAY_SLOT_NUM]; // ジャケット表示用スプライト
	RhythmGame* m_rythmGame = nullptr; // リズムゲームシーンへのポインタ
	SpriteRender m_bgSprite;          // 背景スプライト
    SE* m_tap=nullptr;
    FontRender m_titleFont;
    FontRender m_artistFont;
	bool m_isSelected = false; // 曲が決定されたかどうか

private:
    float m_displayScrollY = 0.0f;    // 表示上のスクロール位置
    SpriteRender m_detailPanel;       // 右側の詳細ボード用
    SpriteRender m_bigJacket[DISPLAY_SLOT_NUM];         // 右側の大きく表示するジャケット

    int m_difficultyIndex = Difficulty::EASY; // 0:初級, 1:中級, 2:上級
    FontRender m_difficultyFonts[DISPLAY_SLOT_NUM]; // 3つ分のテキスト

	SpriteRender m_selectBagSprite; // 選択枠スプライト
	FontRender m_selectSpace; // 「決定」用フォント

	SpriteRender m_selectMusicalTitle; // 楽曲選択タイトルスプライト
	FontRender m_selectMusicalTitleFont; // 楽曲選択タイトルフォント

    // SelectMusical.h の private メンバに追加
private:
    float m_targetScrollValue = 0.0f;   // ★目的地（無限に増減する）
    float m_displayScrollValue = 0.0f;  // ★現在の表示位置（目的地を追いかける）
};

