#pragma once
class SeekBar:public IGameObject
{
public:
	SeekBar() = default;
	~SeekBar() = default;
	void Init();
	void Update();
	void Draw(RenderContext&rc);

private:
	SpriteRender m_backSprite;
	SpriteRender m_progressSprite;
	SpriteRender m_starSprite;   // （先端の星）
	SoundSource* m_soundSource;
	
	bool m_isInitialized = false; // 初期化フラグ

	// 設定値
	const float BAR_WIDTH = 1000.0f;  // バーの最大幅
	const float BAR_HEIGHT = 15.0f;  // バーの太さ
	const Vector3 BAR_POS = { 0.0f, 400.0f, 0.0f }; // 画面上部の位置
};

