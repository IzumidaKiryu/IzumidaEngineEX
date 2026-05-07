#include "stdafx.h"
#include "RhythmGame.h"
#include "ReadJSON.h"
#include "Note.h"
#include "fstream"
#include "SelectMusical.h"
#include "Result.h"
#include "sound/SoundEngine.h"
#include "HitEffect.h"
#include "UIHPGauge.h"
#include "UIVoltageGauge.h"
#include "UISPGauge.h"
#include "SeekBar.h"



#ifndef RANDOM_FLOAT
#define RANDOM_FLOAT(min, max) ((min) + ((float)rand() / RAND_MAX) * ((max) - (min)))
#endif


namespace {
	const Vector3 FARSTNORTPOS_R = Vector3(150.0f, 600.0f,0.0f);
	const Vector3 FARSTNORTPOS_L = Vector3(-150.0f, 600.0f, 0.0f);
	const int MAX_ONE_NOTE_SCORE = 50000;//最大スコア。(絆レベルによる上限解放及びアクセサリー無しの初期の上限を採用中)
	//仮の数値たちはあとでJsonファイルから読み込むようにする。
	const float NOTE_DAMAGEKARI = 752.0f;//ノーツ１個のダメージ量仮。
	const float SP_INCREASEKARI = 200.0f;//SPゲージの増加量仮(200が本家スクスタの基本値)。
	const float HP_MAXKARI = 189000.0f;//HPの最大値。
	const float VOLTAGE_MAXKARI = 7120000;//ボルテージの最大値。
}

RhythmGame::RhythmGame() {
	m_json = NewGO<ReadJSON>(0, "ReadJson");//ReadJSONのインスタンス生成
	
	//srand(time(nullptr));
}

void RhythmGame::DeletePMX() {

}
void RhythmGame::CalcMaxCombo()
{
	if (m_comboCount < 0 || m_comboCount>9999) return;//不正な値は無視。
	if (m_maxCombo < 0 || m_maxCombo>9999)return;
	if (m_comboCount > m_maxCombo) {
		m_maxCombo = m_comboCount;
	}
}

//スコア計算式は（https://www.youtube.com/watch?v=MkJFDHHXTw8）を参考にしました。
void RhythmGame::CalcScore(int judgeType, int staminaType,  bool isAC, bool isSP)
{
	// --- クリティカルのランダム抽選 ---
	int criLevel = 0;
	int r = rand() % 100;
	if (r < 50) criLevel = 1; // 10%で1.5倍、などのシンプルな抽選

	// 1. 今回のノーツを担当するキャラのインデックスを計算 (0, 1, 2, 0, 1, 2...)
	int charaIndex = m_processedNoteCount % 3;
	m_currentAppealingCharaIndex = charaIndex; // ★追加！
	int charaBaseScore = m_charaBaseScores[charaIndex];

	// 1. コンボ倍率 (画像の内容)
	const float combomagnification = [this]() {
		if (this->m_comboCount >= 71) return 1.05f;
		if (this->m_comboCount >= 51) return 1.03f;
		if (this->m_comboCount >= 31) return 1.02f;
		if (this->m_comboCount >= 11) return 1.01f;
		return 1.00f;
		}();

	// 2. 判定倍率 (4段階: 0, 1.0, 1.1, 1.2)PEFECT->1.2,GREAT->1.1,GOOD->1.0,MISS->0.0
	static const float judgeTable[] = { 1.2f, 1.1f, 1.0f, 0.0f };
	const float judgementmagnification = judgeTable[std::clamp(judgeType, 0, 3)];

	// 3. スタミナ倍率 (3段階: 1.0, 0.8, 0.6)
	static const float staminaTable[] = { 1.0f, 0.8f, 0.6f };
	const float staminamagnification = staminaTable[std::clamp(staminaType, 0, 2)];

	// 4. クリティカル倍率 (最大5段階まで対応可能)
	static const float criticalTable[] = { 1.0f, 1.5f, 2.0f, 2.5f, 3.0f };
	const float criticalmagnification = criticalTable[std::clamp(criLevel, 0, 4)];

	// 5. その他 (AC, SP)
	const float ACmagnification = isAC ? 1.1f : 1.0f;
	const float SPmagnification = isSP ? 1.1f : 1.0f;

	// --- 最終計算 ---
	// baseScore * 全ての倍率
	float totalMag = combomagnification * judgementmagnification * staminamagnification * criticalmagnification * ACmagnification * SPmagnification;

	m_finalScore = static_cast<int>(charaBaseScore * totalMag);

	if(m_finalScore> MAX_ONE_NOTE_SCORE){
		m_finalScore = MAX_ONE_NOTE_SCORE;//上限到達。
	}
	m_totalScore += m_finalScore;

	//次のノーツのためにカウンタを増やす
	m_processedNoteCount++;
}

void RhythmGame::AddSPVoltage()
{
	m_SPVoltage = 0;
	for(int i=0;i<3;i++){
		m_SPVoltage += m_charaBaseScores[i];
	}
	m_voltageGauge->AddVoltage(m_SPVoltage);
	m_totalScore += m_SPVoltage;
	
}

