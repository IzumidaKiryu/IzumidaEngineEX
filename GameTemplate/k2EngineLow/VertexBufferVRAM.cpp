// [RHYTHM_GAME_MOD] 
#include "k2EngineLowPreCompile.h"
#include "VertexBufferVRAM.h"

namespace nsK2EngineLow {

	VertexBufferVRAM::~VertexBufferVRAM()
	{
		Release();
	}

	void VertexBufferVRAM::Release()
	{
		ReleaseD3D12Object(m_vertexBuffer);
		ReleaseD3D12Object(m_uploadBuffer);
	}

	void VertexBufferVRAM::Init(void* srcVertices, int size, int stride, ID3D12GraphicsCommandList* cmdList)
	{
		Release();
		auto d3dDevice = g_graphicsEngine->GetD3DDevice();

		// 1. 本番用のVRAMバッファ (DEFAULTヒープ) を作成
		auto defaultHeapProp = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
		auto rDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
		d3dDevice->CreateCommittedResource(
			&defaultHeapProp,
			D3D12_HEAP_FLAG_NONE,
			&rDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, // 最初はコピー先として設定
			nullptr,
			IID_PPV_ARGS(&m_vertexBuffer));
		m_vertexBuffer->SetName(L"VertexBuffer_VRAM_Default");

		// 2. 転送用の一時バッファ (UPLOADヒープ) を作成
		auto uploadHeapProp = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
		d3dDevice->CreateCommittedResource(
			&uploadHeapProp,
			D3D12_HEAP_FLAG_NONE,
			&rDesc,
			D3D12_RESOURCE_STATE_GENERIC_READ,
			nullptr,
			IID_PPV_ARGS(&m_uploadBuffer));
		m_uploadBuffer->SetName(L"VertexBuffer_VRAM_Upload");

		// 3. データを UPLOADヒープ に書き込む (CPU処理)
		uint8_t* pData;
		m_uploadBuffer->Map(0, nullptr, (void**)&pData);
		memcpy(pData, srcVertices, size);
		m_uploadBuffer->Unmap(0, nullptr);

		// 4. コマンドリストを使って UPLOAD -> DEFAULT へコピーを指示 (GPU処理)
		cmdList->CopyBufferRegion(m_vertexBuffer, 0, m_uploadBuffer, 0, size);

		// 5. コピーが終わったら、頂点バッファとして使えるようにステートを変更
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
			m_vertexBuffer,
			D3D12_RESOURCE_STATE_COPY_DEST,
			D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
		cmdList->ResourceBarrier(1, &barrier);

		// ビューの作成
		m_vertexBufferView.BufferLocation = m_vertexBuffer->GetGPUVirtualAddress();
		m_vertexBufferView.SizeInBytes = size;
		m_vertexBufferView.StrideInBytes = stride;
	}
}