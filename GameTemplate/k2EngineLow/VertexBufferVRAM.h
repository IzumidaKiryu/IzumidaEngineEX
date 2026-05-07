// [RHYTHM_GAME_MOD] 背景ステージなどの静的モデルをVRAMに完全配置して爆速化するためのクラス
#pragma once

namespace nsK2EngineLow {

	class VertexBufferVRAM {
	public:
		VertexBufferVRAM() = default;
		~VertexBufferVRAM();

		void Release();

		// Init時に頂点データを渡し、コマンドリストでVRAMへ転送する
		void Init(void* srcVertices, int size, int stride, ID3D12GraphicsCommandList* cmdList);

		// ゲッター（既存のVertexBufferと同じように使えるようにする）
		ID3D12Resource* Get() const { return m_vertexBuffer; }
		const D3D12_VERTEX_BUFFER_VIEW& GetView() const { return m_vertexBufferView; }

		// ID3D12Resourceへの暗黙の型変換（rc.SetVertexBuffer等でそのまま渡せるようにする）
		operator ID3D12Resource* () const { return m_vertexBuffer; }

	private:
		ID3D12Resource* m_vertexBuffer = nullptr; // VRAM上の本番バッファ (DEFAULT)
		ID3D12Resource* m_uploadBuffer = nullptr; // 転送用の一時バッファ (UPLOAD)
		D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView;
	};

}