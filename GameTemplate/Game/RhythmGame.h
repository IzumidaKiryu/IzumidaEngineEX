#pragma once
#include "ChartData.h"
#include "sound/SoundSource.h"

enum EnJudge
{
	PERFECT,
	GREAT,
	GOOD,
	MISS,
	NONE
};

enum EnStaminaType
{
	STAMINA_GREEN,
	STAMINA_YELLOW,
	STAMINA_RED,
};

enum EnStrategy {
	STRATEGY_RED = 0,
	STRATEGY_GREEN = 1,
	STRATEGY_BRUE = 2
};
enum EnRoadType {
	ROAD_DATA,
	ROAD_CHARA,
	ROAD_STAGE,
	ROAD_GROUND,
	ROAD_UIFONT,
	ROAD_JSON,
	ROAD_END
};

//リズムゲーム部分のクラス
class ReadJSON;
class Note;
class SelectMusical;
class Result;
class UIHPGauge;
class UIVoltageGauge;
class UISPGauge;
class SeekBar;
class RhythmGame:public IGameObject
{
public:
	RhythmGame();
	~RhythmGame();

	bool Start();
	void Init(std::string songName);
	void Update();
	void Judgment(); // 判定処理を追加
	void Render(RenderContext& rc);
	void WhichAndViewJudge(std::string judge,float showTime); // 判定結果に応じた処理
	void DeletePMX();// PMXモデルの解放
	void CalcMaxCombo();// 最大コンボ数の計算
	/// <summary>
	///	スコア計算と加算処理
	/// </summary>
	/// <param name="charaBaseScore">キャラごとのアピール値</param>
	/// <param name="comboCount">コンボ数</param>
	/// <param name="judgeType">判定</param>
	/// <param name="staminaType">スタミナゲージの段階</param>
	/// <param name="criLevel">クリティカルか否か</param>
	/// <param name="isAC">アピールチャンス中か否か</param>
	/// <param name="isSP">スペシャル発動後３秒いないか否か</param>
	void CalcScore(/*int charaBaseScore,*/ /*int comboCount,*/ int judgeType, int staminaType, /*int criLevel,*/ bool isAC, bool isSP);
	//void SkillActivate(int charaID, int judgeType); // スキル発動処理

	//SP側から呼ばれる加算用関数。
	void AddSPVoltage();
	// SPモード
	void SPAct() {
		m_isSPActive = true;
		m_SPSound->Init(6);
		m_SPSound->SetVolume(1.7f);
		m_SPSound->Play(false);
	};

	void SPModeUpdate(bool m_isActive); // SPモード中の更新処理
	SpriteRender m_judgmentiCrcularLeft;
	SpriteRender m_judgmentiCrcularRight;

	// 判定結果表示用
	SpriteRender m_judgmentText;
	std::string m_currentJudgment; // 現在の判定結果
	float m_judgmentDisplayTime=0.0f;   // 判定結果の表示時間
	bool m_showJudgment=false;           // 判定結果を表示するかどうか

	bool m_isSPActive = false; // SPが発動から３秒いないかどうか.
	float m_isSPACtiveTime=3.0f; // SP発動から３秒経過したかどうか.


	float m_comboAnimTime = 0.0f; // コンボアニメーションの経過時間
	int m_lastComboCount = 0;    // 前フレームのコンボ数を覚えておく用

	//Vector3 m_nowNortPosR = Vector3::Zero;
	ReadJSON* m_json=nullptr;
	SelectMusical* m_selectMusical = nullptr;
	Result* m_result = nullptr;
	SoundSource* m_gameMusic = nullptr;
	SoundSource* m_perfectSound = nullptr;
	SoundSource* m_SPSound = nullptr;
	void PlaySE();
	UIHPGauge* m_hpGauge = nullptr;
	UIVoltageGauge* m_voltageGauge = nullptr;
	UISPGauge* m_spGauge = nullptr;
	SeekBar* m_seekBer = nullptr;

private:
	ChartData m_chart;
	std::vector<Note*> m_notes; // ポインタのベクターに変更

	float m_currentTime = 0.0f;
	float m_musicStartTime = 0.0f; // 音楽の開始時刻

	int m_totalScore = 0;  // このライブ中に獲得した総スコア
	int m_displayScore = 0;    // 画面表示用のスコア（徐々に増える）
	int m_targetScore = 7122000; // 目標スコア(ToDo.あとで曲ごとに変更できるようにしてね)

	int m_charaBaseScores[3] = { 22000, 25100, 21100 }; // 3人分の個別スコア(作戦切り替えまだ入れないから一旦３人)平均が約23000。(サ終直前ののんたん艦隊の平均)。
	int m_processedNoteCount = 0; // 判定したノーツの総数	
	// 判定関連
	int m_perfectCount = 0;
	int m_greatCount = 0;
	int m_goodCount = 0;
	int m_missCount = 0;
	int m_comboCount = 0;
	int m_maxCombo = 0;
	int m_finalScore = 0;//１ノーツあたりの最終スコア
	std::string m_rank = "S";