void RhythmGame::SPModeUpdate(bool m_isActive)
{
	if (!m_isActive) {
		m_spEffectTimer = 0.0f;
		m_spPhase = 0;
		return;
	}

	

	m_spEffectTimer += g_gameTime->GetFrameDeltaTime();

	// --- ホワイトアウト演出ロジック ---
	if (m_spPhase == 0) {
		// 0.2秒で急拡大
		float t = fminf(m_spEffectTimer / 0.2f, 1.0f);

		// 0倍から30倍（画面を完全にはみ出すサイズ）へ
		// 二乗(t*t)を使うことで「加速しながら広がる」感じになります
		float scale = (t * t) * 30.0f;
		m_whiteOut.SetScale(Vector3(scale, scale, 0.0f));
		m_whiteOut.SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f });

		if (t >= 1.0f) {
			m_spPhase = 1; // 画面が真っ白になったのでフェーズ移行
			// ここでSEを鳴らすと気持ちいい！
			// PlaySE(); 
		}
	}
	else if (m_spPhase == 1) {
		// 0.2秒後から、さらに0.3秒かけて白を消す
		float t = fminf((m_spEffectTimer - 0.2f) / 0.3f, 1.0f);

		// 透明度を 1.0 -> 0.0 へ
		m_whiteOut.SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f - t });

		if (t >= 1.0f) {
			m_spPhase = 2; // 演出終了
		}
	}

	float time = g_gameTime->GetTotalTime();

	float deltaTime = g_gameTime->GetFrameDeltaTime();

	// ★追加: 全パーティクルを動かす
	for (int i = 0; i < PARTICLE_COUNT; ++i)
	{
		// 1. 移動させる
		Vector3 pos = m_particles[i].sprite.GetPosition();
		// ★修正: 「ゆらゆら」させる魔法の計算 (Sin波)
				// 時間経過で左右(-1.0 〜 +1.0)に行ったり来たりさせます
				// "i" を足すことで、個体ごとに揺れるタイミングをずらしています
		pos.x += sin(time * 2.0f + i) * 1.5f;

		// 上昇（または下降）
		pos.y += m_particles[i].velocity.y * deltaTime;

		// 2. 画面外（上）に出たかチェック
		// (Y座標 600.0f くらいを超えたら画面外とみなす)
		if (pos.y > 600.0f)
		{
			// 下から再スタート！
			pos.y = -600.0f;
			pos.x = RANDOM_FLOAT(-960.0f, 960.0f); // X位置は再抽選

			// ついでに速度も変えると自然に見えます
			m_particles[i].velocity.y = RANDOM_FLOAT(30.0f, 80.0f);
		}

		// 3. 位置を反映
		m_particles[i].sprite.SetPosition(pos);


		// 忘れずにUpdate
		m_particles[i].sprite.Update();
	}

	// SP有効時間の更新
	m_isSPACtiveTime -= g_gameTime->GetFrameDeltaTime();
	if (m_isSPACtiveTime <= 0.0f) {
		m_isSPActive = false;
		m_isSPACtiveTime = 3.0f;
	}

	m_whiteOut.Update();
}


RhythmGame::~RhythmGame() {
	// 生成したNoteオブジェクトを削除
	for (auto* note : m_notes) {
		delete note;
	}
	m_notes.clear();
	DeleteGO(m_perfectSound);
	DeleteGO(m_gameMusic);
	DeleteGO(m_hpGauge);
	DeleteGO(m_voltageGauge);
	DeleteGO(m_spGauge);
	DeleteGO(m_seekBer);


	g_renderingEngine->RemovePMXObject(&m_pmxRender); // モデルの登録解除
	g_renderingEngine->RemovePMXObject(&m_stageRender); // ステージモデルの登録解除
	g_renderingEngine->RemovePMXObject(&m_groundRender); // 地面モデルの登録解除
	
}

bool RhythmGame::Start() {
		return true;
}

void RhythmGame::Init(std::string songName) {
	
	m_songName = songName;

	// サウンドバンクの登録（内部で非同期ロードしてくれるのでこのままでOK）
	g_soundEngine->GetWaveFileBank().Release();
	g_soundEngine->ResistWaveFileBank(0, m_chart.songName.c_str());
	g_soundEngine->ResistWaveFileBank(1, "Assets/SE/shyan.wav");

	g_soundEngine->ResistWaveFileBank(6, "Assets/SE/SPEffectVoice.wav");

	//UIスpライトの初期化。
	m_hpGauge = NewGO<UIHPGauge>(0, "hpGauge");
	m_hpGauge->Init();

	m_voltageGauge = NewGO<UIVoltageGauge>(0, "voltageGauge");
	m_voltageGauge->Init();

	m_spGauge = NewGO<UISPGauge>(0, "spGauge");
	m_spGauge->Init();

	m_seekBer = NewGO<SeekBar>(0, "seekBar");
	// ---------------------------------------------------
	// ★1. UI背景プレート（半透明の黒帯）を作る
	// ---------------------------------------------------
	// 白い画像を読み込む
	m_uiBackPlate.Init("Assets/sprite/white.DDS", 100, 100);
	m_whiteOut.Init("Assets/sprite/white.DDS", 1920, 1080);


	for (int i = 0; i < PARTICLE_COUNT; ++i)
	{
		// 画像読み込み
		// ※ 加算合成（光る表現）ができるなら SetBlendMode(Add) などしたいですが、
		//   まずは通常のスプライトとして読み込みます。
		m_particles[i].sprite.Init("Assets/sprite/WaterDrop.DDS", 120, 60,AlphaBlendMode_Add);

		// 初期位置をランダムに決める
		// 画面全体に散らす (X: -960〜960, Y: -540〜540 くらいと仮定)
		float x = RANDOM_FLOAT(-960.0f, 960.0f);
		float y = RANDOM_FLOAT(-540.0f, 540.0f);
		m_particles[i].sprite.SetPosition(Vector3(x, y, 0.0f));

		// サイズもランダム（大小をつけると奥行き感が出ます）
		float scale = RANDOM_FLOAT(0.2f, 0.8f);
		m_particles[i].sprite.SetScale(Vector3(scale, scale, 1.0f));

		// 色（透明度）もランダム
		float alpha = RANDOM_FLOAT(0.3f, 0.8f);
		m_particles[i].sprite.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));

		// 速さ（真上〜少し斜め）
		// Yはプラス方向（上）へ
		m_particles[i].velocity = Vector3(RANDOM_FLOAT(-20.0f, 20.0f), RANDOM_FLOAT(30.0f, 80.0f), 0.0f);


	}

	// 色を「黒」で「半透明(0.5)」にする
	m_uiBackPlate.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 0.3f));

	// 位置とサイズ調整（画面右側を覆うように）
	// ※座標系によりますが、例えば画面右半分に置くなら
	m_uiBackPlate.SetPosition(Vector3(390.0f, -380.0f, 0.0f));
	m_uiBackPlate.SetScale(Vector3(3.3f, 0.4f, 1.0f)); // 横に引き伸ばす！

	// 2. ★重い「モデル読み込み」を別スレッドで開始！
	m_isDiskLoadFinished = false;
	m_isGPUInitFinished = false;
	m_isModelLoading = true; // 分割ロード用フラグ

	m_loadingThread = std::thread([this]() {
		// --- ここは別世界（裏スレッド） ---
		// メインスレッドを止めずに、HDDから重いデータを読み込む

		// キャラ読み込み -> 一時変数へ
		m_pmxLoader.LoadFromFile("Assets/MMD/YukiMiku/YukiMiku.pmx", m_tempModelChar);
		//m_pmxLoader.LoadFromFile("Assets/MMD/Nozomiver.pmx", m_tempModelChar);
		// ステージ読み込み -> 一時変数へ
		//m_stageLoader.LoadFromFile("Assets/MMD/Stage/LiveStageMain.pmx", m_tempModelStage);
		m_stageLoader.LoadFromFile("Assets/MMD/Stage/LLOPVersion2/LLOPVersion2.pmx", m_tempModelStage);//重いやつ！

		m_groundLoader.LoadFromFile("Assets/MMD/Stage/Ground.pmx", m_tempModelGround);

		// VMD読み込み (これもファイルアクセスなのでここでやる)
		m_vmdLoader.Load("Assets/MMD/motion/Rabbit_Hole/Rabbit_Hole_Light.vmd");
		//m_vmdLoader.Load("Assets/MMD/motion/odds_ends/odds_ends_motion.vmd");
		VMDLoader cameraVMD;
		if (cameraVMD.Load("Assets/MMD/motion/Rabbit_Hole/Rabbit_Hole_camera.vmd")) {
			m_vmdLoader.Merge(cameraVMD);
		}

		m_stageVmdLoader.Load("Assets/MMD/Stage/LLOPVersion2/CircleMotion.vmd");

		

		// ★追加：譜面の読み込み（JSON）とノーツ生成も裏でやらせる！
		m_chart = m_json->LoadChart(m_songName);
		for (auto& noteData : m_chart.notes) {
			Note* note = new Note(noteData);
			note->SetOffset(m_chart.offset);
			m_notes.push_back(note);
		}

		// ★追加：BGMとSEのファイル読み込みも裏でやらせる！
		g_soundEngine->GetWaveFileBank().Release();
		g_soundEngine->ResistWaveFileBank(0, m_chart.songName.c_str());
		m_gameMusic = NewGO<SoundSource>(0, "gameMusic");
		m_gameMusic->Init(0);
		g_soundEngine->ResistWaveFileBank(1, "Assets/SE/shyan.wav");
		m_perfectSound = NewGO<SoundSource>(1, "perfectSound");
		g_soundEngine->ResistWaveFileBank(6, "Assets/SE/SPEffectVoice.wav");
		m_SPSound = NewGO<SoundSource>(6, "SPSE");
		// 完了フラグを立てる
		m_isDiskLoadFinished = true;
		});

	// Initは一瞬で終了！すぐにUpdateが呼ばれ始める
}

