#pragma once

#include "sound/SoundSource.h"
namespace nsK2EngineLow {
	//タップ音のクラス。(今後拡張してもいいね)
	class SE :public IGameObject{
	public:
		void Init();
		void Play(bool isLoop);
	private:
		SoundSource* m_tapSE = nullptr;
	};
}
