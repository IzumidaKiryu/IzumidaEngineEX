#include "stdafx.h"
#include "SelectMusical.h"
#include "nlohmann/json.hpp"
#include "fstream"
#include "RhythmGame.h"
#include "Loading.h"

// string (UTF-8) を wstring に変換するヘルパー関数
std::wstring ToWString(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    std::wstring wstr(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
    return wstr.c_str(); // 終端ヌル文字を除去するため c_str() 経由
}

SongData SelectMusical::LoadSong(const std::string& filePath) {
    std::ifstream ifs(filePath);
    nlohmann::json j;
    ifs >> j;

    for (auto& v : j["songs"]) {
        SongData song;
        song.id = v.value("id", 0);
        song.title = v.value("title", "");
        song.artist = v.value("artist", "");
        song.jacketPath = v.value("jacket", "");
		song.selsectPath = v.value("select", "");
        song.audioPath = v.value("audio", "");
		song.jsonPath = v.value("json", "");
        m_songList.push_back(song);
    }
   
	return m_songList[0];
}
void SelectMusical::UpdateScroll()
{
    if (g_pad[0]->IsTrigger(enButtonUp)) {
        m_currentIndex = (m_currentIndex - 1 + m_songList.size()) % m_songList.size();
        m_targetScrollValue -= 1.0f; // ★無限に減り続ける
    }
    if (g_pad[0]->IsTrigger(enButtonDown)) {
        m_currentIndex = (m_currentIndex + 1) % m_songList.size();
        m_targetScrollValue += 1.0f; // ★無限に増え続ける
    }
}
void SelectMusical::DrawUI()
{
}
void SelectMusical::OnDecide()
{
    // 1. ロード画面を作る
    auto* loading = NewGO<Loading>(1, "loading");

    // 2. Initを呼ぶ (引数が変わりました！)
    loading->Init(
        // --- 第1引数: 次のシーンを作る関数 ---
        [=]() {
            // リズムゲーム生成
            // (メンバ変数 m_rythmGame に入れていますが、NewGOで登録されるのでFindGOでも探せます)
            m_rythmGame = NewGO<RhythmGame>(0, "ryGame");

            // 選んだ曲のパスを渡して初期化（ここでスレッド起動＆分割ロード準備が始まります）
            m_rythmGame->Init(m_songList[m_currentIndex].jsonPath.c_str());
        },

        // --- ★第2引数: 準備完了チェック関数 (ここを追加！) ---
        [=]() -> bool {
            // "ryGame" という名前で探す
            auto* game = FindGO<RhythmGame>("ryGame");

            // ゲームが存在し、かつロード(GPU初期化)が終わっているか確認
            return (game && game->IsReady());
        },

        // --- 第3引数: 前のシーン (this) ---
        this
    );
}
void SelectMusical::Init()  
{  
    LoadSong("Assets/songData/songData.json");  
    //m_2Dm_jacketSprite を m_songList のサイズに基づいて初期化  
    for (int i = 0; i < m_songList.size(); ++i) {  
        m_2Dm_jacketSprite[i].Init(m_songList[i].selsectPath.c_str(), 500.0f, 250.0f); // 必要な引数を追加  
    }  

    for (int i = 0; i < m_songList.size(); ++i) {
        m_bigJacket[i].Init(m_songList[i].jacketPath.c_str(), 300.0f, 300.0f); // 必要な引数を追加
    }
	m_bgSprite.Init("Assets/sprite/murasali.DDS", 1920.0f, 1080.0f);
    // 詳細ボードの背景（白い半透明の画像など）
    m_detailPanel.Init("Assets/sprite/white.DDS", 700.0f, 750.0f);
    m_detailPanel.SetMulColor(Vector4(1, 1, 1, 0.7f));

	m_selectBagSprite.Init("Assets/sprite/Select.DDS", 250.0f, 100.0f);
    m_selectMusicalTitle.Init("Assets/sprite/musicSelection.DDS", 600, 200);
    m_selectMusicalTitle.SetMulColor(Vector4(1, 1, 1, 0.5f));
}

void SelectMusical::Update()
{
    if (IsActive() == true) {
		UpdateScroll();

        // --- 難易度切り替え (左右) ---
        if (g_pad[0]->IsTrigger(enButtonLeft)) {
            m_difficultyIndex = (m_difficultyIndex - 1 + 3) % 3;
        }
        if (g_pad[0]->IsTrigger(enButtonRight)) {
            m_difficultyIndex = (m_difficultyIndex + 1) % 3;
        }

       

        // ★重要：表示位置(display)をターゲット(target)になめらかに近づける
               // これにより 9 -> 0 になっても数値が戻らず、そのまま回り続けます
        m_displayScrollValue += (m_targetScrollValue - m_displayScrollValue) * 0.15f;

        if (g_pad[0]->IsTrigger(enButtonSelect)&&m_isSelected==false) {
            m_tap = NewGO<SE>(0, "SE");
            m_tap->Init();
            m_tap->Play(false);
			m_isSelected = true;// 二重入力防止
            OnDecide();
        }
    }
}

void SelectMusical::Render(RenderContext& rc)
{
    m_bgSprite.Draw(rc);

    int displayCount = 11;
    int halfCount = displayCount / 2;

    // --- 縦カーブの設定 ---
    float radiusX = 400.0f;  // ①「カーブの深さ」
    float radiusY = 650.0f;  // ②「上下の広がり」
    float centerX = -750.0f; // ③「中心のX座標」
    float centerY = 0.0f;    // ④「中心のY座標」

    int baseIndex = (int)floor(m_displayScrollValue);
    float diff = m_displayScrollValue - (float)baseIndex;

    for (int i = -halfCount; i <= halfCount; i++) {
        int songIndex = (baseIndex + i) % (int)m_songList.size();
        if (songIndex < 0) songIndex += (int)m_songList.size();

        // 角度の計算（縦に並べるため、基準を 0度（右方向）にする）
        // 0.3f を大きくすると曲同士の上下間隔が広がります
        float angle = ((float)-i + diff) * 0.2f;

        // 座標計算：centerX から radiusX 分だけ「右」に突き出す
        float posX = centerX + cosf(angle) * radiusX;
        float posY = centerY + sinf(angle) * radiusY;

        // 基本のスケール計算
        float scaleAmount = cosf(angle); // 0度（中央）で 1.0 になる
        float scale = 0.6f + (scaleAmount * 0.6f);

        // =======================================================
        // ★大修正：選択中の曲を「超滑らかに」突き出させる魔法
        // =======================================================
        // 「i==0」ではなく「中央(angle=0)からの距離」で大きさを計算します。
        // これにより、上下どちらに回しても、真ん中に来る曲がヌルヌルと拡大されます！
        float distanceFromCenter = fabsf(angle);
        if (distanceFromCenter < 0.2f) { // 0.2f は隣の曲との角度差
            // 中央に近づくほど bonus が 0.3 に近づく
            float bonus = 0.3f * (1.0f - (distanceFromCenter / 0.2f));
            scale += bonus;
        }

        m_2Dm_jacketSprite[songIndex].SetPosition(Vector3(posX, posY, 0.0f));
        m_2Dm_jacketSprite[songIndex].SetScale(Vector3(scale, scale, 1.0f));
        m_2Dm_jacketSprite[songIndex].Update();
        m_2Dm_jacketSprite[songIndex].Draw(rc);
    }

    // --- 3. 右側：詳細ボード ---
    m_detailPanel.SetPosition(Vector3(350.0f, 0.0f, 0.0f));
    m_detailPanel.Update();
    m_detailPanel.Draw(rc);

	// 楽曲ジャケット大
    for (int i = 0; i < (int)m_songList.size(); i++) {
        float offset = (i - m_currentIndex) * -200.0f;
        float scale = (i == m_currentIndex) ? 1.0f : 0.0f;

        // リスト用の座標設定
        m_bigJacket[i].SetPosition(Vector3(200.0f, 0.0f , 0.0f));
        m_bigJacket[i].SetScale(Vector3(scale, scale, 1.0f));
        m_bigJacket[i].Update();

        // ★描画実行
        m_bigJacket[i].Draw(rc);
    }

    // --- 4. 曲情報の描画 ---
    const auto& currentSong = m_songList[m_currentIndex];

    // タイトル
    std::wstring wTitleStr = ToWString(currentSong.title);
    m_titleFont.SetText(wTitleStr.c_str());
    m_titleFont.SetPosition(Vector3(80.0f, 320.0f, 0.0f)); // パネルに合わせ調整
	m_titleFont.SetColor(Vector4::Black);
    m_titleFont.SetScale(1.0f);
    m_titleFont.Draw(rc);

    // アーティスト
    std::wstring wArtistStr = ToWString(currentSong.artist);
    m_artistFont.SetText(wArtistStr.c_str());
    m_artistFont.SetPosition(Vector3(450.0f, 20.0f, 0.0f));
    m_artistFont.SetScale(0.8f);
    m_artistFont.Draw(rc);


    // --- 難易度テキスト（タブ）の描画 ---
    const wchar_t* diffNames[] = { L"初級", L"中級", L"上級" };

    for (int i = 0; i < 3; i++) {
        m_difficultyFonts[i].SetText(diffNames[i]);

        // ★選択中ならオレンジ、それ以外は白
        Vector4 textColor = (i == m_difficultyIndex) ? Vector4(1.0f, 0.6f, 0.0f, 1.0f) : Vector4::Black;

        // 横に並べる計算（詳細ボードの座標に合わせて調整してください）
        float posX = 80.0f + (i * 200.0f);
        float posY = 400.0f; // ボードの上部

        m_difficultyFonts[i].SetPosition(Vector3(posX, posY, 0.0f));
        m_difficultyFonts[i].SetColor(textColor);
        m_difficultyFonts[i].SetScale((i == m_difficultyIndex) ? 1.2f : 1.0f); // 選択中だけ少し大きく
        m_difficultyFonts[i].Draw(rc);
    }
	m_selectBagSprite.SetPosition(Vector3(500.0f,-300,0.0f));
	m_selectBagSprite.Update();
	m_selectBagSprite.Draw(rc);

	const wchar_t* selectSpace = L"決定：SPACE";
    m_selectSpace.SetText(selectSpace);
    m_selectSpace.SetPosition(Vector3(470.0f, -340, 0.0f));
    m_selectSpace.SetScale(1.0f);
    m_selectSpace.SetShadowParam(true, 1.0, Vector4::Black);
	m_selectSpace.Draw(rc);

    m_selectMusicalTitle.SetPosition(Vector3(-500, 400, 0));
	m_selectMusicalTitle.Update();
	m_selectMusicalTitle.Draw(rc);

	const wchar_t* selectMusical = L"楽曲選択";
    m_selectMusicalTitleFont.SetText(selectMusical);
    m_selectMusicalTitleFont.SetPosition(Vector3(-900.0f, 500.0f, 0.0f));
	m_selectMusicalTitleFont.SetColor(Vector4::Black);
    m_selectMusicalTitleFont.SetScale(1.0f);
	m_selectMusicalTitleFont.Draw(rc);
}
void SelectMusical::Finalize()
{
}