void RhythmGame::Update() {

	// ★非同期ロード制御
	if (!m_isGPUInitFinished) {

		// フェーズ1: ディスク読み込み待ち
		if (!m_isDiskLoadFinished) {
			// スレッドが頑張って読み込んでいる間。
			// ここで return することで、ゲームは始まらないが、
			// Loading画面のサークルは回り続ける！
			return;
		}

		// フェーズ2: ディスク読み込み完了！ -> スレッド合流 & GPU初期化開始
		if (m_loadingThread.joinable()) {
			m_loadingThread.join(); // スレッド終了
		}
		// フェーズ2-B: GPU初期化の分割実行（ROAD_END になるまで毎フレーム実行する）
		if (m_currentRoadType != ROAD_END) {
			// mainRT を switch の前で初期化しておく（case 間のジャンプで初期化をバイパスする問題を回避）
			auto& mainRT = g_renderingEngine->GetMainRenderTarget();

			switch (m_currentRoadType)
			{
			case ROAD_DATA:
				// 読み込んだデータを本番の変数に移す（ムーブすると速い）
				m_model = std::move(m_tempModelChar);
				m_stageModel = std::move(m_tempModelStage);
				m_groundModel = std::move(m_tempModelGround);
				m_currentRoadType = ROAD_CHARA;
				return; // 次のフレームでGPU初期化に入る

			case ROAD_CHARA:
				// GPUリソース作成 (頂点バッファなど)
				// ※ここは少し止まる可能性があります(BuildBuffers)が、LoadFromFileよりはマシです
				m_pmxRender.Init(m_model, mainRT.GetColorBufferFormat(), mainRT.GetDepthBufferFormat());
				g_renderingEngine->AddPMXObject(&m_pmxRender);
				m_pmxRender.SetMotionBlurEnable(false);
				m_pmxRender.AttachVMD(&m_vmdLoader);
				m_currentRoadType = ROAD_STAGE;
				return; // 次のフレームでステージロードに入る

			case ROAD_STAGE:
				m_stageRender.Init(m_stageModel, mainRT.GetColorBufferFormat(), mainRT.GetDepthBufferFormat());
				g_renderingEngine->AddPMXObject(&m_stageRender);
				m_stageRender.SetMotionBlurEnable(false);
				m_stageRender.AttachVMD(&m_stageVmdLoader);
				m_currentRoadType = ROAD_GROUND;
				return; // 次のフレームで地面ロードに入る

			case ROAD_GROUND:
				m_groundRender.Init(m_groundModel, mainRT.GetColorBufferFormat(), mainRT.GetDepthBufferFormat());
				g_renderingEngine->AddPMXObject(&m_groundRender);
				m_groundRender.SetMotionBlurEnable(false);
				m_currentRoadType = ROAD_UIFONT;
				return; // 次のフレームでUI初期化に入る

			case ROAD_UIFONT:
			{
				m_judgmentiCrcularLeft.Init("Assets/sprite/parple.DDS", 60.0f, 60.0f);
				m_judgmentiCrcularRight.Init("Assets/sprite/parple.DDS", 60.0f, 60.0f);
				m_judgmentiCrcularLeft.SetPosition(Vector3(-150.0f, -150.0f, 0.0f));
				m_judgmentiCrcularRight.SetPosition(Vector3(150.0f, -150.0f, 0.0f));
				m_judgmentiCrcularLeft.Update();
				m_judgmentiCrcularRight.Update();

				// 判定結果表示用の初期化
				m_currentJudgment = "";
				m_judgmentDisplayTime = 0.0f;
				m_showJudgment = false;
				m_perfectText.Init("Assets/sprite/WONDERFUL.DDS", 500.0f, 180.0f);
				m_greatText.Init("Assets/sprite/Great.DDS", 350.0f, 180.0f);
				m_goodText.Init("Assets/sprite/Nice.DDS", 300.0f, 180.0f);
				m_missText.Init("Assets/sprite/Bad.DDS", 400.0f, 180.0f);
				m_perfectText.SetPosition({ 0.0f, 0.0f, 0.0f });
				m_greatText.SetPosition({ 0.0f, 0.0f, 0.0f });
				m_goodText.SetPosition({ 0.0f, 0.0f, 0.0f });
				m_missText.SetPosition({ 0.0f, 0.0f, 0.0f });

				m_SPActiveEffect.Init("Assets/sprite/SPSprite.DDS", 300.0f, 60.0f);
				m_SPActiveEffect.SetPosition({ 0.0f, -170.0f, 0.0f });

				// ベースとなる座標（スコア表示位置の少し上）
				Vector3 baseUIStartPos = { 270.0f, -300.0f, 0.0f };

				for (int i = 0; i < 3; i++) {
					float xOffset = i * 140.0f; // アイコン同士の間隔

					// 1. 下の色板（作戦の色）
					m_strategyPlate[i].Init("Assets/sprite/white.DDS", 130, 70);
					// 最初は青色（青作戦）に設定
					m_strategyPlate[i].SetMulColor({ 0.0f, 0.4f, 1.0f, 1.0f });
					m_strategyPlate[i].SetPosition({ baseUIStartPos.x + xOffset, baseUIStartPos.y, 0.0f });

					// 2. キャラアイコン
					m_charaIcon[i].Init(charPaths[m_currentStrategy][i], 120, 60);
					m_charaIcon[i].SetPosition({ baseUIStartPos.x + xOffset, baseUIStartPos.y, 0.0f });

					m_appealCharaIcon[i].Init(charPaths[m_currentStrategy][i], 60, 40);
					m_appealCharaIcon[i].SetPosition(Vector3(-70.0f, -100.0f, 0.0f));

				}
				m_spEfeectCharaIcon.Init("Assets/sprite/sprite/SPFreamOn.DDS", 1920, 1080);
				m_spEfeectCharaIcon.SetPosition(Vector3(100.0f, 0.0f, 0.0f));
				m_spEfeectCharaIcon.SetScale(Vector3(1.3f, 1.3f, 0.0f));
				m_spEfeectCharaIcon.Update();

				m_changeStrategyArrow[0].Init("Assets/sprite/ChangeStratagy.DDS", 273.0f, 335.0f);
				m_changeStrategyArrow[0].SetPosition(Vector3(-700.0f, 0.0f, 0.0f));
				Quaternion rot;
				rot.SetRotationDeg(Vector3::AxisZ, 180.0f);
				m_changeStrategyArrow[0].SetRotation(rot);
				m_changeStrategyArrow[0].SetScale(Vector3(0.6f, 0.6f, 1.0f));
				m_arrowBasePos[0] = m_changeStrategyArrow[0].GetPosition();
				m_changeStrategyArrow[0].Update();

				m_changeStrategyArrow[1].Init("Assets/sprite/ChangeStratagy.DDS", 273.0f, 335.0f);
				m_changeStrategyArrow[1].SetPosition(Vector3(700.0f, 0.0f, 0.0f));
				m_changeStrategyArrow[1].SetScale(Vector3(0.6f, 0.6f, 1.0f));
				m_arrowBasePos[1] = m_changeStrategyArrow[1].GetPosition();
				m_changeStrategyArrow[1].Update();

				m_hpGauge->SetMaxHP(HP_MAXKARI);
				m_voltageGauge->SetMaxVoltage(VOLTAGE_MAXKARI);//仮の最大値。

		
				m_currentRoadType = ROAD_JSON;

				return; // 次のフレームで譜面読み込みに入る
			}
			case ROAD_JSON:
			{
				//// ログファイルを開く
				//std::ofstream logFile("debug_log.txt");
				//logFile << "=== リズムゲーム初期化開始 ===" << std::endl;

				////GPT
				//m_chart = m_json->LoadChart(m_songName);

				//// デバッグ用：譜面データの確認
				//logFile << "譜面読み込み完了: " << m_chart.songName << ", BPM=" << m_chart.bpm << ", Offset=" << m_chart.offset << std::endl;
				//logFile << "ノーツ数: " << m_chart.notes.size() << std::endl;

				////ノーツ生成。
				//for (auto& noteData : m_chart.notes) {
				//	// NewGOを使わずに、直接NoteDataを渡して生成
				//	Note* note = new Note(noteData);

				//	// オフセットを設定
				//	note->SetOffset(m_chart.offset);

				//	// === リストに追加 ===
				//	m_notes.push_back(note);
				//}

				//logFile << "生成されたノーツ数: " << m_notes.size() << std::endl;
				//logFile << "=== 初期化完了 ===" << std::endl;
				//logFile.close();

				//// BGM初期化
			
				m_currentRoadType = ROAD_END;
				return; // 次のフレームでロード完了処理
			}
			case ROAD_END:
				
				break;
			}
		}

		// フェーズ3: テクスチャ分割ロード (前回実装したもの)
		bool charBusy = m_pmxRender.UpdateLoader();
		bool stageBusy = m_stageRender.UpdateLoader();
		bool groundBusy = m_groundRender.UpdateLoader();

		if (charBusy || stageBusy) {
			return; // まだテクスチャ作ってる途中
		}

		// 全部終わった！
		m_isGPUInitFinished = true;

		// ★★★ ここに追加！ (ロード完了後の確定設定) ★★★
		// ステージと地面のブラーを確実にOFFにする
		m_stageRender.SetMotionBlurEnable(false);
		m_groundRender.SetMotionBlurEnable(false);

		//全部終わったらSEEKバーの初期化。
		m_seekBer->Init();

		// 音楽スタート
		m_gameMusic->Play(false);
		m_musicStartTime = 0.0f;

		return;
	}

	// ★作戦切り替え入力の監視
	bool isChanged = false;
	if (g_pad[0]->IsTrigger(enButtonLeft)&&m_changeOKNoteCount>=5) {
		m_currentStrategy = (m_currentStrategy + 2) % 3; // 左へループ
		isChanged = true;
		m_changeOKNoteCount = 0;
	}
	else if (g_pad[0]->IsTrigger(enButtonRight) && m_changeOKNoteCount >= 5) {
		m_currentStrategy = (m_currentStrategy + 1) % 3; // 右へループ
		isChanged = true; 
		m_changeOKNoteCount = 0;
	}

	// ★切り替わったらUIと性能を更新
	if (isChanged) {
		for (int i = 0; i < 3; i++) {
			// 背景板の色を変える
			m_strategyPlate[i].SetMulColor(m_strategyColors[m_currentStrategy]);

			// アイコンのテクスチャを貼り替える
			// ※SpriteRenderにテクスチャ変更機能がない場合はInitを再度呼ぶか、
			// 　あらかじめ全9枚分InitしておいてDrawを分ける必要があります。
			m_charaIcon[i].Init(charPaths[m_currentStrategy][i], 120, 60);
			m_appealCharaIcon[i].Init(charPaths[m_currentStrategy][i], 60, 40);
		}
	}


	if(m_hpGauge->IsGameOver()==true){//ここ中身変えんといかんな。
		//ゲームオーバー処理。
		m_result = NewGO<Result>(1,"result");
		m_result->Init(m_perfectCount, m_greatCount, m_goodCount, m_missCount,m_maxCombo,m_rank, m_totalScore);
		m_gameMusic->Release();
		this->Deactivate();//曲終わったあとの遷移の場合は自分を非アクティブにする。
		// ★追加: カメラのVMD更新を止める！
		m_pmxRender.SetEnableCameraVMD(false);
		// 背景を暗く(0.5倍)、少しボカす(2.0)
		m_stageRender.SetFilter(0.4f, 0.0f);
		}

	if (m_gameMusic->IsPlaying() == false) {//音楽が終了したら結果画面へ。
		m_result = NewGO<Result>(1,"result");
		m_result->Init(m_perfectCount, m_greatCount, m_goodCount, m_missCount,m_maxCombo,m_rank, m_totalScore);
		m_gameMusic->Release();
		this->Deactivate();//曲終わったあとの遷移の場合は自分を非アクティブにする。
		// ★追加: カメラのVMD更新を止める！
	// これでカメラの制御権が VMD から プログラム(Resultクラス) に移ります
		m_pmxRender.SetEnableCameraVMD(false);
		// 背景を暗く(0.5倍)、少しボカす(2.0)
		m_stageRender.SetFilter(0.4f, 0.0f);
		//g_renderingEngine->RemovePMXObject(&m_pmxRender); // モデルの登録解除
		//g_renderingEngine->RemovePMXObject(&m_stageRender); // ステージモデルの登録解除
		return;
	}
	m_currentTime += g_gameTime->GetFrameDeltaTime();
	
	// 音楽の経過時間を計算（音楽開始からの経過時間）
	// SoundSourceのGetPlayTime()を使用して正確な音楽再生時間を取得
	float musicElapsedTime = m_gameMusic->GetPlayTime();
	
	// 判定円の更新
	m_judgmentiCrcularLeft.Update();
	m_judgmentiCrcularRight.Update();
	
	// 判定処理
	Judgment();
	SPModeUpdate(m_isSPActive);//SP発動ごかどうかの更新。
	
	// 判定結果表示の更新
	if (m_showJudgment) {
		//WhichAndViewJudge(m_currentJudgment,m_judgmentDisplayTime);
		// --- ★アニメーション計算ここから★ ---

	// 経過時間 t (開始時 0.0 → 終了時 1.0 になるように変換)
	// m_judgmentDisplayTime は 0.5f から 0.0f へ減っていくので、
	// (0.5 - 現在値) / 0.5 で、0.0～1.0の進行度を作ります。
		float t = (0.5f - m_judgmentDisplayTime) / 0.5f;

		// 1. スケールのアニメーション (ボヨヨン表現)
		float scale = 1.0f;
		if (t < 0.2f) {
			// 最初の0.1秒(t=0.2)で、0.5倍から1.2倍まで急拡大！
			// (t * 5.0f) は 0.0～1.0 になる
			scale = 0.5f + (t * 5.0f) * 0.7f; // 0.5 + 0.7 = 1.2倍まで
		}
		else {
			// その後は、1.2倍から1.0倍へゆっくり戻る
			// (t - 0.2f) / 0.8f は、残りの時間で 0.0～1.0 になる
			float t2 = (t - 0.2f) / 0.8f;
			scale = 1.2f - (t2 * 0.2f); // 1.2 - 0.2 = 1.0倍まで
		}

		// 2. 透明度のアニメーション (フェードアウト)
		float alpha = 1.0f;
		if (t > 0.7f) {
			// 最後の0.15秒(t=0.7以降)で、1.0から0.0へフェードアウト
			float t3 = (t - 0.7f) / 0.3f;
			alpha = 1.0f - t3;
		}

		// --- ★計算した値をスプライトに適用★ ---

		// 現在表示すべき判定のスプライトを特定
		SpriteRender* targetSprite = nullptr;
		switch (m_currentJudge) {
		case PERFECT: targetSprite = &m_perfectText; break;
		case GREAT:   targetSprite = &m_greatText;   break;
		case GOOD:    targetSprite = &m_goodText;    break;
		case MISS:    targetSprite = &m_missText;    break;
		}

		// 適用！
		if (targetSprite) {
			targetSprite->SetScale(Vector3(scale, scale, 1.0f));
			targetSprite->SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
			// UpdateはRenderの直前で呼ばれるので、ここでは呼ばなくてOK
			// (もし動かなかったらここに targetSprite->Update(); を追加)
		}

		// --- ★アニメーション計算ここまで★
		m_judgmentDisplayTime -= g_gameTime->GetFrameDeltaTime();

		if (m_judgmentDisplayTime < 0.0f) { 
			
			m_judgmentDisplayTime = 0.0f;
			m_currentJudge = NONE;
			m_showJudgment = false;
		}
	}
	
	// デバッグ用：現在時刻の確認（1秒に1回だけ表示）
	static float lastDebugTime = 0.0f;
	if (m_currentTime - lastDebugTime >= 1.0f) {
		printf("現在時刻: %.1f秒, 音楽経過時間: %.1f秒, アクティブなノーツ数: %zu\n", 
			m_currentTime, musicElapsedTime, m_notes.size());
		lastDebugTime = m_currentTime;
	}

	for(auto& note : m_notes) {
		note->Update(musicElapsedTime); // 音楽の経過時間を渡す
		
		// デバッグ用：各ノーツの状態を監視
		static int updateCount = 0;
		if (updateCount < 100) { // 最初の100回だけ表示
			printf("ノーツ更新: アドレス=%p, time=%.1f, lane=%d, isActive=%s\n", 
				(void*)note, note->GetTime(), note->GetLane(), 
				note->IsActive() ? "true" : "false");
			updateCount++;
		}
	}

	CalcMaxCombo();

	// ★コンボが増えた瞬間にアニメーションを開始
	if (m_comboCount > m_lastComboCount) {
		m_comboAnimTime = 0.1f; // 0.3秒かけてアニメーションさせる
	}
	m_lastComboCount = m_comboCount;

	// タイマーを減らす
	if (m_comboAnimTime > 0.0f) {
		m_comboAnimTime -= g_gameTime->GetFrameDeltaTime();
	}

	// 表示スコアを実際のスコアに近づける
	if (m_displayScore < m_totalScore) {
		// 1フレームで増える量（差が大きいほど速く、最後はゆっくり）
		int add = (m_totalScore - m_displayScore) / 8 + 100;
		m_displayScore += add;

		// 追い越さないようにストッパー
		if (m_displayScore > m_totalScore) m_displayScore = m_totalScore;
	}

	//非アクティブなノーツを削除する。
	m_notes.erase(
		std::remove_if(m_notes.begin(), m_notes.end(), 
			[](const Note* n) { return !n->IsActive(); }), m_notes.end());

	//一旦ループさせるために楽曲選択に戻れる機能を実装。
	if (g_pad[0]->IsTrigger(enButtonSelect)) {
		m_selectMusical = NewGO<SelectMusical>(0,"music");//MusicalSelectのインスタンス生成
		m_selectMusical->Init();
	
		m_gameMusic->Release();
		
		g_renderingEngine->RemovePMXObject(&m_pmxRender); // モデルの登録解除
		g_renderingEngine->RemovePMXObject(&m_stageRender); // ステージモデルの登録解除
		DeleteGO(this);//途中でループ抜ける場合は全削除。
	}

	m_uiBackPlate.Update();
	m_hpGauge->Update(g_gameTime->GetFrameDeltaTime());
	m_voltageGauge->Update(g_gameTime->GetFrameDeltaTime());
	m_spGauge->Update(g_gameTime->GetFrameDeltaTime());
	m_seekBer->Update();

	for (int i = 0; i < 3; i++) {
		m_strategyPlate[i].Update();
		m_charaIcon[i].Update();
		m_appealCharaIcon[i].Update();
	}


	m_SPActiveEffect.Update();

	float progress = m_changeOKNoteCount / 5.0f;//5回ノーツを処理させたら作戦変更能にする。
	progress = std::clamp(progress, 0.1f, 1.0f);
	progress += 0.1f;//最低でも20％は表示させる。
	// 青作戦（STRATEGY_BLUE）の時の色分け設定
	if (m_currentStrategy == EnStrategy::STRATEGY_BRUE) { // 定数名はヘッダーの定義に合わせてください

		// 左側の矢印を「緑」にする
		// Vector4(R, G, B, A) -> 緑は G を 1.0 にする
		m_changeStrategyArrow[0].SetMulColor(Vector4(0.2f, 1.0f, 0.2f, progress));

		// 右側の矢印を「赤」にする
		// Vector4(R, G, B, A) -> 赤は R を 1.0 にする
		m_changeStrategyArrow[1].SetMulColor(Vector4(1.0f, 0.2f, 0.2f, progress));

	}
	else if (m_currentStrategy == EnStrategy::STRATEGY_RED) {
		// 赤作戦の時の色設定が必要ならここに記述
		// 例：左を青、右を緑にするなど
		m_changeStrategyArrow[0].SetMulColor(Vector4(0.0f, 0.4f, 1.0f, progress)); // 青
		m_changeStrategyArrow[1].SetMulColor(Vector4(0.2f, 1.0f, 0.2f, progress)); // 緑
	}
	else if (m_currentStrategy == EnStrategy::STRATEGY_GREEN) {
		m_changeStrategyArrow[0].SetMulColor(Vector4(1.0f, 0.2f, 0.2f, progress)); //赤
		m_changeStrategyArrow[1].SetMulColor(Vector4(0.0f, 0.4f, 1.0f, progress)); //青
	}
	// 1. 全体の経過時間を取得
	float time = g_gameTime->GetTotalTime();

	// 2. 「ゆらゆら」の計算 (Sin波)
	// 3.0f はスピード（速さ）、10.0f は動く幅（ピクセル）です。お好みで調整してください。
	float waveX = sinf(time * 3.0f) * 10.0f;


	// 4. 座標の反映 (基本位置 m_arrowBasePos からずらす)
	// 左矢印はマイナス方向へ、右矢印はプラス方向へ
	m_changeStrategyArrow[0].SetPosition(m_arrowBasePos[0] +Vector3(waveX,0.0f,0.0f));
	m_changeStrategyArrow[1].SetPosition(m_arrowBasePos[1] + Vector3(-waveX, 0.0f, 0.0f));
	// 設定を反映させるためにUpdateを呼ぶ
	m_changeStrategyArrow[0].Update();
	m_changeStrategyArrow[1].Update();
}