	// ロングノーツ用の状態
	bool m_leftLaneHeld = false;  // 左レーンが長押しされているか
	bool m_rightLaneHeld = false; // 右レーンが長押しされているか

	//判定表示用スプライト。
	SpriteRender m_perfectText;
	SpriteRender m_greatText;
	SpriteRender m_goodText;
	SpriteRender m_missText;
	SpriteRender m_uiBackPlate;// スコアUIの背景プレート
	SpriteRender m_SPActiveEffect;// SP発動エフェクト
	FontRender m_comboFont;
	FontRender m_getScoreFont;
	FontRender m_totalScoreFont;
	FontRender m_deckmemberFont;
	//SpriteRender m_currentJudgeSprite;
	//bool m_isShowJudge = false;
	EnJudge m_currentJudge = NONE;
	EnStaminaType m_currentStamina = STAMINA_GREEN;
	EnRoadType m_currentRoadType = ROAD_DATA;

	// 作戦UI用のスプライト（3人分）
	SpriteRender m_strategyPlate[3]; // 下の色板
	SpriteRender m_charaIcon[3];     // キャラ画像
	const char* charPaths[3][3] = {
		{"Assets/sprite/sprite/Fes2.DDS","Assets/sprite/sprite/Pagen.DDS","Assets/sprite/sprite/Fes1.DDS"},
		{"Assets/sprite/sprite/MazikaruNight.DDS","Assets/sprite/sprite/Fes1.DDS","Assets/sprite/sprite/Syoki.DDS"},
		{"Assets/sprite/sprite/EndlessUP.DDS","Assets/sprite/sprite/SekaiRyokouUP.DDS","Assets/sprite/sprite/SPUP.DDS"}
	};
	int m_currentStrategy = EnStrategy::STRATEGY_BRUE;
	int m_changeOKNoteCount = 5; // 作戦変更可能ノーツ数カウント

	// 作戦ごとの色（スクスタ風：青、赤、緑）
	const Vector4 m_strategyColors[3] = {
		{ 1.0f, 0.1f, 0.1f, 1.0f }, // 0: 赤
		{ 0.1f, 0.8f, 0.1f, 1.0f }, // 1: 緑
		{ 0.0f, 0.4f, 1.0f, 1.0f }, // 2: 青
	};

	Vector3 m_arrowBasePos[2]; // 矢印の基本位置を保存しておく用

	SpriteRender m_changeStrategyArrow[2]; // 作戦変更矢印（左右）


	//PMXモデル関連
	PMXLoader m_pmxLoader;
	PMXRender m_pmxRender;
	PMXModel m_model;
	VMDLoader m_vmdLoader;
	VMDAnimPlayer m_vmdAnimPlayer;

	PMXLoader m_stageLoader;
	PMXRender m_stageRender;
	PMXModel m_stageModel;
	VMDLoader m_stageVmdLoader;
	VMDAnimPlayer m_stageVMDAnimPlayer;

	PMXLoader m_groundLoader;
	PMXRender m_groundRender;
	PMXModel m_groundModel;

	bool m_isModelLoading = true;
private:
	// ロード管理用
	std::thread m_loadingThread;       // ファイル読み込み用スレッド
	std::atomic<bool> m_isDiskLoadFinished{ false }; // ディスク読み込みが終わったか？
	bool m_isGPUInitFinished{ false }; // GPU初期化（テクスチャ等）が終わったか？

	// ★重要: メインのm_modelに直接読み込むと危ないので、一時的なモデル変数を用意
	PMXModel m_tempModelChar;
	PMXModel m_tempModelStage;
	PMXModel m_tempModelGround;

public:
	// Loading画面から「終わった？」と聞くための関数
	bool IsReady() const { return m_isGPUInitFinished; }
	
private:
	std::string m_songName;
	
private:
	int m_currentAppealingCharaIndex = 0; // 追加 誰がアピールしたか。
	SpriteRender m_appealCharaIcon[3]; // 追加 アピール中のキャラアイコン表示用。

private:
	SpriteRender m_spEfeectCharaIcon; // SPエフェクトアイコン
	SpriteRender m_spFreame; // SPフレーム


	// 演出管理用
	float m_spEffectTimer = 0.0f;
	int m_spPhase = 0;          // 0:拡大中, 1:フェードアウト中, 2:完了
	SpriteRender m_whiteOut;    // ホワイトアウト用の白い板

	// パーティクル1粒のデータを管理する構造体
	struct Particle
	{
		SpriteRender sprite; // スプライト本体
		Vector3 velocity;    // 速さ（動く方向）
		float speed = 0.0f;  // 移動スピード
	};

	// ★追加: パーティクルの数（50個くらい飛ばしてみましょう）
	static const int PARTICLE_COUNT = 50;

	Particle m_particles[PARTICLE_COUNT];

	FontRender m_spVoltageFont;
	int m_SPVoltage=0;
};

