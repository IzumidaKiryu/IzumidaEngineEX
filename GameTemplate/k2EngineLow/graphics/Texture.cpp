#pragma comment(lib, "DirectXTK12.lib")
#include "k2EngineLowPreCompile.h"
#include "Texture.h"
#include <filesystem>
namespace fs = std::filesystem;

namespace nsK2EngineLow {
	Texture::Texture(const wchar_t* filePath)
	{
		LoadTextureFromFile(filePath);
	}
	Texture::~Texture()
	{
		Release();
	}
	void Texture::Release()
	{
		ReleaseD3D12Object(m_texture);
	}
	void Texture::InitFromDDSFile(const wchar_t* filePath)
	{
		Release();
		//DDSファイルからテクスチャをロード。
		LoadTextureFromDDSFile(filePath);

	}
	void Texture::InitFromD3DResource(ID3D12Resource* texture)
	{
		Release();
		m_texture = texture;
		m_texture->AddRef();
		m_textureDesc = m_texture->GetDesc();
	}
	void Texture::InitFromMemory(const char* memory, unsigned int size)
	{
		Release();
		//DDSファイルからテクスチャをロード。
		LoadTextureFromMemory(memory, size);

	}
	void Texture::LoadTextureFromMemory(const char* memory, unsigned int size
	)
	{
		Release();
		auto device = g_graphicsEngine->GetD3DDevice();
		DirectX::ResourceUploadBatch re(device);
		re.Begin();
		ID3D12Resource* texture;
		auto hr = DirectX::CreateDDSTextureFromMemoryEx(
			device,
			re,
			(const uint8_t*)memory,
			size,
			0,
			D3D12_RESOURCE_FLAG_NONE,
			0,
			&texture
		);
		re.End(g_graphicsEngine->GetCommandQueue());

		if (FAILED(hr)) {
			//テクスチャの作成に失敗しました。
			return;
		}

		m_texture = texture;
		m_textureDesc = m_texture->GetDesc();
	}
	void Texture::LoadTextureFromDDSFile(const wchar_t* filePath)
	{
		Release();
		auto device = g_graphicsEngine->GetD3DDevice();
		DirectX::ResourceUploadBatch re(device);
		re.Begin();
		ID3D12Resource* texture;
		auto hr = DirectX::CreateDDSTextureFromFileEx(
			device,
			re,
			filePath,
			0,
			D3D12_RESOURCE_FLAG_NONE,
			0,
			&texture,
			nullptr,
			&m_isCubemap
		);
		re.End(g_graphicsEngine->GetCommandQueue());

		if (FAILED(hr)) {
			//テクスチャの作成に失敗しました。
			return;
		}

		m_texture = texture;
		m_textureDesc = m_texture->GetDesc();
	}

	void Texture::RegistShaderResourceView(D3D12_CPU_DESCRIPTOR_HANDLE descriptorHandle, int bufferNo)
	{
		if (m_texture) {
			auto device = g_graphicsEngine->GetD3DDevice();
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.Format = m_textureDesc.Format;
			if (m_isCubemap) {
				srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
			}
			else {
				srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
			}
			srvDesc.Texture2D.MipLevels = m_textureDesc.MipLevels;
			device->CreateShaderResourceView(m_texture, &srvDesc, descriptorHandle);
		}
	}
	/// <summary>
	/// テクスチャファイルを読み込み、DirectXリソースとして初期化します。
	/// DDS形式のほか、PNG/JPG/BMP/TGAなどもサポートしています。
	/// </summary>
	/// <param name="filePath">読み込むテクスチャファイルのパス。ワイド文字列形式で指定します。</param>
	void Texture::LoadTextureFromFile(const wchar_t* filePath)
	{
		Release();
		auto device = g_graphicsEngine->GetD3DDevice();
		DirectX::ResourceUploadBatch re(device);
		re.Begin();

		ID3D12Resource* texture = nullptr;
		bool isCube = false;

		// 拡張子で分岐
		std::wstring ext = fs::path(filePath).extension().wstring();
		HRESULT hr = E_FAIL;

		if (_wcsicmp(ext.c_str(), L".dds") == 0)
		{
			hr = DirectX::CreateDDSTextureFromFileEx(
				device,
				re,
				filePath,
				0,
				D3D12_RESOURCE_FLAG_NONE,
				0,
				&texture,
				nullptr,
				&isCube
			);
		}
		else
		{
			// PNG / JPG / BMP / TGA などはこちら
			hr = DirectX::CreateWICTextureFromFileEx(
				device,
				re,
				filePath,
				0,
				D3D12_RESOURCE_FLAG_NONE,
				DirectX::WIC_LOADER_DEFAULT,
				&texture
			);
		}

		auto fut = re.End(g_graphicsEngine->GetCommandQueue());
		fut.wait(); // GPU転送完了を待つ

		if (FAILED(hr) || texture == nullptr)
		{
			wchar_t msg[512];
			swprintf_s(msg, L"[Texture] Failed to load texture: %s\n", filePath);
			OutputDebugStringW(msg);
			return;
		}

		m_texture = texture;
		m_textureDesc = m_texture->GetDesc();
		m_isCubemap = isCube;

		DebugPrint("[Texture] Loaded OK: %s (fmt=%d, mips=%d)\n",
			filePath, m_textureDesc.Format, m_textureDesc.MipLevels);

	}
}