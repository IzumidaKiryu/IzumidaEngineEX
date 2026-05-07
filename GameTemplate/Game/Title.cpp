#include "stdafx.h"
#include "Title.h"
#include"Game.h"
#include "Loading.h"
#include "sound/SoundEngine.h"


// 乱数（ランダムな数）を出すための便利マクロ
// min〜max の間の適当な float を返します
#define RANDOM_FLOAT(min, max) ((min) + ((float)rand() / RAND_MAX) * ((max) - (min)))

// 便利な関数: 角度(度数法)からクォータニオンを作る
// x, y, z は回転軸ごとの角度（度数）
Quaternion FromEuler(float x, float y, float z)
{
	// DirectXの関数を使って計算
	DirectX::XMVECTOR q = DirectX::XMQuaternionRotationRollPitchYaw(
		DirectX::XMConvertToRadians(x),
		DirectX::XMConvertToRadians(y),
		DirectX::XMConvertToRadians(z)
	);

	// エンジンの型(Quaternion)に変換して返す
	// ※エンジンの仕様によりますが、たいていこれでキャストできます
	Quaternion result;
	DirectX::XMStoreFloat4((DirectX::XMFLOAT4*)&result, q);
	return result;
}

Title::Title()
{
}

Title::~Title()
{
	DeleteGO(m_titleBGM);
}
bool Title::Start()
{
	// PMXバインドポーズ確認用
	//TestPMXBindPose("Assets/MMD/Nozomiver.pmx");

    //// PMXモデルをメンバ変数にロード
    //m_pmxLoader.LoadFromFile("Assets/MMD/YukiMiku/YukiMiku.pmx", m_model);
    //auto& mainRT = g_renderingEngine->GetMainRenderTarget();
    //m_pmxRender.Init(m_model, mainRT.GetColorBufferFormat(), mainRT.GetDepthBufferFormat());
    //g_renderingEngine->AddPMXObject(&m_pmxRender);

	//// VMDモーション読み込み
	//m_vmdLoader.Load("Assets/MMD/motion/Rabbit_Hole/Rabbit_Hole.vmd");
	////m_vmdLoader.Load("Aseets/MMD/motion/Hapisin/Hapisin.vmd");
	//VMDLoader cameraVMD;
	//if (cameraVMD.Load("Assets/MMD/motion/Rabbit_Hole/Rabbit_Hole_camera.vmd")) {
	//	m_vmdLoader.Merge(cameraVMD);
	//}

	//// ★ここ変更：「PMXRender に直接紐付け」
	//m_pmxRender.AttachVMD(&m_vmdLoader);
	

    // タイトル背景スプライト
    m_titleSprite.Init("Assets/sprite/TitleFullSt.DDS", 1600, 900);

	////注視点から視点までのベクトルを設定。
	//m_toCameraPos.Set(0.0f, 0.0f, -150.0f);
	////カメラのニアクリップとファークリップを設定する。
	//g_camera3D->SetNear(1.0f);
	//g_camera3D->SetFar(30000.0f);


	for (int i = 0; i < PARTICLE_COUNT; ++i)
	{
		// 画像読み込み
		// ※ 加算合成（光る表現）ができるなら SetBlendMode(Add) などしたいですが、
		//   まずは通常のスプライトとして読み込みます。
		m_particles[i].sprite.Init("Assets/sprite/Butterfly.DDS", 100, 100);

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

		// ★追加: 羽は最初から少し傾いている方が自然です
		float angle = RANDOM_FLOAT(0.0f, 360.0f);
		m_particles[i].sprite.SetRotation(FromEuler(0.0f, 0.0f, angle)); // 関数を使う！
	}

	// ★追加: 文字の設定
	m_pressStart.Init("Assets/sprite/TapToStart.DDS", 1600, 900);

	//タイトルコールの設定。
	g_soundEngine->ResistWaveFileBank(3, "Assets/SE/TitleColl.wav");
	m_titleColl = NewGO<SoundSource>(0, "titleColl");
	m_titleColl->Init(3);
	g_soundEngine->ResistWaveFileBank(4, "Assets/SE/Title.wav");
	m_titleBGM = NewGO<SoundSource>(0, "titleBGM");
	m_titleBGM->Init(4);
	m_tap = NewGO<SE>(0,"SE");
	m_tap->Init();
	m_titleBGM->Play(true);
	m_titleColl->Play(false);
	

    return true;
}

