#pragma once
//class Game;
#include "sound/SoundSource.h"


// パーティクル1粒のデータを管理する構造体
struct Particle
{
	SpriteRender sprite; // スプライト本体
	Vector3 velocity;    // 速さ（動く方向）
	float speed = 0.0f;  // 移動スピード
};

class Title:public IGameObject
{
	public:
	Title();
	~Title();
	bool Start();
	void Update();
	void Render(RenderContext&rc);

	SpriteRender m_titleSprite;
	//Game* m_game = nullptr;

		//PMXモデル関連
	/*PMXLoader m_pmxLoader;
	PMXRender m_pmxRender;
	PMXModel m_model;
	VMDLoader m_vmdLoader;
	VMDAnimPlayer m_vmdAnimPlayer;*/
	


	//カメラ関連
	Vector3 m_target = Vector3::Zero;
	Vector3 m_pos = Vector3::Zero;
	Vector3 m_toCameraPos = Vector3::Zero;
	Vector3 m_cameUp = { 0.0f,1.0f,0.0f };
	Quaternion qRot = Quaternion::Identity;


	// ★追加: パーティクルの数（50個くらい飛ばしてみましょう）
	static const int PARTICLE_COUNT = 50;

	
	Particle m_particles[PARTICLE_COUNT];

	// ★追加: 点滅させる文字
	SpriteRender m_pressStart;

	SoundSource* m_titleColl = nullptr;
	SoundSource* m_titleBGM = nullptr;
	SE* m_tap = nullptr;
};

