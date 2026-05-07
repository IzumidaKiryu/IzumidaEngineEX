#pragma once
#include <memory>
#include <vector>
#include <DirectXMath.h>
#include "pmxLoader.h"
#include "Graphics/RenderContext.h"
#include "PMXPhysics.h" 

namespace nsK2EngineLow {

    class VMDAnimPlayer;
    // GPUへ送る頂点構造体の定義をヘッダーに移動
    struct PMXVertexGPU {
        float    pos[3];      // 0
        float    normal[3];   // 12
        float    uv[2];       // 24
        uint16_t boneIdx[4];  // 32 (8 bytes)
        float    boneW[4];    // 40
    };
    class VertexBufferVRAM; // ★これを追加！
    class PMXRender
    {
    public:
        struct VSPerDraw {
            DirectX::XMFLOAT4X4 world;
            DirectX::XMFLOAT4X4 viewProj;
            DirectX::XMFLOAT4X4 oldWorldViewProj; // ★追加: 1フレ前の行列
        };

        struct PSMaterial {
            DirectX::XMFLOAT4 diffuse;
            DirectX::XMFLOAT4 filterParams; // ★追加: g_filterParams
        };

        struct MatGPU {
            PSMaterial psData{};
            int indexStart = 0;
            int indexCount = 0;
            Texture* albedo = nullptr;
            Texture* sphere = nullptr;
            Texture* toon = nullptr;

            ConstantBuffer* psCB = nullptr;
            DescriptorHeap* descHeap = nullptr;

            // ★★★ 奥義1：判定キャッシュ ★★★
            bool isBody = false;             // "Body" か？
            bool isSpot = false;             // "Spot" か？
            bool isScreen = false; // ★追加
            bool isLightObject = false;      // 光るオブジェクトか？
            bool isTransparentLight = false; // 加算合成で描画する透明な光か？
            float baseEmission = 0.0f;       // 発光の基本パワー（CIRCLEなら0.1、Spotなら8.0 など）
        };

    public:
        PMXRender() = default;
        ~PMXRender() { Destroy(); }

        bool Init(const PMXModel& model, DXGI_FORMAT rtvFmt, DXGI_FORMAT dsvFmt);

        // ★追加: 毎フレーム少しずつロードを進める関数
    // 戻り値: trueならロード継続中、falseならロード完了
        bool UpdateLoader();

        // ★追加: ロード中かどうか
        bool IsLoading() const { return m_isLoading; }

        void Draw(RenderContext& rc);
        void Destroy();

        /// VMD をアタッチ / デタッチ
        void AttachVMD(class VMDLoader* vmd);

        void SetRootTransform(const DirectX::XMFLOAT3& pos,
            const DirectX::XMFLOAT4& rot);

        // カメラVMDの有効/無効を切り替える関数
        void SetEnableCameraVMD(bool enable) { m_enableCameraVMD = enable; }

        // ★追加: 外部から明るさとボケを設定する関数
        void SetFilter(float brightness, float blur) {
            m_currentFilter = { brightness, blur, 0.0f, 0.0f };
        }

    private:
        bool BuildRootSignature();
        bool BuildPipelineState(DXGI_FORMAT rtvFmt, DXGI_FORMAT dsvFmt);
        bool BuildBuffers(const PMXModel& model);
        bool BuildTextures(const PMXModel& model);

        /// 1フレーム分のボーン行列を更新して StructuredBuffer に流す
        void UpdateBoneMatrices();

        /// 付与親ボーンの影響を currentRotation／currentPosition に反映
        void ApplyGrant();

        /// currentRotation/currentPosition + offset からグローバル行列を構築
        void BuildGlobals(std::vector<DirectX::XMMATRIX>& globals) const;

        /// PMX の簡易 IK 解決（ひじ・ひざなど）
        void SolveIK(std::vector<DirectX::XMMATRIX>& globals, const std::unordered_map<std::string, bool>& ikStates);

        /// PMX の BoneMorph を current* に加算
        /// （重みは PMXModel::activeMorphWeights を参照）
        void ApplyMorphs();

        /// globals × inverseBindPose からスキニング用行列を作成し GPU にアップロード
        void UploadSkinMatrices(const std::vector<DirectX::XMMATRIX>& globals);

        static void EnsureFallbackTextures();



    private:
        const PMXModel* m_model = nullptr;

        RootSignature* m_rootSig = nullptr;
        PipelineState* m_pso = nullptr;
        PipelineState* m_psoAdd = nullptr; // ★これを追加！（光るポリゴン専用）

        VertexBuffer* m_vb = nullptr;
        VertexBufferVRAM* m_vbVRAM = nullptr; // [RHYTHM_GAME_MOD] ステージなどの静的モデル用
        IndexBuffer* m_ib = nullptr;
        ConstantBuffer* m_vsCB = nullptr;
        //ConstantBuffer* m_psCB = nullptr;

        std::vector<MatGPU> m_matGpu;

        std::vector<DirectX::XMFLOAT4X4> m_boneMatrices;
        std::unique_ptr<StructuredBuffer> m_boneMatrixSB;

        std::unique_ptr<VMDAnimPlayer> m_animPlayer;

        static std::unique_ptr<Texture> s_fallbackAlbedo;

        DirectX::XMFLOAT3 m_rootPos = { 0,0,0 };
        DirectX::XMFLOAT4 m_rootRot = { 0,0,0,1 };

    private:
        // ★追加: モーフ計算用の「変形前の初期状態」を保持する配列
    // BuildBuffers で作成した PMXVertexGPU をコピーして持っておく
        std::vector<PMXVertexGPU> m_originalVerticesGPU;

        // ★追加: モーフ更新関数
        void UpdateVertices();

        // ★追加: 再帰的にモーフを適用するためのヘルパー（グループモーフ用）
        void ApplyMorphInternal(const PMXMorph& morph, float weight, std::vector<PMXVertexGPU>& destVerts);

        // ★追加: マテリアルモーフ（照明）の更新用関数
        void UpdateMaterialMorphs();
        void ApplyMaterialMorphInternal(const nsK2EngineLow::PMXMorph& morph, float weight, std::vector<DirectX::XMFLOAT4>& mulD, std::vector<DirectX::XMFLOAT4>& addD);

    private:
        std::unique_ptr<PMXPhysics> m_physics; // 追加

    private:
        bool m_physicsReset = true; // 追加：初回リセットフラグ

        bool m_enableCameraVMD = true; // デフォルトは有効  
        // ★追加: 現在のフィルター設定を保存する変数 (初期値: 明るさ1.0, ボケ0.0)
        DirectX::XMFLOAT4 m_currentFilter = { 1.0f, 0.0f, 0.0f, 0.0f };

        private:
            // 作業用変数
            bool m_isLoading = false;
            int  m_currentTextureIndex = 0; // 今何枚目を読んでいるか

    private:
        // モーションブラー用
        DirectX::XMFLOAT4X4 m_prevWorldViewProj; // 前回の行列
        bool m_isFirstFrame = true;              // 初回判定
        // モーションブラーをかけるかどうか (1.0 = ON, 0.0 = OFF)
        float m_motionBlurMaskVal = 1.0f; // デフォルトはON
        public:
        // この関数で OFF にできる
        void SetMotionBlurEnable(bool enable) {
             m_motionBlurMaskVal = enable ? 1.0f : 0.0f;
        }
        private:
        // ★追加: モーフのキャッシュと更新フラグ
        std::unordered_map<std::wstring, float> m_prevMorphWeights;
        bool m_forceMorphUpdate = true; // 初回は必ず初期化(転送)させるためのフラグ
    };
}