void Title::Update() {
	auto& mainRTR = g_renderingEngine->GetMainRenderTarget();

	// ★★★ これを追加！ ★★★
	// これがないと "time" が変な意味（関数）になってエラーになります
	float time = g_gameTime->GetTotalTime();

	if (g_pad[0]->IsTrigger(enButtonA)) {
		m_tap->Play(false);
		//m_titleBGM->Stop();
		auto* loading = NewGO<Loading>(1, "loading");
		loading->Init(
			// 第1引数: 次のシーンを作る関数
			[=]() {
				NewGO<Game>(0, "Game");
			},
			nullptr,

			// 第3引数: 前のシーン (this)
			this

			// ★削除: rtvFmt, dsvFmt はもう不要なので消します
		);
		
		//g_renderingEngine->RemovePMXObject(&m_pmxRender);
		
	}

	//ディアクティブになったら自身を削除する。
	if (this->IsActive() == false) {
		DeleteGO(this);
	}

	m_titleSprite.Update();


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
		// ★追加: クルクル回転させる
		// 羽が舞うように、Z軸（画面の平面）で回転させます
		// ※「現在の角度」を保持する変数を持っていない場合、
		//   簡易的に「時間」を使って回転角度を決め打ちしてしまいます
		float rotAngle = (time * 50.0f) + (i * 30.0f); // 時間で回す

		// さっき作った関数で適用！
		m_particles[i].sprite.SetRotation(FromEuler(0.0f, 0.0f, rotAngle));

		// 忘れずにUpdate
		m_particles[i].sprite.Update();
	}

	// ★追加: 点滅アニメーション
	// sin(time) は -1.0 〜 +1.0 を繰り返します。
	// これを 0.0 〜 1.0 に変換する魔法の式です： (sin + 1) / 2

	// * 5.0f は点滅スピード（大きくすると速い）
	float alpha = (sin(time * 5.0f) + 1.0f) * 0.5f;

	// 色を設定 (RGBは白で、Alphaだけ変動させる)
	m_pressStart.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
	// ★忘れずにUpdate！
	m_pressStart.Update();

	////カメラ更新（確認用）
	//	//カメラを更新。
	////注視点を計算する。
	//m_target = Vector3{0,0,0};
	////プレイヤの足元からちょっと上を注視点とする。
	//m_target.y += 80.0f;

	//Vector3 toCameraPosOld = m_toCameraPos;
	////パッドの入力を使ってカメラを回す。
	//float x = g_pad[0]->GetRStickXF();
	//float y = g_pad[0]->GetRStickYF();
	////Y軸周りの回転。

	//qRot.SetRotationDeg(Vector3::AxisY, 2.0f * x);

	//qRot.Apply(m_toCameraPos);
	////X軸周りの回転。
	//Vector3 axisX;
	//axisX.Cross(Vector3::AxisY, m_toCameraPos);
	//axisX.Normalize();
	//qRot.SetRotationDeg(axisX, 2.0f * y);
	//qRot.Apply(m_toCameraPos);
	////カメラの回転の上限をチェックする。
	////注視点から視点までのベクトルを正規化する。
	////正規化すると、ベクトルの大きさが１になる。
	////大きさが１になるということは、ベクトルから強さがなくなり、方向のみの情報となるということ。
	//Vector3 toPosDir = m_toCameraPos;
	//toPosDir.Normalize();
	//if (toPosDir.y < -0.2f) {
	//	//カメラが上向きすぎ。
	//	m_toCameraPos = toCameraPosOld;
	//}
	//else if (toPosDir.y > 0.9f) {
	//	//カメラが下向きすぎ。
	//	m_toCameraPos = toCameraPosOld;
	//}

	////視点を計算する。
	//m_pos = m_target + m_toCameraPos;
	////メインカメラに注視点と視点を設定する。
	//g_camera3D->SetTarget(m_target);
	//g_camera3D->SetPosition(m_pos);

	////カメラの更新。
	//g_camera3D->Update();


}
void Title::Render(RenderContext& rc) {
	m_titleSprite.Draw(rc);
	// ★追加: パーティクル描画
	for (int i = 0; i < PARTICLE_COUNT; ++i)
	{
		m_particles[i].sprite.Draw(rc);
	}
	// ★スプライトを描画
	m_pressStart.Draw(rc);

}

