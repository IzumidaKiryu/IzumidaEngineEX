#include "k2EngineLowPreCompile.h"
#include "SE.h"
#include "sound/SoundEngine.h"


using namespace nsK2EngineLow;

//何回も使うタップ音をクラス化。
void nsK2EngineLow::SE::Init() {
	g_soundEngine->ResistWaveFileBank(5, "Assets/SE/Tap.wav");
	m_tapSE = NewGO<SoundSource>(0, "Tap");
	m_tapSE->Init(5);
}

void nsK2EngineLow::SE::Play(bool isLoop) {
	if(isLoop==true){
		m_tapSE->Play(true);
	}
	else {
		m_tapSE->Play(false);
	}
}