void RhythmGame::Render(RenderContext& rc) {

	// ★追加: ロードが終わるまでは何も描画しない！
	if (!m_isGPUInitFinished) {
		return;
	}


	if (m_isSPActive == true) {
		m_spEfeectCharaIcon.Draw(rc);
		//m_spFreame.Draw(rc);
		wchar_t spVol[256];
		swprintf_s(spVol ,256, L"%6d", m_SPVoltage);
		m_spVoltageFont.SetText(spVol);
		m_spVoltageFont.SetPosition(Vector3(-100.0f, 300.0f, 0.0f));
		m_spVoltageFont.SetScale(5.0f);
		m_spVoltageFont.SetShadowParam(true, 5.0f, Vector4(0.0f, 0.3f, 1.0f, 1.0f));
		m_spVoltageFont.Draw(rc);
		// ★追加: パーティクル描画
		for (int i = 0; i < PARTICLE_COUNT; ++i)
		{
			m_particles[i].sprite.Draw(rc);
		}
	}
	// --- 3. ホワイトアウト用の白スプライト 視認性のため最背面 ---
// フェーズ1（拡大）とフェーズ2（消え中）の間だけ描画
	if (m_isSPActive && m_spPhase < 2) {
		m_whiteOut.Draw(rc);
	}
	// 1. コンボ数に応じた「ベースの大きさ」を段階的に設定
	float baseScale = 1.0f;

	if (m_comboCount >= 10) {
		baseScale = 1.5f;        // 10コンボ以降：1.5倍
	}
	else if (m_comboCount >= 5) {
		baseScale = 1.25f;       // 5～9コンボ：少し大きめ（1.25倍）
	}
	else {
		baseScale = 1.0f;        // 1～4コンボ：等倍
	}

	// 2. コンボが増えた瞬間の「跳ねるアニメーション」 (0.1秒)
	float animOffset = 0.0f;
	if (m_comboAnimTime > 0.0f) {
		float t = m_comboAnimTime / 0.1f;
		// 跳ねる演出（サイン波の半分）
		animOffset = sinf(t * 3.1415f) * 0.2f;
	}

	// 3. 最終的なスケール（ベース + アニメーション）
	float finalScale = baseScale + animOffset;

	wchar_t combo[256];
	swprintf_s(combo, 256,L"%3d\nCOMBO", m_comboCount);
	m_comboFont.SetText(combo);
	m_comboFont.SetPosition(Vector3(420, 420,0.0));
	// ★計算したスケールを適用
	m_comboFont.SetScale(finalScale);

	m_comboFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	m_comboFont.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_comboFont.Draw(rc);
	m_judgmentiCrcularLeft.Draw(rc);
	m_judgmentiCrcularRight.Draw(rc);

	wchar_t score[256];
	swprintf_s(score, 256, L"%d", m_finalScore);
	m_getScoreFont.SetText(score);
	m_getScoreFont.SetPosition(Vector3(-30.0, -100, 0.0));
	m_getScoreFont.SetScale(1.0f);
	m_getScoreFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
	m_getScoreFont.SetShadowParam(true, 2.0f, Vector4(0.0f, 1.0f, 0.0f, 1.0f));
	
	// ノーツの描画
	for (auto& note : m_notes) {
		if (note->IsLongNote()) {
			// ロングノーツの場合は専用の描画メソッドを使用
			note->RenderLongNote(rc);
		} else {
			// 通常ノーツの場合は通常の描画メソッドを使用
			note->Render(rc);
		}
	}
	
	// 判定結果の表示
	switch (m_currentJudge)
	{
	case PERFECT:
		m_perfectText.Draw(rc);
		m_getScoreFont.Draw(rc);
		m_appealCharaIcon[m_currentAppealingCharaIndex].Draw(rc);//アイコン表示。
		break;
	case GREAT:
		m_greatText.Draw(rc);
		m_getScoreFont.Draw(rc);
		m_appealCharaIcon[m_currentAppealingCharaIndex].Draw(rc);//アイコン表示。
		break;
	case GOOD:
		m_goodText.Draw(rc);
		m_getScoreFont.Draw(rc);
		m_appealCharaIcon[m_currentAppealingCharaIndex].Draw(rc);//アイコン表示。
		break;
	case MISS:
		m_missText.Draw(rc);
		//m_appealCharaIcon[m_currentAppealingCharaIndex].Draw(rc);//アイコン表示。
		break;
	case NONE:
		break;
	default:
		break;
	}

	// UI背景プレートの描画
	m_uiBackPlate.Draw(rc);
	

	//DECKMEMBER
	wchar_t DeckMemberStr[256];
	swprintf_s(DeckMemberStr, 256, L"DECK MEMBER---------------------------------");
	m_deckmemberFont.SetText(DeckMemberStr);
	m_deckmemberFont.SetPosition(Vector3(250.0f, -410.0f, 0.0f));
	m_deckmemberFont.SetScale(0.5f); // 目標スコア部分は少し小さめ
	m_deckmemberFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.5f)); // 白
	m_deckmemberFont.Draw(rc);

	//// スコア表示
	wchar_t scoreStr[512];
	// %09d で「9桁・0埋め」になります
	swprintf_s(scoreStr, 512, L"%09d / %09d", m_displayScore, m_targetScore);

	m_totalScoreFont.SetText(scoreStr);
	// 画面右下の位置（解像度に合わせて調整してください）
	m_totalScoreFont.SetPosition(Vector3(280.0f, -440.0f, 0.0f));
	m_totalScoreFont.SetScale(0.8); // 目標スコア部分は少し小さめ
	m_totalScoreFont.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f)); // 白
	m_totalScoreFont.SetShadowParam(true, 0.5f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_totalScoreFont.Draw(rc);
	/// スコア表示ここまで

	m_hpGauge->Draw(rc);
	m_voltageGauge->Draw(rc);
	m_spGauge->Draw(rc);
	m_seekBer->Draw(rc);

	for (int i = 0; i < 3; i++) {
		m_strategyPlate[i].Draw(rc);
		m_charaIcon[i].Draw(rc);
	}

	if (m_isSPActive == true) {
		m_SPActiveEffect.Draw(rc);
	}

	for (int i = 0; i < 2; i++) {
		m_changeStrategyArrow[i].Draw(rc);
	}
}

void RhythmGame::WhichAndViewJudge(std::string judge,float showTime)
{
	
	
}

void RhythmGame::PlaySE()
{
	auto se = NewGO<SoundSource>(0, "se");
	se->Init(1);
	se->Play(false);
}

void RhythmGame::Judgment()
{
	bool leftKeyTriggered = g_pad[0]->IsTrigger(enButtonA); // 押した瞬間
	bool rightKeyTriggered = g_pad[0]->IsTrigger(enButtonB);
	bool leftKeyHeld = g_pad[0]->IsPress(enButtonA);        // 押しっぱなし
	bool rightKeyHeld = g_pad[0]->IsPress(enButtonB);

	int targetLane = -1;
	if (leftKeyTriggered) targetLane = 0;
	if (rightKeyTriggered) targetLane = 1;

	// === 通常ノーツ処理 ===
	if (targetLane != -1) {
		Note* nearestNote = nullptr;
		float minDistance = 999999.0f;

		for (auto& note : m_notes) {
			if (!note->IsActive() || note->IsJudged()) continue;
			if (note->GetLane() != targetLane) continue;

			// 通常ノーツだけ対象にする
			if (note->GetType() !="tap") continue;

			float noteY = 720.0f - note->GetYPos();
			float distance = fabs(noteY - (-150.0f)); // 判定ラインY

			if (distance < minDistance) {
				minDistance = distance;
				nearestNote = note;
			}
		}

		// 見つかった通常ノーツを判定
		if (nearestNote != nullptr && minDistance <= 50.0f) {
			if (minDistance <= 10.0f) {
				PlaySE();
				m_perfectCount++;
				m_comboCount++;
				m_currentJudgment = "PERFECT!";
				m_currentJudge = PERFECT;
				
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_voltageGauge->AddVoltage(m_finalScore);
				m_spGauge->AddSP(SP_INCREASEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
				// ★★★ 追加: ヒットエフェクト (PERFECT) ★★★
				auto eff = NewGO<HitEffect>(0, "effect");
				Vector3 pos = (nearestNote->GetLane() == 0) ? Vector3(-150.0f, -150.0f, 0.0f) : Vector3(150.0f, -150.0f, 0.0f);
				eff->Init(pos);
			}
			else if (minDistance <= 25.0f) {
				PlaySE();
				m_greatCount++;
				m_comboCount++;
				m_currentJudgment = "GREAT!";
				m_currentJudge = GREAT;
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_voltageGauge->AddVoltage(m_finalScore);
				m_spGauge->AddSP(SP_INCREASEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。

				// ★★★ 追加: ヒットエフェクト (PERFECT) ★★★
				auto eff = NewGO<HitEffect>(0, "effect");
				Vector3 pos = (nearestNote->GetLane() == 0) ? Vector3(-150.0f, -150.0f, 0.0f) : Vector3(150.0f, -150.0f, 0.0f);
				eff->Init(pos);
			}
			else {
				PlaySE();
				m_goodCount++;
				m_comboCount = 0;
				m_currentJudgment = "GOOD!";
				m_currentJudge = GOOD;
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_voltageGauge->AddVoltage(m_finalScore);
				m_spGauge->AddSP(SP_INCREASEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
			}

			nearestNote->SetJudged(true);
			nearestNote->SetActive(false);

			m_showJudgment = true;
			m_judgmentDisplayTime = 0.5f;
		}
	}

	// === ロングノーツ処理 ===
	for (auto& note : m_notes) {
		if (!note->IsActive() || note->IsJudged()) continue;
		if (!note->IsLongNote()) continue;

		// --- 1. Start判定 ---
		if (!note->IsLongNoteStarted()) {
			if (note->IsInJudgmentRange()) {
				if ((note->GetLane() == 0 && leftKeyTriggered) ||
					(note->GetLane() == 1 && rightKeyTriggered))
				{
					note->SetLongNoteStarted(true);
					note->SetLongNoteHeld(true);

					PlaySE();
					m_currentJudgment = "PERFECT!";
					m_currentJudge = PERFECT;
					m_comboCount++;
					CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
					m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
					m_voltageGauge->AddVoltage(m_finalScore);
					m_spGauge->AddSP(SP_INCREASEKARI);
					m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
					// ★★★ 追加: ロング開始時にもエフェクト！ ★★★
					auto eff = NewGO<HitEffect>(0, "effect");
					Vector3 pos = (note->GetLane() == 0) ? Vector3(-150.0f, -150.0f, 0.0f) : Vector3(150.0f, -150.0f, 0.0f);
					eff->Init(pos);
					m_showJudgment = true;
					m_judgmentDisplayTime = 0.5f;
				}
			}
			continue; // ← Start前はここで終了
		}

		// --- 2. ボディ（途中経過） ---
		if (note->IsLongNoteStarted() && !note->IsLongNoteCompleted()) {
			bool isHolding = ((note->GetLane() == 0 && leftKeyHeld) ||
				(note->GetLane() == 1 && rightKeyHeld));

			if (!isHolding) {
				// 離したら即MISS
				note->SetJudged(true);
				note->SetActive(false);
				m_currentJudgment = "MISS...";
				m_comboCount = 0;
				m_currentJudge = MISS;
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
				m_showJudgment = true;
				m_judgmentDisplayTime = 0.5f;
				continue;
			}
		}

		// --- 3. End判定 ---
		if (note->IsLongNoteEndInJudgmentRange()) {
			if (note->IsLongNoteHeld()) {
				note->CompleteLongNote();
				note->SetJudged(true);
				note->SetActive(false);

				PlaySE();
				m_currentJudgment = "PERFECT!";
				m_comboCount++;
				m_currentJudge = PERFECT;
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_voltageGauge->AddVoltage(m_finalScore);
				m_spGauge->AddSP(SP_INCREASEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
				// ★★★ 追加: ロング終了時にもエフェクト！ ★★★
				auto eff = NewGO<HitEffect>(0, "effect");
				Vector3 pos = (note->GetLane() == 0) ? Vector3(-150.0f, -150.0f, 0.0f) : Vector3(150.0f, -150.0f, 0.0f);
				eff->Init(pos);
			}
			else {
				note->SetJudged(true);
				note->SetActive(false);

				m_currentJudgment = "MISS...";
				m_comboCount = 0;
				m_currentJudge = MISS;
				CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
				m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
				m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。
			}

			m_showJudgment = true;
			m_judgmentDisplayTime = 0.5f;
		}
	}

	// === Miss判定（通常のみ） ===
	for (auto& note : m_notes) {
		if (!note->IsActive() || note->IsJudged()) continue;

		// ロングノーツはここでは判定しない（開始・保持・終了で個別処理）
		if (note->IsLongNote()) continue;

		// 通常ノーツのヘッド位置が大きく下へ抜けたらMISS
		float headY = 720.0f - note->GetYPos(); // = スプライトY
		if (headY < -200.0f) {
			m_missCount++;
			m_comboCount = 0;
			m_currentJudgment = "MISS!";
			m_currentJudge = MISS;
			CalcScore(m_currentJudge, m_currentStamina, false, m_isSPActive);
			m_hpGauge->AddDamage(NOTE_DAMAGEKARI);
			m_changeOKNoteCount++;//作戦変更可能ノーツカウント増加。

			m_showJudgment = true;
			m_judgmentDisplayTime = 0.5f;

			note->SetJudged(true);
			note->SetActive(false); // ← これも付ける
		}
	}
}